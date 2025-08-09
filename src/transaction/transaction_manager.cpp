/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "transaction_manager.h"
#include "../record/rm_file_handle.h"
#include "../system/sm_manager.h"
#include "system/sm_meta.h"
#include "transaction.h"
#include "txn_defs.h"
#include <iostream>
#include <mutex>

std::unordered_map<txn_id_t, Transaction *> TransactionManager::txn_map = {};

// 7t
/**
 * @description: 事务的开始方法
 * @return {Transaction*} 开始事务的指针
 * @param {Transaction*} txn
 * 事务指针，空指针代表需要创建新事务，否则开始已有事务
 * @param {LogManager*} log_manager 日志管理器指针
 */
Transaction *TransactionManager::begin(Transaction *txn,
                                       LogManager *log_manager) {
  // Todo:
  // 1. 判断传入事务参数是否为空指针
  // 2. 如果为空指针，创建新事务
  // 3. 把开始事务加入到全局事务表中
  // 4. 返回当前事务指针
  // 如果需要支持MVCC请在上述过程中添加代码

  // 1. 判断传入事务参数是否为空指针
  if (txn == nullptr) {
    txn = new Transaction(next_txn_id_.fetch_add(1), IsolationLevel::REPEATABLE_READ);
  }
  
  std::unique_lock<std::mutex> lock(latch_);
  // 2. 设置事务状态为 GROWING
  txn->set_state(TransactionState::GROWING);
  
  // 3. 将事务加入到全局事务表中
  txn_map[txn->get_transaction_id()] = txn;
  lock.unlock();

  // 新增：注册为活跃事务
  RegisterActiveTransaction(txn->get_transaction_id());
  
  // 4. MVCC: 分配读时间戳
  assign_read_timestamp(txn);

  // 创建事务的ReadView，固定整个事务期间的可见性快照
  auto read_view = CreateReadViewForTransaction(txn);
  txn->SetReadView(read_view);
  
  // 5. 记录 BEGIN 日志
  BeginLogRecord log_record(txn->get_transaction_id());
  log_record.prev_lsn_ = txn->get_prev_lsn();
  lsn_t lsn = log_manager->add_log_to_buffer(&log_record);
  txn->set_prev_lsn(lsn);
  
  return txn;
}

/**
 * @description: 事务的提交方法
 * @param {Transaction*} txn 需要提交的事务
 * @param {LogManager*} log_manager 日志管理器指针
 */
void TransactionManager::commit(Transaction *txn, LogManager *log_manager) {
    // Todo:
    // 1. 如果存在未提交的写操作，提交所有的写操作
    // 2. 释放所有锁
    // 3. 释放事务相关资源，eg.锁集
    // 4. 把事务日志刷入磁盘中
    // 5. 更新事务状态
    // 如果需要支持MVCC请在上述过程中添加代码

    // 1. 提交前验证事务（检查写写冲突）
    if (!ValidateTransaction(txn)) {
        // 验证失败，回滚事务
        abort(txn, log_manager);
        throw TransactionAbortException(txn->get_transaction_id(), AbortReason::LOCK_ON_SHIRINKING);
    }

    // 2. MVCC: 分配提交时间戳
    assign_commit_timestamp(txn);
    
    // 3. MVCC: 更新所有撤销日志的时间戳
    size_t undo_log_num = txn->GetUndoLogNum();
    std::cout << "[COMMIT_DEBUG] Committing transaction " << txn->get_transaction_id() << " with commit_ts=" << txn->get_commit_ts() << std::endl;
    std::cout << "[COMMIT_DEBUG] Updating " << undo_log_num << " undo logs" << std::endl;
    for (size_t i = 0; i < undo_log_num; i++) {
        auto undo_log = txn->GetUndoLog(i);
        std::cout << "[COMMIT_DEBUG] Undo log " << i << " before: ts_=" << undo_log.ts_ << std::endl;
        undo_log.ts_ = txn->get_commit_ts();
        txn->ModifyUndoLog(i, undo_log);
        std::cout << "[COMMIT_DEBUG] Undo log " << i << " after: ts_=" << undo_log.ts_ << std::endl;
    }
    
    // 4. MVCC: 标记所有版本为已提交状态
    auto write_set = txn->get_write_set();
    for (auto* write_record : *write_set) {
        MarkVersionCommitted(write_record->GetRid(), txn->get_transaction_id());
    }
    
    // 5. 设置事务状态为 COMMITTED
    txn->set_state(TransactionState::COMMITTED);
    
    // 6. 记录 COMMIT 日志
    CommitLogRecord commit_log(txn->get_transaction_id());
    lsn_t lsn = log_manager->add_log_to_buffer(&commit_log);
    txn->set_prev_lsn(lsn);
    
    // 7. 释放所有锁
    auto lock_set = txn->get_lock_set();
    std::unordered_set<LockDataId> lock_set_copy = *lock_set;
    for (auto &lock_data_id : lock_set_copy) {
        lock_manager_->unlock(txn, lock_data_id);
    }
    lock_set->clear();
    
    // 8. 从活跃事务中注销
    UnregisterActiveTransaction(txn->get_transaction_id());
    
    // 9. 清理 ReadView
    txn->ClearReadView();
    
    // 10. 根据undo log类型进行差异化处理
    cleanup_transaction_on_commit(txn);
    
    // 11. 清理 write_set
    for (auto *write_record : *write_set) {
        delete write_record;
    }
    write_set->clear();
    
    // 12. 日志刷入磁盘
    log_manager->flush_log_to_disk();
    
    // 13. 触发定期清理检查
    committed_txn_count_++;
    if (committed_txn_count_ % CLEANUP_CHECK_INTERVAL == 0) {
        // 触发清理操作
        perform_purge_operations();
    }
}

/**
 * @description: 事务的终止（回滚）方法
 * @param {Transaction *} txn 需要回滚的事务
 * @param {LogManager} *log_manager 日志管理器指针
 */
