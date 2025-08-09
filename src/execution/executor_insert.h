/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL
v2. You may obtain a copy of Mulan PSL v2 at:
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
#include "recovery/log_manager.h"
#include "system/sm.h"
#include "transaction/transaction_manager.h"
#include <iostream>
#include <cstring>




class InsertExecutor : public AbstractExecutor {
   private:
    TabMeta tab_;                   // 表的元数据
    std::vector<Value> values_;     // 需要插入的数据
    RmFileHandle *fh_;              // 表的数据文件句柄
    std::string tab_name_;          // 表名称
    Rid rid_;                       // 插入的位置，由于系统默认插入时不指定位置，因此当前rid_在插入后才赋值
    SmManager *sm_manager_;
    
    /**
     * @brief 检查删除写入冲突
     * @param rid 冲突记录的rid
     * @param record 要插入的记录
     * @return true表示是删除写入冲突且记录可见，可以重用槽位
     */
    bool check_DeleteVision(Rid *rid, const RmRecord &record) {
        bool ret = false;
        auto read_view = context_->txn_->GetReadView(context_->txn_mgr_);
        auto version_link = context_->txn_mgr_->GetVersionLink(*rid, tab_name_);
        auto config_record = fh_->get_record(*rid, context_); // 获取冲突的记录
        
        // 没有版本链，可能是从磁盘中加载来的，没有被删除 || 版本链的最后一个记录类型不是删除 || 不是冲突记录
        if (!version_link || !version_link->in_progress_ || 
            strncmp(config_record->data, record.data, config_record->size) != 0) {
            return ret;
        }
        
        // 如果确实是冲突删除的记录，检查是否可见
        ret = true;
        if (!read_view->IsVisible(version_link->prev_.prev_txn_)) { // 如果不可见，直接throw异常
            throw TransactionAbortException(context_->txn_->get_transaction_id(), 
                                          AbortReason::DEADLOCK_PREVENTION);
        }
        // 如果可见，没有必要增加新纪录
        return ret;
    }

public:
  InsertExecutor(SmManager *sm_manager, const std::string &tab_name,
                 std::vector<Value> values, Context *context) {
    sm_manager_ = sm_manager;
    tab_ = sm_manager_->db_.get_table(tab_name);
    values_ = std::move(values); // 使用移动语义避免不必要的拷贝
    tab_name_ = tab_name;
    rid_ = {-1, -1}; // 初始化为无效RID
    if (values_.size() != tab_.cols.size()) {
      throw InvalidValueCountError();
    }
    fh_ = sm_manager_->fhs_.at(tab_name).get();
    context_ = context;
  };

