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
extern std::unique_ptr<TransactionManager> txn_manager;
class DeleteExecutor : public AbstractExecutor
{
private:
    TabMeta tab_;                  // 表的元数据
    std::vector<Condition> conds_; // delete的条件
    RmFileHandle *fh_;             // 表的数据文件句柄
    std::vector<Rid> rids_;        // 需要删除的记录的位置
    std::string tab_name_;         // 表名称
    SmManager *sm_manager_;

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
    
        
        for (auto &rid : rids_) {
            // 使用ReadView检查记录可见性
            if (txn_manager != nullptr) {
                auto visibility = txn_manager->GetTupleVisibility(rid, context_->txn_);
                if (!visibility.is_visible) {
                    continue;  // 记录不可见，跳过
                }

                // 写写冲突检测
                if (txn_manager->CheckWriteWriteConflict(rid, context_->txn_)) {
                    throw TransactionAbortException(context_->txn_->get_transaction_id(), 
                                                AbortReason::DEADLOCK_PREVENTION);
                }
            }

            // 获取要删除的记录
            auto record = fh_->get_record(rid, context_);
            // 记录日志
            DeleteLogRecord log_record(context_->txn_->get_transaction_id(), *record, rid, tab_name_);
            log_record.prev_lsn_ = context_->txn_->get_prev_lsn();
            lsn_t lsn = context_->log_mgr_->add_log_to_buffer(&log_record);
            context_->txn_->set_prev_lsn(lsn);

            txn_manager->add_delete_write_conflict(*record, context_->txn_->get_transaction_id());
            context_->txn_->add_new_delete_count(1);


            // 创建MVCC版本信息
            WriteRecord* write_record = new WriteRecord(WType::DELETE_TUPLE, tab_name_, rid, *record);
            context_->txn_->append_write_record(write_record);
            
            UndoLog undo_log;
            undo_log.is_deleted_ = true;  // DELETE操作是删除标记
            
            // 设置修改的字段（所有字段都受影响）
            undo_log.modified_fields_.resize(tab_.cols.size(), true);

            
            auto current_version = txn_manager->GetVersionLink(rid);
            if (current_version.has_value()) {
                undo_log.prev_version_ = current_version->prev_;
            } else {
                undo_log.prev_version_ = UndoLink{};
            }

            undo_log.tuple_test_ = new RmRecord(*record);
            undo_log.tuple_last_ = nullptr;
            undo_log.ts_ = INVALID_TS;
            
            UndoLink undo_link = context_->txn_->AppendUndoLog(std::move(undo_log));
            VersionUndoLink version_link{undo_link, true,  context_->txn_->get_transaction_id(),true};
            txn_manager->UpdateVersionLink(rid, version_link);

        }
        return nullptr;
    }
    Rid &rid() override { return _abstract_rid; }
};