void TransactionManager::abort(Transaction *txn, LogManager *log_manager) {
    // Todo:
    // 1. 回滚所有写操作
    // 2. 释放所有锁
    // 3. 清空事务相关资源，eg.锁集
    // 4. 把事务日志刷入磁盘中
    // 5. 更新事务状态
    // 如果需要支持MVCC请在上述过程中添加代码

    // 1. 设置事务状态为 ABORTED
    txn->set_state(TransactionState::ABORTED);
    
    // 2. MVCC: 从水位线跟踪中移除事务
    if (txn->get_read_ts() != 0) {  // 检查是否已分配读时间戳
        running_txns_.RemoveTxn(txn->get_read_ts());
    }
    
    // 3. MVCC: 清理已回滚的版本和undo_log时间戳
    auto write_set = txn->get_write_set();
    
    // 首先清理undo_log的时间戳，标记为已回滚
    size_t undo_log_num = txn->GetUndoLogNum();
    std::cout << "[ABORT_DEBUG] Cleaning up " << undo_log_num << " undo logs for aborted transaction " << txn->get_transaction_id() << std::endl;
    for (size_t i = 0; i < undo_log_num; i++) {
        auto undo_log = txn->GetUndoLog(i);
        std::cout << "[ABORT_DEBUG] Undo log " << i << " before cleanup: ts_=" << undo_log.ts_ << std::endl;
        // 将时间戳设置为一个特殊值，表示已回滚（使用-2表示已回滚）
        undo_log.ts_ = -2;  // ABORTED_TS
        txn->ModifyUndoLog(i, undo_log);
        std::cout << "[ABORT_DEBUG] Undo log " << i << " after cleanup: ts_=" << undo_log.ts_ << std::endl;
    }
    
    // 然后清理版本链
    for (auto *write_record : *write_set) {
        if (write_record->GetWriteType() == WType::UPDATE_TUPLE || 
            write_record->GetWriteType() == WType::DELETE_TUPLE) {
            CleanupAbortedVersion(write_record->GetRid(), txn->get_transaction_id());
        }
    }
    
    // 4. 回滚所有写操作
    for (auto i = write_set->rbegin(); i != write_set->rend(); i++) {
        WriteRecord *write_record = *i;
        auto &tab_name = write_record->GetTableName();
        auto &rid = write_record->GetRid();
        auto type = write_record->GetWriteType();

        // 获取表的文件句柄
        auto &fh = sm_manager_->fhs_[tab_name];
        auto &tab_meta = sm_manager_->db_.get_table(tab_name);

        switch (type) {
        case WType::INSERT_TUPLE: {
            // 回滚插入：删除索引项，并标记版本为已回滚（不删除版本链）
            auto insert_record = fh->get_record(rid, nullptr);
            
            // 删除索引项
            for (size_t idx = 0; idx < tab_meta.indexes.size(); ++idx) {
                auto &index = tab_meta.indexes[idx];
                auto index_handle =
                    sm_manager_->ihs_
                        .at(sm_manager_->get_ix_manager()->get_index_name(tab_name,
                                                                          index.cols))
                        .get();
                char *key = new char[index.col_tot_len];
                int offset = 0;
                for (int j = 0; j < index.col_num; ++j) {
                    memcpy(key + offset, insert_record->data + index.cols[j].offset,
                           index.cols[j].len);
                    offset += index.cols[j].len;
                }
                index_handle->delete_entry(key, txn);
                delete[] key;
            }
            // 对于INSERT操作，不清理版本链，记录已通过undo log时间戳标记为已回滚
            // 这样记录仍然存在但对所有事务都不可见
            break;
        }
        case WType::DELETE_TUPLE: {
            // 回滚删除：由于在提交时才真正删除，因此回滚时无需重新插入
            // DELETE操作在MVCC中是逻辑删除，回滚时只需清理版本链即可
            break;
        }
        case WType::UPDATE_TUPLE: {
            // 回滚更新：恢复数据记录和索引
            auto update_current_record = fh->get_record(rid, nullptr);

            // 更新索引：删除当前记录的索引项，插入原始记录的索引项
            for (size_t idx = 0; idx < tab_meta.indexes.size(); ++idx) {
                auto &index = tab_meta.indexes[idx];
                auto index_handle =
                    sm_manager_->ihs_
                        .at(sm_manager_->get_ix_manager()->get_index_name(tab_name,
                                                                          index.cols))
                        .get();

                // 删除当前记录的索引项
                char *current_key = new char[index.col_tot_len];
                int offset = 0;
                for (int j = 0; j < index.col_num; ++j) {
                    memcpy(current_key + offset,
                           update_current_record->data + index.cols[j].offset,
                           index.cols[j].len);
                    offset += index.cols[j].len;
                }
                index_handle->delete_entry(current_key, txn);
                delete[] current_key;

                // 插入原始记录的索引项
                char *original_key = new char[index.col_tot_len];
                offset = 0;
                for (int j = 0; j < index.col_num; ++j) {
                    memcpy(original_key + offset,
                           write_record->GetRecord().data + index.cols[j].offset,
                           index.cols[j].len);
                    offset += index.cols[j].len;
                }
                index_handle->insert_entry(original_key, rid, txn);
                delete[] original_key;
            }

            // 恢复记录到原始状态
            fh->update_record(rid, write_record->GetRecord().data, nullptr);
            
            // 对于UPDATE操作，不清理版本链，只标记undo log为已回滚
            // 这样可以保持记录的可见性
            break;
        }
        }
    }

    // 5. 记录 ABORT 日志
    AbortLogRecord log_record(txn->get_transaction_id());
    log_record.prev_lsn_ = txn->get_prev_lsn();
    lsn_t lsn = log_manager->add_log_to_buffer(&log_record);
    txn->set_prev_lsn(lsn);
    
    // 6. 释放所有锁
    auto lock_set = txn->get_lock_set();
    auto lock_set_copy = *lock_set;
    for (auto &lock_data_id : lock_set_copy) {
        lock_manager_->unlock(txn, lock_data_id);
    }
    lock_set->clear();

    // 7. 从活跃事务中注销
    UnregisterActiveTransaction(txn->get_transaction_id());

    // 8. 清理 ReadView
    txn->ClearReadView();
    
    // 9. 清理 write_set
    for (auto *write_record : *write_set) {
        delete write_record;
    }
    write_set->clear();

    // 11. 日志刷入磁盘
    log_manager->flush_log_to_disk();
}

// MVCC相关方法实现

/**
 * @description: 更新元组的undo链接
 * @param {Rid} rid 记录ID
 * @param {UndoLink} prev_link undo链接
 * @param {std::function} check 检查函数
 */
bool TransactionManager::UpdateUndoLink(Rid rid,
                                        std::optional<UndoLink> prev_link,
                                        std::function<bool(std::optional<UndoLink>)> &&check) {
  // 获取页面ID和槽偏移
  page_id_t page_id = rid.page_no;
  slot_offset_t slot_offset = rid.slot_no;
  
  std::unique_lock<std::shared_mutex> lock(version_info_mutex_);
  
  // 获取当前值进行检查
  std::optional<UndoLink> current_link;
  auto page_it = version_info_.find(page_id);
  if (page_it != version_info_.end()) {
    auto page_info = page_it->second;
    std::shared_lock<std::shared_mutex> page_lock(page_info->mutex_);
    auto slot_it = page_info->prev_version_.find(slot_offset);
    if (slot_it != page_info->prev_version_.end()) {
      current_link = slot_it->second.prev_;
    }
  }
  
  // 执行检查函数
  if (check && !check(current_link)) {
    return false;
  }
  
  // 获取或创建页面版本信息
  if (page_it == version_info_.end()) {
    if (prev_link.has_value()) {
      version_info_[page_id] = std::make_shared<PageVersionInfo>();
      page_it = version_info_.find(page_id);
    } else {
      return true; // 没有版本信息且要删除，直接返回成功
    }
  }
  
  auto page_info = page_it->second;
  std::unique_lock<std::shared_mutex> page_lock(page_info->mutex_);
  
  if (prev_link.has_value()) {
    // 创建VersionUndoLink并设置
    VersionUndoLink version_link;
    version_link.prev_ = prev_link.value();
    page_info->prev_version_[slot_offset] = version_link;
  } else {
    // 删除版本信息
    page_info->prev_version_.erase(slot_offset);
    if (page_info->prev_version_.empty()) {
      page_lock.unlock();
      version_info_.erase(page_id);
    }
  }
  return true;
}