  std::unique_ptr<RmRecord> Next() override {
    std::cout << "[DEBUG] InsertExecutor::Next() called for table: "
              << tab_name_ << std::endl;

    // Make record buffer
    std::cout << "[DEBUG] Creating RmRecord with size: "
              << fh_->get_file_hdr().record_size << std::endl;
    RmRecord rec(fh_->get_file_hdr().record_size);
    std::cout << "[DEBUG] RmRecord created successfully" << std::endl;
    for (size_t i = 0; i < values_.size(); i++) {
      auto &col = tab_.cols[i];
      auto &val = values_[i];
      if (col.type != val.type) {
        throw IncompatibleTypeError(coltype2str(col.type),
                                    coltype2str(val.type));
      }
      // 直接将数据写入rec.data，避免创建shared_ptr<RmRecord>
      if (col.type == TYPE_INT) {
        *(int *)(rec.data + col.offset) = val.int_val;
      } else if (col.type == TYPE_FLOAT) {
        *(float *)(rec.data + col.offset) = val.float_val;
      } else if (col.type == TYPE_STRING) {
        memset(rec.data + col.offset, 0, col.len);
        memcpy(rec.data + col.offset, val.str_val.c_str(),
               std::min((size_t)col.len, val.str_val.size()));
      }
    }

    // 为MV2PL先获取表级意向排他锁
    if (context_->lock_mgr_) {
      bool table_lock_acquired =
          context_->lock_mgr_->lock_IX_on_table(context_->txn_, fh_->GetFd());
      if (!table_lock_acquired) {
        throw TransactionAbortException(context_->txn_->get_transaction_id(),
                                        AbortReason::DEADLOCK_PREVENTION);
      }
    }

    // 唯一索引预检查
    std::cout << "[DEBUG] Starting unique index pre-check, number of indexes: "
              << tab_.indexes.size() << std::endl;
    for (size_t idx_i = 0; idx_i < tab_.indexes.size(); ++idx_i) {
      auto &index = tab_.indexes[idx_i];
      std::cout << "[DEBUG] Processing unique check for index " << idx_i
                << std::endl;

      try {
        auto ih = sm_manager_->ihs_
                      .at(sm_manager_->get_ix_manager()->get_index_name(
                          tab_name_, index.cols))
                      .get();
        std::cout << "[DEBUG] Got index handle for unique check " << idx_i
                  << std::endl;

        char *key = new char[index.col_tot_len];
        std::cout << "[DEBUG] Allocated key buffer for unique check " << idx_i
                  << std::endl;

        int offset = 0;
        for (size_t j = 0; j < index.col_num; ++j) {
          memcpy(key + offset, rec.data + index.cols[j].offset,
                 index.cols[j].len);
          offset += index.cols[j].len;
        }
        std::cout << "[DEBUG] Built key for unique check " << idx_i
                  << std::endl;

        auto leaf_node =
            ih->find_leaf_page(key, Operation::FIND, context_->txn_).first;
        std::cout << "[DEBUG] Found leaf page for unique check " << idx_i
                  << std::endl;

        int idx = leaf_node->lower_bound(key);
        std::cout << "[DEBUG] Got lower bound for unique check " << idx_i
                  << ", idx: " << idx << std::endl;

        if (!(idx == leaf_node->get_size() ||
              ix_compare(leaf_node->get_key(idx), key,
                         leaf_node->file_hdr->col_types_,
                         leaf_node->file_hdr->col_lens_) != 0)) {
          // 找到了相同的键，但需要检查对应记录的MVCC可见性
          Rid found_rid = *leaf_node->get_rid(idx);
          std::cout << "[DEBUG] Found duplicate key in index, checking MVCC visibility for rid(" 
                    << found_rid.page_no << "," << found_rid.slot_no << ")" << std::endl;
          std::cout << "[DEBUG] Current transaction ID: " << context_->txn_->get_transaction_id() << std::endl;
          std::cout << "[DEBUG] Current transaction start_ts: " << context_->txn_->get_start_ts() << std::endl;
          
          // 先尝试获取该记录的排他锁，防止并发冲突
          if (context_->lock_mgr_) {
            bool record_lock_acquired = context_->lock_mgr_->lock_exclusive_on_record(
                context_->txn_, found_rid, fh_->GetFd());
            if (!record_lock_acquired) {
              delete[] key;
              throw TransactionAbortException(context_->txn_->get_transaction_id(),
                                              AbortReason::DEADLOCK_PREVENTION);
            }
          }
          
          try {
            // 尝试获取记录，如果记录对当前事务不可见，get_record会抛出异常或返回空
            std::cout << "[DEBUG] Attempting to get_record for visibility check..." << std::endl;
            auto existing_record = fh_->get_record(found_rid, context_, tab_name_);
            if (existing_record != nullptr) {
              // 记录可见，确实存在重复键
              std::cout << "[DEBUG] Record is visible, key conflict detected - THROWING RMDBError" << std::endl;
              delete[] key;
              throw RMDBError("insert key not unique! --InsertExecutor::Next()");
            } else {
              std::cout << "[DEBUG] get_record returned nullptr, no conflict" << std::endl;
            }
          } catch (const RecordNotFoundError& e) {
            // 记录不可见或已被删除，应该重用这个槽位
            std::cout << "[DEBUG] Record not visible (RecordNotFoundError), will reuse slot: " << e.what() << std::endl;
            // 设置要重用的RID
            rid_ = found_rid;
            delete[] key;
            // 跳出循环，使用这个RID进行插入
            goto reuse_slot;
          } catch (const std::exception& e) {
            std::cout << "[DEBUG] Other exception in get_record: " << e.what() << std::endl;
            throw;
          }
        }

        delete[] key;
        std::cout << "[DEBUG] Completed unique check for index " << idx_i
                  << std::endl;
      } catch (const std::exception &e) {
        std::cout << "[DEBUG] Exception in unique check " << idx_i << ": "
                  << e.what() << std::endl;
        throw;
      }
    }
    std::cout << "[DEBUG] Completed all unique index pre-checks" << std::endl;

    // Insert into record file
    std::cout << "[DEBUG] Inserting record into file" << std::endl;
    
    reuse_slot:
    // 检查是否需要重用现有槽位
    bool is_reusing_slot = (rid_.page_no != -1 && rid_.slot_no != -1);
    if (is_reusing_slot) {
      // 重用现有槽位
      std::cout << "[DEBUG] Reusing existing slot at rid: (" << rid_.page_no << ", "
                << rid_.slot_no << ")" << std::endl;
      fh_->insert_record(rid_, rec.data);
    } else {
      // 分配新槽位
      rid_ = fh_->insert_record(rec.data, context_);
    }
    std::cout << "[DEBUG] Record inserted at rid: (" << rid_.page_no << ", "
              << rid_.slot_no << ")" << std::endl;

    // 为新分配的槽位获取行级排他锁（重用槽位的锁已在唯一性检查时获取）
    if (context_->lock_mgr_ && !is_reusing_slot) {
      bool lock_acquired = context_->lock_mgr_->lock_exclusive_on_record(
          context_->txn_, rid_, fh_->GetFd());
      if (!lock_acquired) {
        throw TransactionAbortException(context_->txn_->get_transaction_id(),
                                        AbortReason::DEADLOCK_PREVENTION);
      }
    }

    // 记录INSERT操作到事务的write_set中以支持回滚
    if (context_->txn_ != nullptr) {
      auto write_record = new WriteRecord(WType::INSERT_TUPLE, tab_name_, rid_);
      context_->txn_->append_write_record(write_record);

      // MVCC: 为新插入的记录设置创建者事务信息
      if (context_->txn_mgr_ != nullptr) {
        // 创建undo日志表示这是一个新插入的记录
        UndoLog undo_log;
        undo_log.is_deleted_ = false;
        // 创建RmRecord的副本用于undo日志
        undo_log.tuple_test_ = new RmRecord(rec);
        undo_log.ts_ = context_->txn_mgr_->GetNextTimestamp(); // 使用当前时间戳
        undo_log.prev_version_ = UndoLink{}; // 新记录没有前一个版本
        
        // 将undo日志添加到事务中
        auto new_undo_link = context_->txn_->AppendUndoLog(undo_log);
        
        // 更新undo链接，标记这个记录是由当前事务创建的
        context_->txn_mgr_->UpdateUndoLink(rid_, new_undo_link, tab_name_);
      }

      // 记录INSERT日志
      if (context_->log_mgr_ != nullptr) {
        // 直接使用rec创建日志记录，避免不必要的拷贝
        InsertLogRecord insert_log(context_->txn_->get_transaction_id(),
                                   rec, rid_, tab_name_,
                                   context_->txn_->get_prev_lsn());
        lsn_t lsn = context_->log_mgr_->add_log_to_buffer(&insert_log);
        context_->txn_->set_prev_lsn(lsn);
      }
    }

    // Insert into index
    std::cout << "[DEBUG] Starting index insertion, number of indexes: "
              << tab_.indexes.size() << std::endl;
    for (size_t i = 0; i < tab_.indexes.size(); ++i) {
      std::cout << "[DEBUG] Processing index " << i << std::endl;
      auto &index = tab_.indexes[i];
      auto ih = sm_manager_->ihs_
                    .at(sm_manager_->get_ix_manager()->get_index_name(
                        tab_name_, index.cols))
                    .get();
      char *key = new char[index.col_tot_len];
      int offset = 0;
      for (size_t j = 0; j < index.col_num; ++j) {
        memcpy(key + offset, rec.data + index.cols[j].offset,
               index.cols[j].len);
        offset += index.cols[j].len;
      }
      std::cout << "[DEBUG] Built key for index " << i << ", inserting entry"
                << std::endl;
      ih->insert_entry(key, rid_, context_->txn_);
      delete[] key;
    }
    return nullptr;
  }
  Rid &rid() override { return rid_; }
};