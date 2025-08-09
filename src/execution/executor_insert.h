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
#include "../errors.h"
#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "../index/ix.h"
#include "../system/sm.h"
#include <cstddef>
#include <cstring>
#include <iostream>
#include "../recovery/log_manager.h"
#include "../transaction/txn_defs.h"
#include "../transaction/transaction_manager.h"
#include "record/rm_defs.h"
extern std::unique_ptr<TransactionManager> txn_manager;
class InsertExecutor : public AbstractExecutor {
    private:
    TabMeta tab_;                   // 表的元数据
    std::vector<Value> values_;     // 需要插入的数据
    RmFileHandle *fh_;              // 表的数据文件句柄
    std::string tab_name_;          // 表名称
    Rid rid_;                       // 插入的位置，由于系统默认插入时不指定位置，因此当前rid_在插入后才赋值
    SmManager *sm_manager_;

    public:
    InsertExecutor(SmManager *sm_manager, const std::string &tab_name, std::vector<Value> values, Context *context) {
        sm_manager_ = sm_manager;
        tab_ = sm_manager_->db_.get_table(tab_name);
        values_ = values;
        tab_name_ = tab_name;
        if (values.size() != tab_.cols.size()) {
            throw InvalidValueCountError();
        }
        fh_ = sm_manager_->fhs_.at(tab_name).get();
        context_ = context;
    };

    bool check_DeleteVision(Rid *rid, const RmRecord &record) {
        auto version_link = txn_manager->GetVersionLink(*rid);
        if (!version_link || !version_link->last_is_deleted_) {
            return false;  // 没有版本链或最后操作不是删除
        }
        
        auto config_record = fh_->get_record(*rid, context_);
        if (strncmp(config_record->data, record.data, config_record->size) != 0) {
            return false;  // 记录内容不匹配
        }
        
        // 使用标准的GetTupleVisibility方法检查可见性
        auto visibility = txn_manager->GetTupleVisibility(*rid, context_->txn_, tab_name_);
        if (visibility == TransactionManager::TupleVisibility::INVISIBLE) {
            // 如果记录对当前事务不可见（已被其他事务删除），允许重新插入
            return false;
        }
        
        // 如果记录可见且被标记为删除，说明是当前事务删除的，不允许重新插入
        if (visibility == TransactionManager::TupleVisibility::VISIBLE) {
            throw TransactionAbortException(context_->txn_->get_transaction_id(), 
                                          AbortReason::DEADLOCK_PREVENTION);
        }
        
        return true;
    }