/**
 * @description: 更新元组的版本链接
 * @param {Rid} rid 记录ID
 * @param {VersionUndoLink} prev_version 版本链接
 * @param {std::function} check 检查函数
 */
bool TransactionManager::UpdateVersionLink(
    Rid rid, std::optional<VersionUndoLink> prev_version,
    std::function<bool(std::optional<VersionUndoLink>)> &&check) {
  page_id_t page_id = rid.page_no;
  slot_offset_t slot_offset = rid.slot_no;
  
  std::unique_lock<std::shared_mutex> lock(version_info_mutex_);
  
  // 获取当前值进行检查
  std::optional<VersionUndoLink> current_version;
  auto page_it = version_info_.find(page_id);
  if (page_it != version_info_.end()) {
    auto page_info = page_it->second;
    std::shared_lock<std::shared_mutex> page_lock(page_info->mutex_);
    auto slot_it = page_info->prev_version_.find(slot_offset);
    if (slot_it != page_info->prev_version_.end()) {
      current_version = slot_it->second;
    }
  }
  
  // 执行检查函数
  if (check && !check(current_version)) {
    return false;
  }
  
  if (page_it == version_info_.end()) {
    if (prev_version.has_value()) {
      version_info_[page_id] = std::make_shared<PageVersionInfo>();
      page_it = version_info_.find(page_id);
    } else {
      return true;
    }
  }
  
  auto page_info = page_it->second;
  std::unique_lock<std::shared_mutex> page_lock(page_info->mutex_);
  
  if (prev_version.has_value()) {
    page_info->prev_version_[slot_offset] = prev_version.value();
  } else {
    page_info->prev_version_.erase(slot_offset);
    if (page_info->prev_version_.empty()) {
      page_lock.unlock();
      version_info_.erase(page_id);
    }
  }
  return true;
}

/**
 * @description: 获取元组的undo链接
 * @param {Rid} rid 记录ID
 * @return {std::optional<UndoLink>} undo链接
 */
std::optional<UndoLink>
TransactionManager::GetUndoLink(Rid rid) {
  page_id_t page_id = rid.page_no;
  slot_offset_t slot_offset = rid.slot_no;
  
  std::shared_lock<std::shared_mutex> lock(version_info_mutex_);
  
  auto page_it = version_info_.find(page_id);
  if (page_it == version_info_.end()) {
    return std::nullopt;
  }
  
  auto page_info = page_it->second;
  std::shared_lock<std::shared_mutex> page_lock(page_info->mutex_);
  
  auto slot_it = page_info->prev_version_.find(slot_offset);
  if (slot_it != page_info->prev_version_.end()) {
    return slot_it->second.prev_;
  }
  
  return std::nullopt;
}

/**
 * @description: 获取元组的版本链接
 * @param {Rid} rid 记录ID
 * @return {std::optional<VersionUndoLink>} 版本链接
 */
std::optional<VersionUndoLink>
TransactionManager::GetVersionLink(Rid rid) {
  page_id_t page_id = rid.page_no;
  slot_offset_t slot_offset = rid.slot_no;
  
  std::shared_lock<std::shared_mutex> lock(version_info_mutex_);
  
  auto page_it = version_info_.find(page_id);
  if (page_it == version_info_.end()) {
    return std::nullopt;
  }
  
  auto page_info = page_it->second;
  std::shared_lock<std::shared_mutex> page_lock(page_info->mutex_);
  
  auto slot_it = page_info->prev_version_.find(slot_offset);
  if (slot_it != page_info->prev_version_.end()) {
    return slot_it->second;
  }
  
  return std::nullopt;
}

/**
 * @description: 获取undo日志（可选）
 * @param {UndoLink} undo_link undo链接
 * @return {std::optional<UndoLog>} undo日志
 */
std::optional<UndoLog>
TransactionManager::GetUndoLogOptional(UndoLink undo_link) {
  if (!undo_link.IsValid()) {
    return std::nullopt;
  }

  auto txn = get_transaction(undo_link.prev_txn_);
  if (txn == nullptr) {
    return std::nullopt;
  }

  return txn->GetUndoLog(undo_link.prev_log_idx_);
}

/**
 * @description: 获取undo日志
 * @param {UndoLink} undo_link undo链接
 * @return {UndoLog} undo日志
 */
UndoLog TransactionManager::GetUndoLog(UndoLink undo_link) {
  auto opt_log = GetUndoLogOptional(undo_link);
  if (!opt_log.has_value()) {
    throw std::runtime_error("Invalid undo link");
  }
  return opt_log.value();
}

/**
 * @description: 获取水印时间戳
 * @return {timestamp_t} 水印时间戳
 */
timestamp_t TransactionManager::GetWatermark() {
  return running_txns_.GetWatermark();
}

/**
 * @description: 垃圾回收
 */
void TransactionManager::GarbageCollection() {
  auto watermark = GetWatermark();

  // 清理已提交且时间戳小于水印的事务
  std::unique_lock<std::mutex> lock(latch_);
  auto it = txn_map.begin();
  while (it != txn_map.end()) {
    auto *txn = it->second;
    if ((txn->get_state() == TransactionState::COMMITTED ||
         txn->get_state() == TransactionState::ABORTED) &&
        txn->get_commit_ts() < watermark) {
      delete txn;
      it = txn_map.erase(it);
    } else {
      ++it;
    }
  }
}





/** MVCC ReadView相关方法实现 */

/**
 * @brief 为事务创建ReadView
 * @param txn 事务指针
 * @return std::shared_ptr<ReadView> 创建的ReadView
 */
