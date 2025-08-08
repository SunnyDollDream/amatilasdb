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
#include "common/config.h"
#include <iostream>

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
        values_ = std::move(values);  // 使用移动语义避免不必要的拷贝
        tab_name_ = tab_name;
        if (values_.size() != tab_.cols.size()) {
            throw InvalidValueCountError();
        }
        fh_ = sm_manager_->fhs_.at(tab_name).get();
        context_ = context;
    };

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

                auto leaf_node = ih->find_leaf_page(key,Operation::FIND,context_->txn_).first;
                std::cout << "[DEBUG] Found leaf page for unique check " << idx_i << std::endl;
                
                int idx = leaf_node->lower_bound(key);
                std::cout << "[DEBUG] Got lower bound for unique check " << idx_i << ", idx: " << idx << std::endl;
                
                if(!(idx == leaf_node->get_size() || ix_compare(leaf_node->get_key(idx),key,leaf_node->file_hdr->col_types_,leaf_node->file_hdr->col_lens_)!=0)) {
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
        
        // MVCC: 为新插入的记录设置版本信息（在获取锁之后执行）
        if (context_->txn_ != nullptr && context_->txn_mgr_ != nullptr) {
            std::cout << "[DEBUG] InsertExecutor::Next() - Setting MVCC info for new record" << std::endl;
            std::cout << "[DEBUG] InsertExecutor::Next() - Current transaction ID: " << context_->txn_->get_transaction_id() 
                      << ", start_ts: " << context_->txn_->get_start_ts() << std::endl;
            std::cout << "[DEBUG] InsertExecutor::Next() - Record inserted at rid: (" << rid_.page_no << ", " << rid_.slot_no << ")" << std::endl;
            
            // 创建版本链接，新插入的记录没有前一个版本
            VersionUndoLink version_link;
            version_link.prev_.prev_txn_ = INVALID_TXN_ID; // 新记录没有前一个版本
            version_link.prev_.prev_log_idx_ = 0;
            
            std::cout << "[DEBUG] InsertExecutor::Next() - Creating version link with prev_txn: " << version_link.prev_.prev_txn_ 
                      << ", prev_log_idx: " << version_link.prev_.prev_log_idx_ << std::endl;
            
            context_->txn_mgr_->UpdateVersionLink(rid_, version_link, tab_name_);
            std::cout << "[DEBUG] InsertExecutor::Next() - Version link updated successfully" << std::endl;
            
            // 设置记录的元数据信息（时间戳为当前事务的开始时间戳）
            TupleMeta tuple_meta;
            tuple_meta.ts_ = context_->txn_->get_start_ts();
            tuple_meta.is_deleted_ = false;
            
            std::cout << "[DEBUG] InsertExecutor::Next() - Set MVCC tuple meta: ts=" << tuple_meta.ts_ 
                      << ", is_deleted=" << tuple_meta.is_deleted_ << std::endl;
            
            // 将tuple_meta存储到TransactionManager中
            context_->txn_mgr_->SetTupleMeta(tab_name_, rid_, tuple_meta);
            std::cout << "[DEBUG] InsertExecutor::Next() - MVCC version info setup completed" << std::endl;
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