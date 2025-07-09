/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#pragma once
#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include "recovery/log_manager.h"
#include "transaction/transaction_manager.h"

class DeleteExecutor : public AbstractExecutor
{
private:
    TabMeta tab_;                  // 表的元数据
    std::vector<Condition> conds_; // delete的条件
    RmFileHandle *fh_;             // 表的数据文件句柄
    std::vector<Rid> rids_;        // 需要删除的记录的位置
    std::string tab_name_;         // 表名称
    SmManager *sm_manager_;

    // MVCC: 检查写入冲突
    void CheckWriteConflict(const Rid& rid) {
        auto txn = context_->txn_;
        auto txn_mgr = context_->txn_mgr_;
        
        // 获取版本链信息
        auto version_link = txn_mgr->GetVersionLink(rid, tab_name_);
        if (!version_link.has_value()) {
            return; // 没有版本链，无冲突
        }
        
        // 检查是否有未提交的修改
        if (version_link->in_progress_) {
            auto undo_link = version_link->prev_;
            if (undo_link.IsValid() && undo_link.prev_txn_ != txn->get_transaction_id()) {
                // 其他事务正在修改这条记录
                throw TransactionAbortException(txn->get_transaction_id(), AbortReason::DEADLOCK_PREVENTION);
            }
        }
        
        // 检查最新版本的提交时间戳
        auto undo_link = version_link->prev_;
        if (undo_link.IsValid()) {
            auto undo_log = txn_mgr->GetUndoLogOptional(undo_link);
            if (undo_log.has_value() && undo_log->ts_ > txn->get_read_ts()) {
                // 有更新的已提交版本，产生写入冲突
                throw TransactionAbortException(txn->get_transaction_id(), AbortReason::DEADLOCK_PREVENTION);
            }
        }
    }
    
    // MVCC: 创建删除的undo日志
    void CreateDeleteUndoLog(const Rid& rid, const RmRecord& deleted_record) {
        auto txn = context_->txn_;
        auto txn_mgr = context_->txn_mgr_;
        
        // 创建undo日志
        UndoLog undo_log;
        undo_log.is_deleted_ = true; // 标记为删除操作
        undo_log.ts_ = txn->get_start_ts();
        
        // 保存被删除记录的所有字段
        undo_log.modified_fields_.resize(tab_.cols.size(), true);
        undo_log.tuple_.resize(tab_.cols.size());
        
        for (size_t i = 0; i < tab_.cols.size(); ++i) {
            auto& col = tab_.cols[i];
            undo_log.tuple_[i].type = col.type;
            undo_log.tuple_[i].init_raw(col.len);
            memcpy(undo_log.tuple_[i].raw->data, deleted_record.data + col.offset, col.len);
        }
        
        // 获取当前版本链
        auto current_version_link = txn_mgr->GetVersionLink(rid, tab_name_);
        if (current_version_link.has_value()) {
            undo_log.prev_version_ = current_version_link->prev_;
        }
        
        // 添加到事务的undo日志中
        auto undo_link = txn->AppendUndoLog(std::move(undo_log));
        
        // 更新版本链
        VersionUndoLink new_version_link;
        new_version_link.prev_ = undo_link;
        new_version_link.in_progress_ = true;
        txn_mgr->UpdateVersionLink(rid, new_version_link, tab_name_);
    }

public:
    DeleteExecutor(SmManager *sm_manager, const std::string &tab_name, std::vector<Condition> conds,
                   std::vector<Rid> rids, Context *context)
    {
        sm_manager_ = sm_manager;
        tab_name_ = tab_name;
        tab_ = sm_manager_->db_.get_table(tab_name);
        fh_ = sm_manager_->fhs_.at(tab_name).get();
        conds_ = conds;
        rids_ = rids;
        context_ = context;
    }


    //2t
    std::unique_ptr<RmRecord> Next() override
    {
        for (auto &rid : rids_)
        {
            // MVCC: 检查写入冲突
            if (context_->txn_mgr_->get_concurrency_mode() == ConcurrencyMode::MVCC) {
                CheckWriteConflict(rid);
            }
            
            // 在删除之前获取原始记录以支持回滚
            auto original_record = fh_->get_record(rid, context_);
            
            // MVCC: 创建删除的undo日志
            if (context_->txn_mgr_->get_concurrency_mode() == ConcurrencyMode::MVCC && context_->txn_ != nullptr) {
                CreateDeleteUndoLog(rid, *original_record);
            }
            
            if (context_->txn_ != nullptr) {
                auto write_record = new WriteRecord(WType::DELETE_TUPLE, tab_name_, rid, *original_record);
                context_->txn_->append_write_record(write_record);
                
                // 记录DELETE日志
                if (context_->log_mgr_ != nullptr) {
                    DeleteLogRecord delete_log(context_->txn_->get_transaction_id(), *original_record, rid, tab_name_, context_->txn_->get_prev_lsn());
                    lsn_t lsn = context_->log_mgr_->add_log_to_buffer(&delete_log);
                    context_->txn_->set_prev_lsn(lsn);
                }
            }

            //删除对应索引
            for (auto index : tab_.indexes){
                auto ix_handler = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
                char key[index.col_tot_len];
                int offset = 0;
                for (int i =0;i < index.col_num;i++ ){
                    memcpy(key + offset,fh_->get_record(rid,context_)->data + index.cols[i].offset, index.cols[i].len);
                    offset = offset + index.cols[i].len;
                }
                ix_handler->delete_entry(key,context_->txn_);
            }

            // 删除表中记录
            fh_->delete_record(rid, context_);
        }
        return nullptr;
    }

    Rid &rid() override { return _abstract_rid; }
};