std::shared_ptr<ReadView> TransactionManager::CreateReadViewForTransaction(Transaction* txn) {
  // 对于REPEATABLE_READ隔离级别，如果已有ReadView则复用
  if (txn->get_isolation_level() == IsolationLevel::REPEATABLE_READ && txn->HasReadView()) {
    return txn->GetCurrentReadView();
  }
  
  // 获取当前活跃事务列表
  std::vector<txn_id_t> active_txns;
  {
    std::lock_guard<std::mutex> lock(active_txns_mutex_);
    for (const auto& txn_id : active_transaction_ids_) {
      if (txn_id != txn->get_transaction_id()) {
        active_txns.push_back(txn_id);
      }
    }
  }
  
  // 创建ReadView
  auto read_view = ReadView::CreateReadView(
    txn->get_transaction_id(),
    active_txns,
    next_txn_id_.load()
  );
  
  // 设置到事务中
  txn->SetReadView(read_view);
  
  return read_view;
}



/**
 * @brief 获取元组的可见性（带table_name参数）
 * @param rid 记录ID
 * @param txn 事务指针
 * @param table_name 表名
 * @return TupleVisibility 可见性状态
 */
TransactionManager::TupleVisibility TransactionManager::GetTupleVisibility(const Rid& rid, Transaction* txn, const std::string& table_name) {
  std::cout << "[MVCC_DEBUG] ========== GetTupleVisibility START ==========" << std::endl;
  std::cout << "[MVCC_DEBUG] Table: " << table_name << ", RID(" << rid.page_no << "," << rid.slot_no << ")" << std::endl;
  std::cout << "[MVCC_DEBUG] Current txn_id: " << txn->get_transaction_id() << ", state: " << static_cast<int>(txn->get_state()) << std::endl;
  std::cout << "[MVCC_DEBUG] Isolation level: " << static_cast<int>(txn->get_isolation_level()) << std::endl;
  
  // 获取版本链接
  auto version_link = GetVersionLink(rid);
  if (!version_link.has_value()) {
    std::cout << "[MVCC_DEBUG] No version link found for RID(" << rid.page_no << "," << rid.slot_no << ")" << std::endl;
    std::cout << "[MVCC_DEBUG] Returning VISIBLE (base version)" << std::endl;
    std::cout << "[MVCC_DEBUG] ========== GetTupleVisibility END ==========" << std::endl;
    return TupleVisibility::VISIBLE; // 没有版本信息，原始版本可见
  }
  
  std::cout << "[MVCC_DEBUG] Version link found:" << std::endl;
  std::cout << "[MVCC_DEBUG]   - in_progress: " << version_link->in_progress_ << std::endl;
  std::cout << "[MVCC_DEBUG]   - prev_txn: " << version_link->prev_.prev_txn_ << std::endl;
  std::cout << "[MVCC_DEBUG]   - last_txn_id: " << version_link->last_txn_id_ << std::endl;
  std::cout << "[MVCC_DEBUG]   - last_is_deleted: " << version_link->last_is_deleted_ << std::endl;
  
  // 获取或创建ReadView
  auto read_view = txn->GetReadView(this);
  std::cout << "[MVCC_DEBUG] Current ReadView: " << (read_view ? "exists" : "null") << std::endl;
  if (!read_view) {
    std::cout << "[MVCC_DEBUG] Creating new ReadView for transaction " << txn->get_transaction_id() << std::endl;
    read_view = CreateReadViewForTransaction(txn);
    std::cout << "[MVCC_DEBUG] ReadView created with min_trx_id: " << read_view->min_trx_id_ << ", max_trx_id: " << read_view->max_trx_id_ << std::endl;
    std::cout << "[MVCC_DEBUG] Active transactions count: " << read_view->m_ids_.size() << std::endl;
  } else {
    std::cout << "[MVCC_DEBUG] Using existing ReadView with min_trx_id: " << read_view->min_trx_id_ << ", max_trx_id: " << read_view->max_trx_id_ << std::endl;
  }
  
  // 首先检查是否是当前事务的修改
  if (version_link->in_progress_ && version_link->prev_.prev_txn_ == txn->get_transaction_id()) {
    std::cout << "[MVCC_DEBUG] Current transaction's modification (txn_id: " << txn->get_transaction_id() << "), returning VISIBLE" << std::endl;
    auto undo_log_opt = GetUndoLogOptional(version_link->prev_);
    if (undo_log_opt.has_value() && undo_log_opt->is_deleted_) {
      std::cout << "[MVCC_DEBUG] Current transaction's DELETE operation, returning DELETED" << std::endl;
      std::cout << "[MVCC_DEBUG] ========== GetTupleVisibility END ==========" << std::endl;
      return TupleVisibility::DELETED;
    }
    std::cout << "[MVCC_DEBUG] ========== GetTupleVisibility END ==========" << std::endl;
    return TupleVisibility::VISIBLE;
  }
  
  // 如果版本链正在进行中但不是当前事务的修改，则不可见
  if (version_link->in_progress_) {
    std::cout << "[MVCC_DEBUG] Version in progress by other transaction (txn_id: " << version_link->prev_.prev_txn_ << " != " << txn->get_transaction_id() << "), record not visible" << std::endl;
    // 对于其他事务正在进行的修改，记录不可见（防止脏读）
    auto undo_log_opt = GetUndoLogOptional(version_link->prev_);
    if (undo_log_opt.has_value() && undo_log_opt->tuple_test_ != nullptr) {
      // 这是UPDATE操作，但其他事务未提交，所以不可见
      std::cout << "[MVCC_DEBUG] Other transaction's uncommitted UPDATE, returning INVISIBLE" << std::endl;
      std::cout << "[MVCC_DEBUG] ========== GetTupleVisibility END ==========" << std::endl;
      return TupleVisibility::INVISIBLE;
    } else {
      // 这是INSERT操作，记录不可见
      std::cout << "[MVCC_DEBUG] Other transaction's uncommitted INSERT, returning INVISIBLE" << std::endl;
      std::cout << "[MVCC_DEBUG] ========== GetTupleVisibility END ==========" << std::endl;
      return TupleVisibility::INVISIBLE;
    }
  }
  
  // 遍历版本链，寻找可见版本
  auto current_link = version_link->prev_;
  std::optional<UndoLog> undo_log_opt;
  int version_count = 0;
  
  std::cout << "[MVCC_DEBUG] Starting version chain traversal..." << std::endl;
  
  while (current_link.IsValid()) {
    version_count++;
    std::cout << "[MVCC_DEBUG] Checking version " << version_count << ", txn_id=" << current_link.prev_txn_ << ", log_idx=" << current_link.prev_log_idx_ << std::endl;
    
    undo_log_opt = GetUndoLogOptional(current_link);
    if (!undo_log_opt.has_value()) {
      std::cout << "[MVCC_DEBUG] No undo log found for version " << version_count << ", breaking chain traversal" << std::endl;
      break;
    }
    
    const auto& undo_log = *undo_log_opt;
    std::cout << "[MVCC_DEBUG] Version " << version_count << " details: ts=" << undo_log.ts_ << ", is_deleted=" << undo_log.is_deleted_ << std::endl;
    
    bool visible = IsVersionVisible(current_link, undo_log, read_view, txn);
    std::cout << "[MVCC_DEBUG] Version " << version_count << " visibility check result: " << visible << std::endl;
    
    if (visible) {
      if (undo_log.is_deleted_) {
        std::cout << "[MVCC_DEBUG] Found visible deleted version (version " << version_count << "), returning DELETED" << std::endl;
        std::cout << "[MVCC_DEBUG] ========== GetTupleVisibility END ==========" << std::endl;
        return TupleVisibility::DELETED;
      }
      std::cout << "[MVCC_DEBUG] Found visible version (version " << version_count << "), returning VISIBLE" << std::endl;
      std::cout << "[MVCC_DEBUG] ========== GetTupleVisibility END ==========" << std::endl;
      return TupleVisibility::VISIBLE;
    }
    
    current_link = undo_log.prev_version_;
    std::cout << "[MVCC_DEBUG] Moving to next version in chain..." << std::endl;
  }
  
  // 版本链中没有可见版本，检查基础版本是否可见
  std::cout << "[MVCC_DEBUG] No visible version found in chain (checked " << version_count << " versions), checking base version" << std::endl;
  if (undo_log_opt.has_value()) {
    std::cout << "[MVCC_DEBUG] Last undo log details: tuple_test=" << (undo_log_opt->tuple_test_ ? "not null" : "null") << ", tuple_last=" << (undo_log_opt->tuple_last_ ? "not null" : "null") << std::endl;
    if (undo_log_opt->tuple_test_ != nullptr) {
      // 这是一个UPDATE操作，需要检查基础版本的可见性
      // 基础版本默认认为是已提交的，但需要通过ReadView检查
      std::cout << "[MVCC_DEBUG] UPDATE operation detected, checking base version visibility" << std::endl;
      // 对于基础版本，我们需要检查它是否在当前事务的ReadView中可见
      // 如果基础版本是在当前事务开始之前提交的，则可见
      // 这里我们假设基础版本是在事务开始之前就存在的原始数据，应该可见
      std::cout << "[MVCC_DEBUG] Assuming base version is visible (pre-existing data), returning VISIBLE" << std::endl;
      std::cout << "[MVCC_DEBUG] ========== GetTupleVisibility END ==========" << std::endl;
      return TupleVisibility::VISIBLE;
    } else {
      // 这是一个INSERT操作且版本链中没有可见版本，整个记录不可见
      std::cout << "[MVCC_DEBUG] INSERT operation not visible (no visible versions in chain), returning INVISIBLE" << std::endl;
      std::cout << "[MVCC_DEBUG] ========== GetTupleVisibility END ==========" << std::endl;
      return TupleVisibility::INVISIBLE;
    }
  } else {
    // 没有undo log但有版本链接，说明基础版本存在且可见
    std::cout << "[MVCC_DEBUG] No undo log but has version link, base version assumed visible" << std::endl;
    std::cout << "[MVCC_DEBUG] ========== GetTupleVisibility END ==========" << std::endl;
    return TupleVisibility::VISIBLE;
  }
}