    std::unique_ptr<RmRecord> Next() override {
        std::cout << "[DEBUG] InsertExecutor::Next() called for table: " << tab_name_ << std::endl;
        
        // Make record buffer
        std::cout << "[DEBUG] Creating RmRecord with size: " << fh_->get_file_hdr().record_size << std::endl;
        RmRecord rec(fh_->get_file_hdr().record_size);
        std::cout << "[DEBUG] RmRecord created successfully" << std::endl;
        for (size_t i = 0; i < values_.size(); i++) {
            auto &col = tab_.cols[i];
            auto &val = values_[i];
            if (col.type != val.type) {
                throw IncompatibleTypeError(coltype2str(col.type), coltype2str(val.type));
            }
            // 直接将数据写入rec.data，避免创建shared_ptr<RmRecord>
            if (col.type == TYPE_INT) {
                *(int *)(rec.data + col.offset) = val.int_val;
            } else if (col.type == TYPE_FLOAT) {
                *(float *)(rec.data + col.offset) = val.float_val;
            } else if (col.type == TYPE_STRING) {
                memset(rec.data + col.offset, 0, col.len);
                memcpy(rec.data + col.offset, val.str_val.c_str(), std::min((size_t)col.len, val.str_val.size()));
            }
        }

        // 唯一索引预检查
        std::cout << "[DEBUG] Starting unique index pre-check, number of indexes: " << tab_.indexes.size() << std::endl;
        for(size_t idx_i = 0; idx_i < tab_.indexes.size(); ++idx_i) {
            auto & index = tab_.indexes[idx_i];
            std::cout << "[DEBUG] Processing unique check for index " << idx_i << std::endl;
            
            try {
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
                std::cout << "[DEBUG] Got index handle for unique check " << idx_i << std::endl;

                char* key = new char[index.col_tot_len];
                std::cout << "[DEBUG] Allocated key buffer for unique check " << idx_i << std::endl;
                
                int offset = 0;
                for(size_t j = 0; j < index.col_num; ++j) {
                    memcpy(key + offset, rec.data + index.cols[j].offset, index.cols[j].len);
                    offset += index.cols[j].len;
                }
                std::cout << "[DEBUG] Built key for unique check " << idx_i << std::endl;

                // 使用unique_check方法进行唯一性检查
                if (!ih->unique_check(key, context_->txn_)) {
                    delete[] key;
                    throw RMDBError("insert key not unique! --InsertExecutor::Next()");
                }
                
                delete[] key;
                std::cout << "[DEBUG] Completed unique check for index " << idx_i << std::endl;
            } catch (const std::exception& e) {
                std::cout << "[DEBUG] Exception in unique check " << idx_i << ": " << e.what() << std::endl;
                throw;
            }
        }
        std::cout << "[DEBUG] Completed all unique index pre-checks" << std::endl;

        // Insert into record file
        std::cout << "[DEBUG] Inserting record into file" << std::endl;
        rid_ = fh_->insert_record(rec.data, context_);
        std::cout << "[DEBUG] Record inserted at rid: (" << rid_.page_no << ", " << rid_.slot_no << ")" << std::endl;
        
        // MVCC: 检查是否存在已删除的记录需要重新插入
        if (txn_manager != nullptr) {
            // 检查删除可见性
            if (check_DeleteVision(&rid_, rec)) {
                // 如果存在已删除的记录，需要进行写写冲突检测
                if (txn_manager->CheckWriteWriteConflict(rid_, context_->txn_)) {
                    throw TransactionAbortException(context_->txn_->get_transaction_id(), 
                                                AbortReason::DEADLOCK_PREVENTION);
                }
            }
        }
        
        // 为MV2PL先获取表级意向排他锁
        if (context_->lock_mgr_) {
            bool table_lock_acquired = context_->lock_mgr_->lock_IX_on_table(
                context_->txn_, fh_->GetFd());
            if (!table_lock_acquired) {
                throw TransactionAbortException(context_->txn_->get_transaction_id(), AbortReason::DEADLOCK_PREVENTION);
            }
        }
        
        // 为MV2PL获取行级排他锁
        if (context_->lock_mgr_) {
            bool lock_acquired = context_->lock_mgr_->lock_exclusive_on_record(
                context_->txn_, rid_, fh_->GetFd());
            if (!lock_acquired) {
                throw TransactionAbortException(context_->txn_->get_transaction_id(), AbortReason::DEADLOCK_PREVENTION);
            }
        }

        // 记录INSERT操作到事务的write_set中以支持回滚
        if (context_->txn_ != nullptr) {
            auto write_record = new WriteRecord(WType::INSERT_TUPLE, tab_name_, rid_);
            context_->txn_->append_write_record(write_record);
            
            // 记录INSERT日志
            if (context_->log_mgr_ != nullptr) {
                std::cout << "[DEBUG] About to create InsertLogRecord" << std::endl;
                // 创建一个临时的RmRecord副本用于日志记录，使用拷贝构造函数
                RmRecord log_rec(rec);
                // 将原始rec的allocated_设置为false，避免重复释放内存
                rec.allocated_ = false;
                InsertLogRecord insert_log(context_->txn_->get_transaction_id(), log_rec, rid_, tab_name_, context_->txn_->get_prev_lsn());
                std::cout << "[DEBUG] InsertLogRecord created successfully" << std::endl;
                lsn_t lsn = context_->log_mgr_->add_log_to_buffer(&insert_log);
                context_->txn_->set_prev_lsn(lsn);
                std::cout << "[DEBUG] Log added to buffer successfully" << std::endl;
            }
            
            // MVCC: 创建撤销日志
            if (txn_manager != nullptr) {
                UndoLog undo_log;
                undo_log.is_deleted_ = false;  // INSERT操作不是删除
                
                // 所有字段都被"修改"了（因为记录是新插入的）
                undo_log.modified_fields_.resize(tab_.cols.size(), true);
                
                auto current_version = txn_manager->GetVersionLink(rid_);
                if (current_version.has_value()) {
                    undo_log.prev_version_ = current_version->prev_;
                } else {
                    undo_log.prev_version_ = UndoLink{};
                }
                
                undo_log.tuple_test_ = nullptr;  // 插入前没有记录
                undo_log.tuple_last_ = new RmRecord(rec);  // 保存插入的记录
                undo_log.ts_ = INVALID_TS;
                
                // 添加撤销日志到事务
                UndoLink undo_link = context_->txn_->AppendUndoLog(std::move(undo_log));
                
                // 更新版本链
                VersionUndoLink version_link{undo_link, false, context_->txn_->get_transaction_id(), false};  // last_is_deleted = false
                txn_manager->UpdateVersionLink(rid_, version_link);
            }
        }

        // Insert into index
        std::cout << "[DEBUG] Starting index insertion, number of indexes: " << tab_.indexes.size() << std::endl;
        for(size_t i = 0; i < tab_.indexes.size(); ++i) {
            std::cout << "[DEBUG] Processing index " << i << std::endl;
            auto& index = tab_.indexes[i];
            auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
            char* key = new char[index.col_tot_len];
            int offset = 0;
            for(size_t j = 0; j < index.col_num; ++j) {
                memcpy(key + offset, rec.data + index.cols[j].offset, index.cols[j].len);
                offset += index.cols[j].len;
            }
            std::cout << "[DEBUG] Built key for index " << i << ", inserting entry" << std::endl;
            ih->insert_entry(key, rid_, context_->txn_);
            std::cout << "[DEBUG] Successfully inserted entry into index " << i << std::endl;
            delete[] key;
        }
        std::cout << "[DEBUG] Completed all index insertions" << std::endl;
        std::cout << "[DEBUG] rec object state: allocated_=" << rec.allocated_ << ", data=" << (void*)rec.data << std::endl;
        std::cout << "[DEBUG] InsertExecutor::Next() about to return" << std::endl;
        std::cout << "[DEBUG] Function scope ending, local objects will be destructed" << std::endl;
        return nullptr;
    }
    Rid &rid() override { return rid_; }
};