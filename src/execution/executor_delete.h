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


    std::unique_ptr<RmRecord> Next() override
    {
        // context_->lock_mgr_->lock_exclusive_on_table(context_->txn_, fh_->GetFd());
        for (auto &rid : rids_) {
            // 1. 使用ReadView检查记录可见性
            if (txn_manager != nullptr) {
                auto visibility = txn_manager->GetTupleVisibility(rid, context_->txn_);
                if (!visibility.is_visible) {
                    continue;  // 记录不可见，跳过
                }

                // 2. 写写冲突检测
                if (txn_manager->CheckWriteWriteConflict(rid, context_->txn_)) {
                    throw TransactionAbortException(context_->txn_->get_transaction_id(), 
                                                AbortReason::DEADLOCK_PREVENTION);
                }
            }
            
            // 3. 获取要删除的记录
            auto record = fh_->get_record(rid, context_);
            RmRecord old_record = *record;
            
            // 4. 记录DELETE日志
            DeleteLogRecord log_record(context_->txn_->get_transaction_id(), old_record, rid, tab_name_, context_->txn_->get_prev_lsn());
            lsn_t lsn = context_->log_mgr_->add_log_to_buffer(&log_record);
            context_->txn_->set_prev_lsn(lsn);
            
            // 5. 删除索引条目
            for (auto& index : tab_.indexes) {
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
                char* key = new char[index.col_tot_len];
                int offset = 0;
                for (int i = 0; i < index.col_num; i++) {
                    memcpy(key + offset, record->data + index.cols[i].offset, index.cols[i].len);
                    offset += index.cols[i].len;
                }
                ih->delete_entry(key, context_->txn_);
                delete[] key;
            }
            
            // 6. 创建MVCC版本信息
            WriteRecord* write_record = new WriteRecord(WType::DELETE_TUPLE, tab_name_, rid, old_record);
            context_->txn_->append_write_record(write_record);
            
            // 7. 创建撤销日志
            UndoLog undo_log;
            undo_log.is_deleted_ = true;  // DELETE操作是删除
            
            // 所有字段都被"修改"了（因为记录被删除）
            undo_log.modified_fields_.resize(tab_.cols.size(), true);
            
            auto current_version = txn_manager->GetVersionLink(rid);
            if (current_version.has_value()) {
                undo_log.prev_version_ = current_version->prev_;
            } else {
                undo_log.prev_version_ = UndoLink{};
            }
            
            undo_log.tuple_test_ = new RmRecord(old_record);  // 保存被删除的记录
            undo_log.tuple_last_ = nullptr;  // 删除后没有记录
            undo_log.ts_ = INVALID_TS;
            
            // 8. 添加撤销日志到事务
            UndoLink undo_link = context_->txn_->AppendUndoLog(std::move(undo_log));
            
            // 9. 更新版本链
            VersionUndoLink version_link{undo_link, true, context_->txn_->get_transaction_id(), true};  // last_is_deleted = true
            txn_manager->UpdateVersionLink(rid, version_link);
            
            // 10. 将删除写入冲突记录到全局映射中
            txn_manager->get_delete_write_conflicts()->insert({old_record, context_->txn_->get_transaction_id()});
            
            // 11. 实际删除记录（标记删除）
            // 注释掉物理删除，MVCC环境下只进行逻辑删除
            // fh_->delete_record(rid, context_);
        }
        return nullptr;
    }

    Rid &rid() override { return _abstract_rid; }
};