/**
 * @brief 获取元组的可见性（返回详细结果）
 * @param rid 记录ID
 * @param current_txn 事务指针
 * @return TupleVisibilityResult 可见性状态
 */
TransactionManager::TupleVisibilityResult TransactionManager::GetTupleVisibility(Rid rid, Transaction* current_txn) {
  TupleVisibilityResult result;
  result.is_visible = false;
  result.is_current_txn_version = false;
  
  // 获取或创建ReadView（RR隔离级别：整个事务期间使用同一个ReadView）
  std::shared_ptr<ReadView> read_view = nullptr;
  if (current_txn != nullptr) {
    read_view = current_txn->GetReadView(this);  // 对于RR，这会复用已创建的ReadView
  }
  
  // 获取最新版本链
  auto version_link = GetVersionLink(rid);
  if (!version_link.has_value()) {
    // 没有版本链，基础版本可见
    result.is_visible = true;
    return result;
  }
  
  // 至少有一个版本，遍历版本链，使用ReadView标准可见性规则
  auto current_link = version_link->prev_;

  // 移除错误的当前事务检查逻辑，让所有版本都通过标准的可见性检查
  
  std::optional<UndoLog> undo_log_opt;
  while (current_link.IsValid()) {
    undo_log_opt = GetUndoLogOptional(current_link);
    if (!undo_log_opt.has_value()) {
      break;
    }
    
    const auto& undo_log = *undo_log_opt;
    // 使用新的ReadView可见性判断
    if (IsVersionVisible(current_link, undo_log, read_view, current_txn)) {
      if (undo_log.is_deleted_) {
        // 如果是删除标记，直接返回不可见
        result.is_visible = false;
        return result;
      }
      result.is_visible = true;
      
      // 找到可见版本，返回完整记录
      // 对于UPDATE操作，tuple_test_是修改前的数据，tuple_last_是修改后的数据
      // 我们应该返回修改前的数据（tuple_test_），因为这是该版本应该显示的内容
      if (undo_log.tuple_test_ != nullptr) {
        result.visible_record = RmRecord(*undo_log.tuple_test_);
      } else if (undo_log.tuple_last_ != nullptr) {
        // 对于INSERT操作，只有tuple_last_，返回插入的记录
        result.visible_record = RmRecord(*undo_log.tuple_last_);
      }
      return result;
    }
    
    current_link = undo_log.prev_version_;
  }
  
  // 版本链中没有可见版本，检查基础版本是否可见
  // 如果版本链的最后一个版本是INSERT操作且不可见，则整个记录不可见
  // 如果版本链的最后一个版本是UPDATE操作且不可见，则需要检查基础版本的可见性
  if (undo_log_opt.has_value()) {
    if (undo_log_opt->tuple_test_ != nullptr) {
      // 这是一个UPDATE操作，需要检查基础版本的可见性
      // 基础版本的事务ID应该从版本链的起始获取
      // 对于基础版本，我们认为它是已提交的，所以需要通过ReadView检查
      result.is_visible = false;  // 默认不可见，除非通过可见性检查
      result.visible_record = RmRecord(*undo_log_opt->tuple_test_);
    } else {
      // 这是一个INSERT操作且不可见，整个记录不可见
      result.is_visible = false;
    }
  } else {
    // 没有版本链但有版本链接，基础版本默认不可见
    result.is_visible = false;
  }
  
  return result;
}

// 新增的MVCC相关方法实现

/**
 * @brief 分配读时间戳
 * @param txn 事务指针
 * @return timestamp_t 分配的读时间戳
 */
timestamp_t TransactionManager::assign_read_timestamp(Transaction* txn) {
  // 读时间戳设置为最后一次提交的时间戳
  // 这保证事务只能看到在其开始之前已提交的数据
  std::unique_lock<std::mutex> lock(latch_commit_ts_);
  timestamp_t read_ts = last_commit_ts_.load();
  
  // 设置事务的读时间戳
  txn->set_read_ts(read_ts);
  
  // 将事务添加到水位线跟踪中
  running_txns_.AddTxn(read_ts);
  
  return read_ts;
}

/**
 * @brief 分配提交时间戳
 * @param txn 事务指针
 * @return timestamp_t 分配的提交时间戳
 */
timestamp_t TransactionManager::assign_commit_timestamp(Transaction* txn) {
  std::unique_lock<std::mutex> lock(latch_commit_ts_);
  // 分配递增的提交时间戳
  timestamp_t commit_ts = next_timestamp_.fetch_add(1);
  
  // 设置事务的提交时间戳
  txn->set_commit_ts(commit_ts);
  
  // 更新最后提交时间戳
  last_commit_ts_.store(commit_ts);
  
  // 从水位线跟踪中移除事务
  running_txns_.RemoveTxn(txn->get_read_ts());
  
  // 更新水位线的提交时间戳
  running_txns_.UpdateCommitTs(commit_ts);
  
  return commit_ts;
}

/**
 * @brief 标记版本为已提交状态
 * @param rid 记录ID
 * @param txn_id 事务ID
 */
void TransactionManager::MarkVersionCommitted(Rid rid, txn_id_t txn_id) {
  // 实现标记版本为已提交的逻辑
}

/**
 * @brief 清理已中止的版本
 * @param rid 记录ID
 * @param txn_id 事务ID
 */
void TransactionManager::CleanupAbortedVersion(Rid rid, txn_id_t txn_id) {
  // 获取当前版本链
  auto current_version_link = GetVersionLink(rid);
  if (!current_version_link.has_value()) {
    return; // 没有版本链，无需清理
  }
  
  // 如果最新版本就是要清理的事务创建的，需要恢复到前一个版本
  if (current_version_link->last_txn_id_ == txn_id) {
    // 获取前一个版本的信息
    auto current_undo_link = current_version_link->prev_;
    if (current_undo_link.IsValid()) {
      auto undo_log_opt = GetUndoLogOptional(current_undo_link);
      if (undo_log_opt.has_value()) {
        // 恢复到前一个版本
        VersionUndoLink prev_version_link;
        prev_version_link.prev_ = undo_log_opt->prev_version_;
        prev_version_link.in_progress_ = false;
        prev_version_link.last_txn_id_ = current_undo_link.prev_txn_;
        prev_version_link.last_is_deleted_ = undo_log_opt->is_deleted_;
        
        UpdateVersionLink(rid, prev_version_link);
      } else {
        // 如果没有前一个版本，清除版本链
        UpdateVersionLink(rid, std::nullopt);
      }
    } else {
      // 没有前一个版本，清除版本链
      UpdateVersionLink(rid, std::nullopt);
    }
  }
  // 如果不是最新版本，版本链中的中间版本会在垃圾回收时处理
}

/**
 * @brief 检查版本是否可见
 * @param undo_link undo链接
 * @param undo_log undo日志
 * @param read_view 读视图
 * @param current_txn 当前事务
 * @return bool 是否可见
 */
bool TransactionManager::IsVersionVisible(const UndoLink& undo_link, const UndoLog& undo_log, std::shared_ptr<ReadView> read_view, Transaction* current_txn) {
    std::cout << "[MVCC_DEBUG] IsVersionVisible called:" << std::endl;
    std::cout << "[MVCC_DEBUG]   - undo_link.prev_txn_: " << undo_link.prev_txn_ << std::endl;
    std::cout << "[MVCC_DEBUG]   - undo_log.ts_: " << undo_log.ts_ << " (INVALID_TS=" << INVALID_TS << ")" << std::endl;
    std::cout << "[MVCC_DEBUG]   - current_txn_id: " << (current_txn ? current_txn->get_transaction_id() : -1) << std::endl;
    std::cout << "[MVCC_DEBUG]   - read_view: " << (read_view ? "exists" : "null") << std::endl;
    
    // 检查版本时间戳
    if (undo_log.ts_ == -2) {
        // 已回滚的版本，对所有事务都不可见
        std::cout << "[MVCC_DEBUG]   - Aborted version (ts_=-2), visible: false" << std::endl;
        return false;
    }
    
    if (undo_log.ts_ == INVALID_TS) {
        // 未提交的版本，只有创建该版本的事务自己可见
        txn_id_t creator_txn_id = undo_link.prev_txn_;
        bool visible = (current_txn != nullptr && 
                       creator_txn_id == current_txn->get_transaction_id());
        std::cout << "[MVCC_DEBUG]   - Uncommitted version, creator_txn_id: " << creator_txn_id << ", visible: " << visible << std::endl;
        return visible;
    }

    // 对于已提交的版本，使用ReadView的标准可见性规则
    if (read_view == nullptr) {
        // 如果没有ReadView，默认所有已提交的版本都可见
        std::cout << "[MVCC_DEBUG]   - No ReadView, committed version visible: true" << std::endl;
        return true;
    }
    
    bool visible = read_view->IsVisible(undo_link.prev_txn_);
    std::cout << "[MVCC_DEBUG]   - ReadView visibility check for txn_id " << undo_link.prev_txn_ << ": " << visible << std::endl;
    std::cout << "[MVCC_DEBUG]   - ReadView details: creator=" << read_view->creator_trx_id_ << ", min=" << read_view->min_trx_id_ << ", max=" << read_view->max_trx_id_ << std::endl;
    return visible;
}

/**
 * @brief 检查写写冲突
 * @param rid 记录ID
 * @param txn 事务指针
 * @return bool 是否存在冲突
 */
bool TransactionManager::CheckWriteWriteConflict(Rid rid, Transaction* txn) {
    // 获取记录的最新版本链
    auto version_link = GetVersionLink(rid);
    if (!version_link.has_value()) {
        return false;  // 没有版本链，没有冲突
    }
    
    // 获取最新版本的撤销日志
    auto latest_undo_log_opt = GetUndoLogOptional(version_link->prev_);
    if (!latest_undo_log_opt.has_value()) {
        return false;  // 无法获取最新版本，假设没有冲突
    }
    
    const auto& latest_undo_log = *latest_undo_log_opt;
    
    // 情况1：最新版本属于未提交的其他事务
    if (latest_undo_log.ts_ == INVALID_TS) {
        // 检查是否是其他事务创建的版本
        if (version_link->prev_.prev_txn_ != txn->get_transaction_id()) {
            // 检查创建该版本的事务是否仍然活跃
            Transaction* creator_txn = get_transaction(version_link->prev_.prev_txn_);
            if (creator_txn != nullptr && creator_txn->get_state() == TransactionState::GROWING) {
                return true;  // 存在未提交的写写冲突
            }
        }
        return false;  // 是当前事务的版本或创建者已不活跃
    }
    
    // 情况2：使用IsWriteWriteConflict检查时间戳冲突
    // 已提交版本的提交时间戳 > 当前事务的读时间戳
    return IsWriteWriteConflict(latest_undo_log.ts_, txn);
}

/**
 * @brief 验证事务
 * @param txn 事务指针
 * @return bool 验证是否成功
 */
bool TransactionManager::ValidateTransaction(Transaction* txn) {
  auto write_set = txn->get_write_set();
  
  for (auto* write_record : *write_set) {
    if (write_record->GetWriteType() == WType::UPDATE_TUPLE || 
        write_record->GetWriteType() == WType::DELETE_TUPLE) {
      
      if (CheckWriteWriteConflict(write_record->GetRid(), txn)) {
        return false; // 验证失败
      }
    }
  }
  
  return true; // 验证成功
}

/**
 * @brief 检查写写冲突
 * @param tuple_ts 元组时间戳
 * @param txn 事务指针
 * @return bool 是否存在冲突
 */
auto TransactionManager::IsWriteWriteConflict(timestamp_t tuple_ts, Transaction *txn) -> bool {
    // 如果元组时间戳无效，说明是未提交的版本，需要进一步检查
    if (tuple_ts == INVALID_TS) {
        return false;  // 这种情况应该在CheckWriteWriteConflict中处理
    }
    
    // MVCC核心冲突检测规则：
    // 如果元组的提交时间戳 > 事务的读时间戳，则存在写写冲突
    // 这意味着在当前事务开始读取后，有其他事务修改并提交了该元组
    return tuple_ts > txn->get_read_ts();
}

/**
 * @brief 提交时的事务清理策略
 * @param txn 已提交的事务
 */
void TransactionManager::cleanup_transaction_on_commit(Transaction* txn) {
    // 分析事务的undo log类型
    size_t insert_undo_count = 0;
    size_t update_undo_count = 0;
    bool has_delete_operations = false;
    
    size_t undo_log_num = txn->GetUndoLogNum();
    for (size_t i = 0; i < undo_log_num; i++) {
        auto undo_log = txn->GetUndoLog(i);
        
        if (undo_log.is_deleted_) {
            has_delete_operations = true;
            update_undo_count++;
        } else {
            // 检查是否为纯INSERT操作（没有前一个版本）
            if (!undo_log.prev_version_.IsValid() && undo_log.tuple_test_ == nullptr) {
                insert_undo_count++;
            } else {
                update_undo_count++;
            }
        }
    }
    
    // 根据MySQL InnoDB的策略：
    // 1. Insert undo log可以立即清理（只对当前事务可见）
    // 2. Update/Delete undo log需要等待purge线程处理
    
    if (insert_undo_count > 0 && update_undo_count == 0) {
        // 纯INSERT事务，可以立即清理
        mark_transaction_for_immediate_cleanup(txn->get_transaction_id());
    } else if (update_undo_count > 0) {
        // 包含UPDATE/DELETE操作，需要延迟清理
        mark_transaction_for_delayed_cleanup(txn->get_transaction_id());
    }
}

/**
 * @brief 标记事务为立即清理
 * @param txn_id 事务ID
 */
void TransactionManager::mark_transaction_for_immediate_cleanup(txn_id_t txn_id) {
  std::lock_guard<std::mutex> lock(cleanup_mutex_);
  immediate_cleanup_txns_.insert(txn_id);
}

/**
 * @brief 标记事务为延迟清理
 * @param txn_id 事务ID
 */
void TransactionManager::mark_transaction_for_delayed_cleanup(txn_id_t txn_id) {
  std::lock_guard<std::mutex> lock(cleanup_mutex_);
  delayed_cleanup_txns_.insert(txn_id);
}

/**
 * @brief 执行清理操作
 */
void TransactionManager::perform_purge_operations() {
  auto watermark = GetWatermark();
  
  std::set<txn_id_t> immediate_copy, delayed_copy;
  {
    std::lock_guard<std::mutex> lock(cleanup_mutex_);
    immediate_copy = immediate_cleanup_txns_;
    delayed_copy = delayed_cleanup_txns_;
  }
  
  // 清理立即清理事务
  for (auto txn_id : immediate_copy) {
    if (cleanup_transaction_completely(txn_id, watermark, true)) {
      std::lock_guard<std::mutex> lock(cleanup_mutex_);
      immediate_cleanup_txns_.erase(txn_id);
    }
  }
  
  // 清理延迟清理事务
  for (auto txn_id : delayed_copy) {
    if (cleanup_transaction_completely(txn_id, watermark, false)) {
      std::lock_guard<std::mutex> lock(cleanup_mutex_);
      delayed_cleanup_txns_.erase(txn_id);
    }
  }
}

/**
 * @brief 完整清理事务
 * @param txn_id 事务ID
 * @param watermark 水位线时间戳
 * @param is_immediate 是否为立即清理
 * @return bool 是否成功清理
 */
bool TransactionManager::cleanup_transaction_completely(txn_id_t txn_id, timestamp_t watermark, bool is_immediate) {
  std::lock_guard<std::mutex> lock(latch_);
  
  auto it = txn_map.find(txn_id);
  if (it == txn_map.end()) {
    return true; // 事务已被清理
  }
  
  Transaction* txn = it->second;
  if (txn->get_state() != TransactionState::COMMITTED) {
    return false; // 事务未提交，不能清理
  }
  
  if (txn->get_commit_ts() >= watermark) {
    return false; // 提交时间戳大于等于水位线，不能清理
  }
  
  // 执行清理操作
  cleanup_transaction_version_references(txn_id, watermark, is_immediate);
  cleanup_transaction_memory(txn, watermark, is_immediate);
  
  if (is_immediate) {
    perform_transaction_physical_deletes(txn, watermark);
  }
  
  cleanup_transaction_object(txn_id, txn);
  
  return true;
}

/**
 * @brief 清理事务的版本链引用
 * @param txn_id 事务ID
 * @param watermark 水位线时间戳
 * @param is_immediate 是否为立即清理
 */
void TransactionManager::cleanup_transaction_version_references(txn_id_t txn_id, timestamp_t watermark, bool is_immediate) {
    // 清理版本链中对该事务的引用
    // 这里可以实现更复杂的版本链清理逻辑
    // 目前暂时留空，因为版本链的清理主要在CleanupAbortedVersion中处理
}

/**
 * @brief 清理事务的undo logs内存
 * @param txn 事务指针
 * @param watermark 水位线时间戳
 * @param is_immediate 是否为立即清理
 */
void TransactionManager::cleanup_transaction_memory(Transaction* txn, timestamp_t watermark, bool is_immediate) {
    size_t undo_log_num = txn->GetUndoLogNum();
    // int cleaned_count = 0;
    
    for (size_t i = 0; i < undo_log_num; i++) {
        auto undo_log = txn->GetUndoLog(i);
        
        bool should_clean = false;
        
        if (is_immediate) {
            // 立即清理：清理所有INSERT undo logs
            should_clean = (!undo_log.prev_version_.IsValid() && !undo_log.is_deleted_);
        } else {
            // 延迟清理：只清理安全的undo logs
            should_clean = (undo_log.ts_ != INVALID_TS && undo_log.ts_ < watermark);
        }
        
        if (should_clean) {
             // 清理undo log中的内存数据
             auto modified_log = undo_log;
             if (modified_log.tuple_test_ != nullptr) {
                 delete modified_log.tuple_test_;
                 modified_log.tuple_test_ = nullptr;
             }
             if (modified_log.tuple_last_ != nullptr) {
                 delete modified_log.tuple_last_;
                 modified_log.tuple_last_ = nullptr;
             }
             txn->ModifyUndoLog(i, modified_log);
             // cleaned_count++;
         }
    }
    
    // std::cout << "Cleaned " << cleaned_count << "/" << undo_log_num << " undo logs for transaction " << txn_id << std::endl;
}

/**
 * @brief 执行事务相关的物理删除操作
 * @param txn 事务指针
 * @param watermark 水位线时间戳
 */
void TransactionManager::perform_transaction_physical_deletes(Transaction* txn, timestamp_t watermark) {
    txn_id_t txn_id = txn->get_transaction_id();
    // std::cout << "Performing physical deletes for transaction " << txn_id << std::endl;
    
    // 按表分组DELETE操作
    std::unordered_map<std::string, std::vector<WriteRecord*>> deletes_by_table;
    
    auto write_set = txn->get_write_set();
    for (auto& write_record : *write_set) {
        if (write_record->GetWriteType() == WType::DELETE_TUPLE) {
            // 检查对应的undo log是否可以安全删除
            bool can_delete = false;
            size_t undo_log_num = txn->GetUndoLogNum();
            
            for (size_t i = 0; i < undo_log_num; i++) {
                auto undo_log = txn->GetUndoLog(i);
                if (undo_log.is_deleted_ && 
                    undo_log.ts_ != INVALID_TS && 
                    undo_log.ts_ < watermark) {
                    can_delete = true;
                    break;
                }
            }
            
            if (can_delete) {
                deletes_by_table[write_record->GetTableName()].push_back(write_record);
            }
        }
    }
    
    // 按表执行批量删除
    size_t total_physical_deletes = 0;
    size_t total_failed_deletes = 0;
    
    for (const auto& table_pair : deletes_by_table) {
        const std::string& table_name = table_pair.first;
        const auto& delete_records = table_pair.second;
        
        try {
            auto result = perform_batch_physical_deletes(table_name, delete_records);
            total_physical_deletes += result.first;
            total_failed_deletes += result.second;
            
        } catch (const std::exception& e) {
            std::cerr << "Batch physical delete failed for table " << table_name 
                      << ": " << e.what() << std::endl;
            total_failed_deletes += delete_records.size();
        }
    }
    
    // std::cout << "Performed " << total_physical_deletes << " physical deletes, " << total_failed_deletes << " failed for transaction " << txn_id << std::endl;
}

/**
 * @brief 为单个记录执行物理删除
 * @param write_record 删除操作的写记录
 */
std::pair<size_t, size_t> TransactionManager::perform_batch_physical_deletes(
    const std::string& table_name, 
    const std::vector<WriteRecord*>& delete_records) {
    
    // std::cout << "Batch deleting " << delete_records.size() << " records from table: " << table_name << std::endl;
    
    size_t successful_deletes = 0;
    size_t failed_deletes = 0;
    
    // 获取表元数据
    auto table_meta = sm_manager_->db_.get_table(table_name);
    auto fh = sm_manager_->fhs_.at(table_name).get();
    
    // 为每个记录执行删除
    for (WriteRecord* write_record : delete_records) {
        const Rid& rid = write_record->GetRid();
        
        // 检查记录是否存在
        bool record_exists = true;
        try {
            auto record = fh->get_record(rid, nullptr);
        } catch (const std::exception&) {
            record_exists = false;
        }
        
        if (record_exists) {
            // 删除索引项
            for (size_t i = 0; i < table_meta.indexes.size(); ++i) {
                const auto& index = table_meta.indexes[i];
                auto ih = sm_manager_->ihs_.at(
                    sm_manager_->get_ix_manager()->get_index_name(table_name, index.cols)).get();
                
                char* key = new char[index.col_tot_len];
                int offset = 0;
                for (int j = 0; j < index.col_num; ++j) {
                    memcpy(key + offset, 
                            write_record->GetRecord().data + index.cols[j].offset, 
                            index.cols[j].len);
                    offset += index.cols[j].len;
                }
                ih->delete_entry(key, nullptr);
                delete[] key;
            }
            
            // 删除数据记录
            fh->delete_record(rid, nullptr);
            successful_deletes++;
            
        } else {
            // 记录已不存在，视为成功
            successful_deletes++;
        }
    } 
    
    // std::cout << "Batch delete completed for table " << table_name << ": " << successful_deletes << " successful, " << failed_deletes << " failed" << std::endl;
    
    return {successful_deletes, failed_deletes};
}

/**
 * @brief 清理事务对象和管理数据结构
 * @param txn_id 事务ID
 * @param txn 事务指针
 */
void TransactionManager::cleanup_transaction_object(txn_id_t txn_id, Transaction* txn) {
  delete txn;
  txn_map.erase(txn_id);
}

/**
 * @brief 启动清理线程
 */
void TransactionManager::start_purge_thread() {
  purge_running_ = true;
  purge_thread_ = std::thread(&TransactionManager::purge_worker, this);
}

/**
 * @brief 停止清理线程
 */
void TransactionManager::stop_purge_thread() {
  {
    std::lock_guard<std::mutex> lock(purge_mutex_);
    purge_running_ = false;
  }
  purge_cv_.notify_all();
  
  if (purge_thread_.joinable()) {
    purge_thread_.join();
  }
}

/**
 * @brief 清理工作线程
 */
void TransactionManager::purge_worker() {
  while (purge_running_) {
    std::unique_lock<std::mutex> lock(purge_mutex_);
    purge_cv_.wait_for(lock, std::chrono::seconds(PURGE_INTERVAL_SECONDS));
    
    if (!purge_running_) {
      break;
    }
    
    lock.unlock();
    perform_purge_operations();
  }
}