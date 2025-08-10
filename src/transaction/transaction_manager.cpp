/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL
v2. You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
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

/**
 * @description: 事务的开始方法
 * @return {Transaction*} 开始事务的指针
 * @param {Transaction*} txn 事务指针，空指针代表需要创建新事务，否则开始已有事务
 * @param {LogManager*} log_manager 日志管理器指针
 */
Transaction * TransactionManager::begin(Transaction* txn, LogManager* log_manager) {
    // Todo:
    // 1. 判断传入事务参数是否为空指针
    // 2. 如果为空指针，创建新事务
    // 3. 把开始事务加入到全局事务表中
    // 4. 返回当前事务指针
    // 如果需要支持MVCC请在上述过程中添加代码
    // 1. 判断传入事务参数是否为空指针
    if (txn == nullptr) {
        txn = new Transaction(next_txn_id_.fetch_add(1), IsolationLevel::READ_COMMITTED);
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

    // if (txn->get_txn_mode()) {  // 只有显式事务才创建ReadView
    // 创建事务的ReadView，固定整个事务期间的可见性快照
    auto read_view = CreateReadViewForTransaction(txn);
    txn->SetReadView(read_view);
    // }
    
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
void TransactionManager::commit(Transaction* txn, LogManager* log_manager) {
    // Todo:
    // 1. 如果存在未提交的写操作，提交所有的写操作
    // 2. 释放所有锁
    // 3. 释放事务相关资源，eg.锁集
    // 4. 把事务日志刷入磁盘中
    // 5. 更新事务状态
    // 如果需要支持MVCC请在上述过程中添加代码
    //1. MVCC: 在提交前验证写操作（First-Committer-Wins）
    if (!ValidateTransaction(txn)) {
        // 验证失败，回滚事务
        // abort(txn, log_manager); // client_handler中会处理的
        throw TransactionAbortException(txn->get_transaction_id(), AbortReason::DEADLOCK_PREVENTION);
    }
    // 2. MVCC: 分配提交时间戳（在状态设置之前，确保时间戳的正确性）
    assign_commit_timestamp(txn);
    timestamp_t commit_ts = txn->get_commit_ts();
    
    //更新所有撤销日志的时间戳为提交时间戳
    size_t undo_log_num = txn->GetUndoLogNum();
    for (size_t i = 0; i < undo_log_num; i++) {
        // 直接在事务中修改撤销日志的时间戳
        auto undo_log = txn->GetUndoLog(i);
        if (undo_log.ts_ == INVALID_TS) {  // 只更新未提交的日志
            txn->ModifyUndoLog(i, [commit_ts](UndoLog& log) {
                log.ts_ = commit_ts;
            });
        }
    }
    
    // MVCC: 标记所有版本为已提交状态
    for (auto &write_record : *txn->get_write_set()) {
        if (write_record->GetWriteType() == WType::UPDATE_TUPLE ||
            write_record->GetWriteType() == WType::DELETE_TUPLE ||
            write_record->GetWriteType() == WType::INSERT_TUPLE) {  // 添加INSERT
            MarkVersionCommitted(write_record->GetRid(), txn->get_transaction_id());
        }
        // //在写入磁盘时统一删除，同时也加速，在有主键条件下的写入删除冲突
        // else if(write_record->GetWriteType() == WType::DELETE_TUPLE){
        //     MarkVersionCommitted(write_record->GetRid(), txn->get_transaction_id());
        //     auto tab_ = sm_manager_->db_.get_table(write_record->GetTableName());
        //     RmFileHandle *fh = sm_manager_->fhs_.at(write_record->GetTableName()).get();
        //     fh->delete_record(write_record->GetRid(), nullptr);
        //     // 索引删除
        //     for(size_t i = 0; i < tab_.indexes.size(); ++i) {
        //         auto& index = tab_.indexes[i];
        //         auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(write_record->GetTableName(), index.cols)).get();
        //         char* key = new char[index.col_tot_len];
        //         int offset = 0;
        //         for(int j = 0; j < index.col_num; ++j) {
        //             memcpy(key + offset, write_record->GetRecord().data + index.cols[j].offset, index.cols[j].len);
        //             offset += index.cols[j].len;
        //         }
        //         ih->delete_entry(key, &write_record->GetRid(), txn);
        //         delete[] key;
        //     }
        // }
    }
    // 3. 设置事务状态为 COMMITTED
    txn->set_state(TransactionState::COMMITTED);
    
    // 4. 记录 COMMIT 日志
    CommitLogRecord log_record(txn->get_transaction_id());
    log_record.prev_lsn_ = txn->get_prev_lsn();
    lsn_t lsn = log_manager->add_log_to_buffer(&log_record);
    txn->set_prev_lsn(lsn);
    
    // 决赛实际没有用到故障恢复
    // // 5. 强制刷新日志到磁盘，刷新所有脏页到磁盘，后续需要修改，不能每一次提交都刷新，待完成
    // log_manager->flush_log_to_disk();

    // sm_manager_->flush_all_pages();
    
    // 6. 释放所有锁
    auto lock_set = txn->get_lock_set();
    for (auto &lock_data_id_rid : *lock_set) {
        lock_manager_->unlock(txn, lock_data_id_rid);
    }
    
    // 7. 清理写操作集合
    // txn->get_write_set()->clear();
    
    // 注销活跃事务
    UnregisterActiveTransaction(txn->get_transaction_id());
    
    // 清理ReadView
    txn->ClearReadView();

    // 8. 根据undo log类型进行差异化处理
    cleanup_transaction_on_commit(txn);
    committed_txn_count_++;
    if (committed_txn_count_ % GC_THRESHOLD == 0){
        perform_purge_operations();
        committed_txn_count_ = 0;
    }

    logical_delete_records += txn->get_new_delete_count();
    txn->clean_new_delete_count();
    // // 9. 触发定期清理检查
    // if (committed_txn_count_.fetch_add(1) % GC_THRESHOLD == 0) {
    //     // 异步执行垃圾回收
    //     std::thread gc_thread([this]() {
    //         GarbageCollection();
    //     });
    //     gc_thread.detach();
    // }
    // // 8. 从全局事务表中移除
    // std::unique_lock lock(latch_);
    // txn_map.erase(txn->get_transaction_id());
    // lock.unlock();
    // if (committed_txn_count_.fetch_add(1) % GC_THRESHOLD == 0) {
    //         // 异步执行垃圾回收
    //         std::thread gc_thread([this]() {
    //             GarbageCollection();
    //         });
    //         gc_thread.detach();
    // }
}

/**
 * @description: 事务的终止（回滚）方法
 * @param {Transaction *} txn 需要回滚的事务
 * @param {LogManager} *log_manager 日志管理器指针
 */
void TransactionManager::abort(Transaction * txn, LogManager *log_manager) {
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
    // 2.5. MVCC: 清理已回滚的版本
    auto write_set = txn->get_write_set();
    for (auto &write_record : *write_set) {
        if (write_record->GetWriteType() == WType::UPDATE_TUPLE || 
            write_record->GetWriteType() == WType::DELETE_TUPLE) {
            CleanupAbortedVersion(write_record->GetRid(), txn->get_transaction_id());
        }
    }
    // 3. 回滚所有写操作
    for (auto it = write_set->rbegin(); it != write_set->rend(); ++it) {
        auto &write_record = *it;
        
        // 获取表元数据
        TabMeta &table_meta = sm_manager_->db_.get_table(write_record->GetTableName());
        auto table_handle = sm_manager_->fhs_.at(write_record->GetTableName()).get();
        
        switch (write_record->GetWriteType()) {
            case WType::INSERT_TUPLE: {
                // 1. 从索引中删除插入的记录（包括索引回滚）
                for (size_t i = 0; i < table_meta.indexes.size(); ++i) {
                    auto& index = table_meta.indexes[i];
                    auto ih = sm_manager_->ihs_.at(
                        sm_manager_->get_ix_manager()->get_index_name(
                            write_record->GetTableName(), index.cols)).get();
                    
                    // 构建索引键
                    char* key = new char[index.col_tot_len];
                    int offset = 0;
                    
                    // 从插入的记录中提取索引键（需要从磁盘重新读取）
                    auto current_record = table_handle->get_record(write_record->GetRid(), nullptr);
                    for (int j = 0; j < index.col_num; ++j) {
                        memcpy(key + offset, current_record->data + index.cols[j].offset, index.cols[j].len);
                        offset += index.cols[j].len;
                    }
                    
                    // 从索引中删除
                    ih->delete_entry(key, &write_record->GetRid(), txn);
                    delete[] key;
                }
                
                // 2. 删除数据记录
                table_handle->delete_record(write_record->GetRid(), nullptr);
                break;
            }
            
            case WType::DELETE_TUPLE: {
                // // 1. 重新插入数据记录
                // table_handle->insert_record(write_record->GetRid(), write_record->GetRecord().data);
                
                // // 2. 重新插入到索引中
                // for (size_t i = 0; i < table_meta.indexes.size(); ++i) {
                //     auto& index = table_meta.indexes[i];
                //     auto ih = sm_manager_->ihs_.at(
                //         sm_manager_->get_ix_manager()->get_index_name(
                //             write_record->GetTableName(), index.cols)).get();
                    
                //     // 构建索引键
                //     char* key = new char[index.col_tot_len];
                //     int offset = 0;
                //     for (int j = 0; j < index.col_num; ++j) {
                //         memcpy(key + offset, write_record->GetRecord().data + index.cols[j].offset, index.cols[j].len);
                //         offset += index.cols[j].len;
                //     }
                    
                //     // 重新插入到索引
                //     ih->insert_entry(key, write_record->GetRid(), txn);
                //     delete[] key;
                // }
                // 由于在commit时或之后的每个合适的时刻，才真正删除最新删除操作，abort的删除操作不需要真的重新插入记录和索引
                break;
            }
            
            case WType::UPDATE_TUPLE: {
                // UPDATE比较复杂，需要处理索引键的变化
                
                // 获取当前记录（更新后的）
                auto current_record = table_handle->get_record(write_record->GetRid(), nullptr);
                
                // 1. 先从索引中删除更新后的键
                for (size_t i = 0; i < table_meta.indexes.size(); ++i) {
                    auto& index = table_meta.indexes[i];
                    auto ih = sm_manager_->ihs_.at(
                        sm_manager_->get_ix_manager()->get_index_name(
                            write_record->GetTableName(), index.cols)).get();
                    
                    // 构建更新后的索引键
                    char* new_key = new char[index.col_tot_len];
                    int offset = 0;
                    for (int j = 0; j < index.col_num; ++j) {
                        memcpy(new_key + offset, current_record->data + index.cols[j].offset, index.cols[j].len);
                        offset += index.cols[j].len;
                    }
                    
                    // 构建原始索引键
                    char* old_key = new char[index.col_tot_len];
                    offset = 0;
                    for (int j = 0; j < index.col_num; ++j) {
                        memcpy(old_key + offset, write_record->GetRecord().data + index.cols[j].offset, index.cols[j].len);
                        offset += index.cols[j].len;
                    }
                    
                    // 如果索引键发生了变化，需要更新索引
                    if (memcmp(old_key, new_key, index.col_tot_len) != 0) {
                        // 删除新键，插入旧键
                        ih->delete_entry(new_key, &write_record->GetRid(), txn);
                        ih->insert_entry(old_key, write_record->GetRid(), txn);
                    }
                    
                    delete[] new_key;
                    delete[] old_key;
                }
                
                // 2. 恢复数据记录
                table_handle->update_record(write_record->GetRid(), write_record->GetRecord().data, nullptr);
                break;
            }
        }
        CleanupAbortedVersion(write_record->GetRid(), txn->get_transaction_id());
    }
    
    // 4. 记录 ABORT 日志
    AbortLogRecord log_record(txn->get_transaction_id());
    log_record.prev_lsn_ = txn->get_prev_lsn();
    lsn_t lsn = log_manager->add_log_to_buffer(&log_record);
    txn->set_prev_lsn(lsn);
    
    // 5. 释放所有锁
    auto lock_set = txn->get_lock_set();
    for (auto &lock_data_id_rid : *lock_set) {
        lock_manager_->unlock(txn, lock_data_id_rid);
    }
    
    // 清理资源
    // txn->get_write_set()->clear();
    
    // 新增：注销活跃事务
    UnregisterActiveTransaction(txn->get_transaction_id());
    
    // 新增：清理ReadView
    txn->ClearReadView();
    txn->clean_new_delete_count();

    // 7. 从全局事务表中移除
    // std::unique_lock lock(latch_);
    // txn_map.erase(txn->get_transaction_id());
    // lock.unlock();
}

/**
 * @description: 为事务分配读时间戳
 * @param {Transaction*} txn 事务指针
 * @return {timestamp_t} 分配的读时间戳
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
 * @description: 为事务分配提交时间戳
 * @param {Transaction*} txn 事务指针
 * @return {timestamp_t} 分配的提交时间戳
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
 * @description: 获取系统中的最低读时间戳（水位线）
 * @return {timestamp_t} 水位线时间戳
 */
timestamp_t TransactionManager::GetWatermark() {
    return running_txns_.GetWatermark();
}

/**
 * @brief 更新一个撤销链接，该链接将表堆元组与第一个撤销日志连接起来。
 * @param rid 记录标识符
 * @param prev_link 新的撤销链接
 * @param check 验证函数，用于检查更新是否有效
 * @return bool 更新是否成功
 */
bool TransactionManager::UpdateUndoLink(Rid rid, std::optional<UndoLink> prev_link,
                                       std::function<bool(std::optional<UndoLink>)> &&check) {
    // 获取页面版本信息
    page_id_t page_id = rid.page_no;
    slot_offset_t slot_no = rid.slot_no;
    
    // 获取或创建页面版本信息
    std::shared_ptr<PageVersionInfo> page_version_info;
    {
        std::unique_lock<std::shared_mutex> version_lock(version_info_mutex_);
        auto it = version_info_.find(page_id);
        if (it == version_info_.end()) {
            page_version_info = std::make_shared<PageVersionInfo>();
            version_info_[page_id] = page_version_info;
        } else {
            page_version_info = it->second;
        }
    }
    
    // 更新槽的版本链接
    std::unique_lock<std::shared_mutex> page_lock(page_version_info->mutex_);
    
    // 获取当前的版本链接
    std::optional<VersionUndoLink> current_version;
    auto slot_it = page_version_info->prev_version_.find(slot_no);
    if (slot_it != page_version_info->prev_version_.end()) {
        current_version = slot_it->second;
    }
    
    // 转换为UndoLink进行检查
    std::optional<UndoLink> current_undo_link;
    if (current_version.has_value()) {
        current_undo_link = current_version->prev_;
    }
    
    // 如果提供了检查函数，进行验证
    if (check && !check(current_undo_link)) {
        return false;
    }
    
    // 更新版本链接
    if (prev_link.has_value()) {
        VersionUndoLink new_version_link{ *prev_link,  true, prev_link->prev_txn_, false};
        page_version_info->prev_version_[slot_no] = new_version_link;
    } else {
        // 如果prev_link为空，移除版本链接
        page_version_info->prev_version_.erase(slot_no);
    }
    
    return true;
}

/**
 * @brief 更新版本链接，该链接将表堆元组与第一个撤销日志连接起来。
 * @param rid 记录标识符
 * @param prev_version 新的版本撤销链接
 * @param check 验证函数，用于检查更新是否有效
 * @return bool 更新是否成功
 */
bool TransactionManager::UpdateVersionLink(Rid rid, std::optional<VersionUndoLink> prev_version,
                                         std::function<bool(std::optional<VersionUndoLink>)> &&check) {
    // 获取页面版本信息
    page_id_t page_id = rid.page_no;
    slot_offset_t slot_no = rid.slot_no;
    
    // 获取或创建页面版本信息
    std::shared_ptr<PageVersionInfo> page_version_info;
    {
        std::unique_lock<std::shared_mutex> version_lock(version_info_mutex_);
        auto it = version_info_.find(page_id);
        if (it == version_info_.end()) {
            page_version_info = std::make_shared<PageVersionInfo>();
            version_info_[page_id] = page_version_info;
        } else {
            page_version_info = it->second;
        }
    }
    
    // 更新槽的版本链接
    std::unique_lock<std::shared_mutex> page_lock(page_version_info->mutex_);
    
    // 获取当前的版本链接
    std::optional<VersionUndoLink> current_version;
    auto slot_it = page_version_info->prev_version_.find(slot_no);
    if (slot_it != page_version_info->prev_version_.end()) {
        current_version = slot_it->second;
    }
    
    // 如果提供了检查函数，进行验证
    if (check && !check(current_version)) {
        return false;
    }
    
    // 更新版本链接
    if (prev_version.has_value()) {
        page_version_info->prev_version_[slot_no] = *prev_version;
    } else {
        // 如果prev_version为空，移除版本链接
        page_version_info->prev_version_.erase(slot_no);
    }
    
    return true;
}

/**
 * @brief 获取表堆元组的第一个撤销日志链接
 * @param rid 记录标识符
 * @return std::optional<UndoLink> 撤销链接，如果不存在则返回nullopt
 */
std::optional<UndoLink> TransactionManager::GetUndoLink(Rid rid) {
    auto version_link = GetVersionLink(rid);
    if (version_link.has_value()) {
        return version_link->prev_;
    }
    return std::nullopt;
}

/**
 * @brief 获取表堆元组的第一个版本撤销日志链接
 * @param rid 记录标识符
 * @return std::optional<VersionUndoLink> 版本撤销链接，如果不存在则返回nullopt
 */
std::optional<VersionUndoLink> TransactionManager::GetVersionLink(Rid rid) {
    page_id_t page_id = rid.page_no;
    slot_offset_t slot_no = rid.slot_no;
    
    // 获取页面版本信息
    std::shared_ptr<PageVersionInfo> page_version_info;
    {
        std::shared_lock<std::shared_mutex> version_lock(version_info_mutex_);
        auto it = version_info_.find(page_id);
        if (it == version_info_.end()) {
            return std::nullopt;  // 页面不存在版本信息
        }
        page_version_info = it->second;
    }
    
    // 获取槽的版本链接
    std::shared_lock<std::shared_mutex> page_lock(page_version_info->mutex_);
    auto slot_it = page_version_info->prev_version_.find(slot_no);
    if (slot_it != page_version_info->prev_version_.end()) {
        return slot_it->second;
    }
    
    return std::nullopt;  // 槽不存在版本信息
}

/**
 * @brief 访问事务撤销日志缓冲区并获取撤销日志。如果事务不存在，返回nullopt。
 * @param link 撤销链接
 * @return std::optional<UndoLog> 撤销日志，如果事务不存在则返回nullopt
 */
std::optional<UndoLog> TransactionManager::GetUndoLogOptional(UndoLink link) {
    if (!link.IsValid()) {
        return std::nullopt;
    }
    
    // 获取事务
    Transaction* txn = get_transaction(link.prev_txn_);
    if (txn == nullptr) {
        return std::nullopt;  // 事务不存在
    }
    
    // 检查日志索引是否有效
    if (link.prev_log_idx_ >= txn->GetUndoLogNum()) {
        return std::nullopt;  // 索引超出范围
    }
    
    // 获取撤销日志
    return txn->GetUndoLog(link.prev_log_idx_);
}

/**
 * @brief 访问事务撤销日志缓冲区并获取撤销日志。
 * @param link 撤销链接
 * @return UndoLog 撤销日志
 * @throws std::runtime_error 如果事务不存在或索引无效
 */
UndoLog TransactionManager::GetUndoLog(UndoLink link) {
    if (!link.IsValid()) {
        throw std::runtime_error("Invalid undo link");
    }
    
    // 获取事务
    Transaction* txn = get_transaction(link.prev_txn_);
    if (txn == nullptr) {
        throw std::runtime_error("Transaction not found: " + std::to_string(link.prev_txn_));
    }
    
    // 检查日志索引是否有效
    if (link.prev_log_idx_ >= txn->GetUndoLogNum()) {
        throw std::runtime_error("Undo log index out of range");
    }
    
    // 获取撤销日志
    return txn->GetUndoLog(link.prev_log_idx_);
}

/**
 * @brief 标记版本链为已提交状态
 * @param rid 记录标识符
 * @param txn_id 事务ID
 */
void TransactionManager::MarkVersionCommitted(Rid rid, txn_id_t txn_id) {
    auto version_link = GetVersionLink(rid);
    if (version_link.has_value() && 
        version_link->prev_.prev_txn_ == txn_id && 
        version_link->in_progress_) {
        
        // 更新版本状态为已提交
        VersionUndoLink updated_version = *version_link;
        updated_version.in_progress_ = false;
        
        UpdateVersionLink(rid, updated_version, nullptr);
    }
}

/**
 * @brief 清理版本链中已回滚的事务
 * @param rid 记录标识符
 * @param txn_id 事务ID
 */
void TransactionManager::CleanupAbortedVersion(Rid rid, txn_id_t txn_id) {
    auto version_link = GetVersionLink(rid);
    if (version_link.has_value() && 
        version_link->prev_.prev_txn_ == txn_id) {
        
        // 获取前一个版本
        auto undo_log_opt = GetUndoLogOptional(version_link->prev_);
        if (undo_log_opt.has_value()) {
            // 恢复到前一个版本
            UpdateVersionLink(rid, VersionUndoLink::FromOptionalUndoLink(
                std::make_optional(undo_log_opt->prev_version_)), nullptr);
        } else {
            // 没有前一个版本，移除版本链
            UpdateVersionLink(rid, std::nullopt, nullptr);
        }
    }
}

/**
 * @brief 判断版本对当前事务是否可见的核心逻辑
 * @param undo_log 撤销日志
 * @param read_ts 读时间戳
 * @param current_txn 当前事务
 * @return bool 是否可见
 */
bool TransactionManager::IsVersionVisible(const UndoLink& undo_link,const UndoLog& undo_log, 
                                         std::shared_ptr<ReadView> read_view, 
                                         Transaction* current_txn){
     // 检查版本时间戳
    if (undo_log.ts_ == INVALID_TS) {
        // 未提交的版本，只有创建该版本的事务自己可见
        txn_id_t creator_txn_id = undo_link.prev_txn_;
        return (current_txn != nullptr && 
                creator_txn_id == current_txn->get_transaction_id());
    }

    // // 2. 使用ReadView进行标准可见性判断
    // if (read_view == nullptr) {
    //     // 如果没有ReadView，使用传统的时间戳比较
    //     return undo_log.ts_ <= (current_txn ? current_txn->get_read_ts() : 0);
    // }
    
    // 使用ReadView的标准可见性规则
    return read_view->IsVisible(undo_link.prev_txn_);
}

/**
 * @brief 使用ReadView获取元组可见性（RR隔离级别标准实现）
 * @param rid 记录标识符
 * @param current_txn 当前事务
 * @return TupleVisibilityResult 可见性结果
 */
TransactionManager::TupleVisibilityResult 
TransactionManager::GetTupleVisibility(Rid rid, Transaction* current_txn) {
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

    // 首先检查是否是当前事务的修改（无论ReadView如何，当前事务总能看到自己的修改）
    if (version_link->in_progress_ && current_txn != nullptr) {
        if (version_link->prev_.prev_txn_ == current_txn->get_transaction_id()) {
            result.is_current_txn_version = true;
            auto undo_log_opt = GetUndoLogOptional(current_link);
            if(undo_log_opt->is_deleted_){// 如果是删除标记，直接返回不可见
                result.is_visible = false;
                return result;
            }
            result.is_visible = true;
            return result;
        }
    }
    std::optional<UndoLog> undo_log_opt;
    while (current_link.IsValid()) {
        undo_log_opt = GetUndoLogOptional(current_link);
        if (!undo_log_opt.has_value()) {
            break;
        }
        
        const auto& undo_log = *undo_log_opt;
        // 使用新的ReadView可见性判断
        if (IsVersionVisible(current_link, undo_log, read_view, current_txn)) {
            if(undo_log.is_deleted_){// 如果是删除标记，直接返回不可见
                result.is_visible = false;
                return result;
            }
            result.is_visible = true;
            
            // 找到可见版本，返回完整记录
            // if (undo_log.tuple_test_ != nullptr) {
            //     result.visible_record = RmRecord(*undo_log.tuple_test_);
            // }
            // result.visible_record = RmRecord(*undo_log.tuple_test_);
            if (undo_log.tuple_last_ != nullptr) {
                result.visible_record = RmRecord(*undo_log.tuple_last_);
            } else if (undo_log.tuple_test_ != nullptr) {
                result.visible_record = RmRecord(*undo_log.tuple_test_);
            }
            return result;
        }
        
        current_link = undo_log.prev_version_;
    }
    
    //  版本链中没有可见版本，遍历到版本链的最前方，但是不知道最前方版本是insert还是update
    // insert版本不可见， update版本不可见
    if(undo_log_opt->tuple_test_!=nullptr){// 如果是update版本不可见，再前一个commit版本一定是insert或update，一定可见
        result.is_visible = true;
        result.visible_record = RmRecord(*undo_log_opt->tuple_test_);
    }// 如果是insert版本不可见，再前面没有任何版本，一定不可见
    return result;
}

/**
 * @brief 检查写写冲突 - First-Committer-Wins规则
 * @param rid 记录标识符
 * @param txn 当前事务
 * @return bool 是否存在写写冲突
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
    // return false;
}

/**
 * @brief 验证事务的写操作是否可以提交
 * @param txn 待提交的事务
 * @return bool 是否可以提交
 */
bool TransactionManager::ValidateTransaction(Transaction* txn) {
    auto write_set = txn->get_write_set();
    
    // 遍历事务的所有写操作
    for (auto& write_record : *write_set) {
        Rid rid = write_record->GetRid();
        
        // 对于UPDATE和DELETE操作，需要检查写写冲突
        if (write_record->GetWriteType() == WType::UPDATE_TUPLE || 
            write_record->GetWriteType() == WType::DELETE_TUPLE) {
            
            // 检查是否存在写写冲突
            if (CheckWriteWriteConflict(rid, txn)) {
                return false;  // 存在冲突，验证失败
            }
        }
    }
    
    return true;  // 所有写操作都通过验证
}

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
    
    // std::cout << "Transaction " << txn->get_transaction_id() 
    //           << " committed with " << insert_undo_count << " insert undo logs, "
    //           << update_undo_count << " update/delete undo logs" << std::endl;
    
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
 * @brief 标记事务为立即清理（纯INSERT事务）
 * @param txn_id 事务ID
 */
void TransactionManager::mark_transaction_for_immediate_cleanup(txn_id_t txn_id) {
    std::lock_guard<std::mutex> lock(cleanup_mutex_);
    immediate_cleanup_txns_.insert(txn_id);
}

/**
 * @brief 标记事务为延迟清理（包含UPDATE/DELETE）
 * @param txn_id 事务ID
 */
void TransactionManager::mark_transaction_for_delayed_cleanup(txn_id_t txn_id) {
    std::lock_guard<std::mutex> lock(cleanup_mutex_);
    delayed_cleanup_txns_.insert(txn_id);
}



/**
 * @brief 启动Purge线程
 */
void TransactionManager::start_purge_thread() {
    purge_running_ = true;
    purge_thread_ = std::thread([this]() {
        purge_worker();
    });
    std::cout << "Purge thread started" << std::endl;
}

/**
 * @brief 停止Purge线程
 */
void TransactionManager::stop_purge_thread() {
    purge_running_ = false;
    purge_cv_.notify_all();
    if (purge_thread_.joinable()) {
        purge_thread_.join();
    }
    std::cout << "Purge thread stopped" << std::endl;
}
/**
 * @brief Purge工作线程
 */
void TransactionManager::purge_worker() {
    while (purge_running_) {
        std::unique_lock<std::mutex> lock(purge_mutex_);
        
        // 等待purge间隔或停止信号
        purge_cv_.wait_for(lock, std::chrono::seconds(PURGE_INTERVAL_SECONDS), 
                            [this] { return !purge_running_; });
        
        if (!purge_running_) {
            break;
        }
        
        lock.unlock();
        
        try {
            // 执行purge操作
            perform_purge_operations();
        } catch (const std::exception& e) {
            std::cerr << "Purge error: " << e.what() << std::endl;
        }
    }
}
/**
 * @brief 执行purge操作
 */
void TransactionManager::perform_purge_operations() {
    timestamp_t watermark = GetWatermark();
    
    // std::cout << "Starting unified purge operations with watermark: " << watermark << std::endl;
    
    size_t immediate_cleaned = 0;
    size_t delayed_cleaned = 0;
    size_t failed_cleanups = 0;
    
    // 阶段1：处理立即清理事务（纯INSERT）
    {
        std::lock_guard<std::mutex> cleanup_lock(cleanup_mutex_);
        auto immediate_copy = immediate_cleanup_txns_;  // 复制以避免迭代器失效
        
        for (txn_id_t txn_id : immediate_copy) {
            if (cleanup_transaction_completely(txn_id, watermark, false)) {//处理逻辑一致，可以合并，待完成
                immediate_cleanup_txns_.erase(txn_id);
                immediate_cleaned++;
            } else {
                failed_cleanups++;
            }
        }
    }
    
    // 阶段2：处理延迟清理事务（UPDATE/DELETE）
    {
        std::lock_guard<std::mutex> cleanup_lock(cleanup_mutex_);
        auto delayed_copy = delayed_cleanup_txns_;  // 复制以避免迭代器失效
        
        for (txn_id_t txn_id : delayed_copy) {
            if (cleanup_transaction_completely(txn_id, watermark, false)) {
                delayed_cleanup_txns_.erase(txn_id);
                delayed_cleaned++;
            } else {
                failed_cleanups++;
            }
        }
    }
    // 清理过期的删除写入冲突
    std::lock_guard<std::mutex> lock(cleanup_mutex_);
    for(auto it = delete_write_conflicts_.begin(); it != delete_write_conflicts_.end();) {
        if(it->second < watermark) {
            it = delete_write_conflicts_.erase(it);  // erase返回下一个有效迭代器
            logical_delete_records--;
        } else {
            ++it;
        }
    }
    
    // 阶段3：清理遗留的过期版本链
    // cleanup_expired_versions(watermark);
    
    // // 阶段4：清理遗留的过期事务
    // cleanup_committed_transactions(watermark);
    
    // std::cout << "Unified purge completed: " << immediate_cleaned << " immediate, "<< delayed_cleaned << " delayed, "<< failed_cleanups << " failed cleanups" << std::endl;
}



/**
 * @brief 统一的事务完整清理方法
 * @param txn_id 事务ID
 * @param watermark 水位线时间戳
 * @param is_immediate 是否为立即清理事务
 * @return bool 是否成功清理
 */
bool TransactionManager::cleanup_transaction_completely(txn_id_t txn_id, timestamp_t watermark, bool is_immediate) {
    // std::cout << "Starting complete cleanup for transaction " << txn_id << " (immediate=" << is_immediate << ", watermark=" << watermark << ")" << std::endl;
    
    // 步骤1：获取事务对象
    Transaction* txn = nullptr;
    {
        std::lock_guard<std::mutex> txn_lock(latch_);
        auto txn_it = txn_map.find(txn_id);
        if (txn_it == txn_map.end()) {
            // std::cout << "Transaction " << txn_id << " not found, already cleaned" << std::endl;
            return true;  // 事务已被清理
        }
        txn = txn_it->second;
    }
    
    // 步骤2：检查清理条件
    if (txn->get_state() != TransactionState::COMMITTED) {
        // std::cout << "Transaction " << txn_id << " not committed, skipping cleanup" << std::endl;
        return false;  // 事务未提交，不能清理
    }
    
    // 对于延迟清理事务，检查水位线条件
    if (!is_immediate && txn->get_commit_ts() >= watermark) {
        // std::cout << "Transaction " << txn_id << " commit_ts=" << txn->get_commit_ts() << " >= watermark=" << watermark << ", skipping cleanup" << std::endl;
        return false;  // 还不能安全清理
    }
    
    // try {
    // 步骤3：清理版本链引用（避免悬空指针）
    cleanup_transaction_version_references(txn_id, watermark, is_immediate);
    
    // 步骤4：清理事务内存
    cleanup_transaction_memory(txn, watermark, is_immediate);
    
    // 步骤5：执行物理删除操作（如果需要）
    if (!is_immediate) {  // 只有UPDATE/DELETE事务可能需要物理删除
        perform_transaction_physical_deletes(txn, watermark);
    }

    
    // 步骤6：清理事务对象
    cleanup_transaction_object(txn_id, txn);
    
    // std::cout << "Complete cleanup successful for transaction " << txn_id << std::endl;
    return true;
    
    // } catch (const std::exception& e) {
    //     std::cerr << "Complete cleanup failed for transaction " << txn_id 
    //               << ": " << e.what() << std::endl;
    //     return false;
    // }
}



/**
 * @brief 清理事务的版本链引用
 * @param txn_id 事务ID
 * @param watermark 水位线时间戳
 */
void TransactionManager::cleanup_transaction_version_references(txn_id_t txn_id, timestamp_t watermark, bool is_immediate) {
    // std::cout << "Cleaning version references for transaction " << txn_id << std::endl;
    
    std::unique_lock<std::shared_mutex> version_lock(version_info_mutex_);
    // size_t cleaned_references = 0;
    
    for (auto& page_pair : version_info_) {
        auto page_version_info = page_pair.second;
        
        std::unique_lock<std::shared_mutex> page_lock(page_version_info->mutex_);
        
        for (auto slot_it = page_version_info->prev_version_.begin(); 
             slot_it != page_version_info->prev_version_.end();) {
            
            // 完整处理版本链
            VersionUndoLink new_version_link = slot_it->second;
            
            if (cleanup_version_chain_for_transaction(new_version_link, txn_id, watermark, is_immediate)) {
                // 版本链被修改
                if (new_version_link.prev_.IsValid()) {
                    slot_it->second = new_version_link;
                } else {
                    // 整个版本链都被清理，移除条目
                    slot_it = page_version_info->prev_version_.erase(slot_it);
                    continue;
                }
                // cleaned_references++;
            }
            
            ++slot_it;
        }
    }
    
    // std::cout << "Cleaned " << cleaned_references << " version references for transaction " << txn_id << std::endl;
}


/**
 * @brief 清理版本链中指定事务的所有版本
 * @param version_link 版本链头，会被修改
 * @param target_txn_id 目标事务ID
 * @param watermark 水位线
 * @return bool 是否有修改
 */
bool TransactionManager::cleanup_version_chain_for_transaction(
    VersionUndoLink& version_link, txn_id_t target_txn_id, 
    timestamp_t watermark, bool is_immediate) {
    
    bool modified = false;
    std::vector<UndoLink> remaining_links;
    UndoLink current_link = version_link.prev_;
    
    while (current_link.IsValid()) {
        auto undo_log_opt = GetUndoLogOptional(current_link);
        if (!undo_log_opt.has_value()) {
            break;
        }
        
        const auto& undo_log = *undo_log_opt;
        
        // 根据 is_immediate 决定清理策略
        bool should_cleanup = false;
        
        if (current_link.prev_txn_ == target_txn_id) {
            if (is_immediate) {
                // 立即清理：无条件清理所有属于目标事务的版本
                // INSERT undo logs 只对创建者可见，可以立即清理
                should_cleanup = true;
            } else {
                // 延迟清理：只清理安全的版本（需要检查水位线）
                should_cleanup = (undo_log.ts_ != INVALID_TS && undo_log.ts_ < watermark);
            }
        }
        
        if (!should_cleanup) {
            remaining_links.push_back(current_link);
        } else {
            modified = true;
            // std::cout << "Cleaning version chain node for txn " << target_txn_id << " (immediate=" << is_immediate << ", ts=" << undo_log.ts_ << ")" << std::endl;
        }
        
        current_link = undo_log.prev_version_;
    }
    
    // 重建版本链
    if (modified) {
        if (!remaining_links.empty()) {
            version_link.prev_ = remaining_links[0];
        } else {
            version_link.prev_ = UndoLink{};
        }
    }
    
    return modified;
}

/**
 * @brief 清理事务的undo logs内存
 * @param txn 事务指针
 * @param watermark 水位线时间戳
 * @param is_immediate 是否为立即清理
 */
void TransactionManager::cleanup_transaction_memory(Transaction* txn, timestamp_t watermark, bool is_immediate) {
    txn_id_t txn_id = txn->get_transaction_id();
    // std::cout << "Cleaning memory for transaction " << txn_id << std::endl;
    
    size_t undo_log_num = txn->GetUndoLogNum();
    // size_t cleaned_count = 0;
    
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
            txn->ModifyUndoLog(i, [](UndoLog& log) {
                if (log.tuple_test_ != nullptr) {
                    delete log.tuple_test_;
                    log.tuple_test_ = nullptr;
                }
                if (log.tuple_last_ != nullptr) {
                    delete log.tuple_last_;
                    log.tuple_last_ = nullptr;
                }
            });
            // cleaned_count++;
        }
    }
    
    // std::cout << "Cleaned " << cleaned_count << "/" << undo_log_num << " undo logs for transaction " << txn_id << std::endl;
}


/**
 * @brief 执行事务相关的物理删除操作（批量版本）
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
 * @brief 为单个表执行批量物理删除
 * @param table_name 表名
 * @param delete_records 要删除的记录列表
 * @return std::pair<size_t, size_t> 成功删除数量和失败数量
 */
std::pair<size_t, size_t> TransactionManager::perform_batch_physical_deletes(
    const std::string& table_name, 
    const std::vector<WriteRecord*>& delete_records) {
    
    // std::cout << "Batch deleting " << delete_records.size() << " records from table: " << table_name << std::endl;
    
    size_t successful_deletes = 0;
    size_t failed_deletes = 0;
    
    // try {
        // 获取表元数据
    auto table_meta = sm_manager_->db_.get_table(table_name);
    auto fh = sm_manager_->fhs_.at(table_name).get();
    
    // 为每个记录执行删除
    for (WriteRecord* write_record : delete_records) {
        // try {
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
                ih->delete_entry(key, &rid, nullptr);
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
        // catch (const std::exception& e) {
        //     std::cerr << "Failed to delete record (" 
        //                 << write_record->GetRid().page_no << "," 
        //                 << write_record->GetRid().slot_no << "): " 
        //                 << e.what() << std::endl;
        //     failed_deletes++;
        // }
    // }
        
    // } catch (const std::exception& e) {
    //     std::cerr << "Batch delete setup failed for table " << table_name 
    //               << ": " << e.what() << std::endl;
    //     failed_deletes = delete_records.size();
    // }
    
    // std::cout << "Batch delete completed for table " << table_name << ": " << successful_deletes << " successful, " << failed_deletes << " failed" << std::endl;
    
    return {successful_deletes, failed_deletes};
}
/**
 * @brief 清理事务对象和管理数据结构
 * @param txn_id 事务ID
 * @param txn 事务指针
 */
void TransactionManager::cleanup_transaction_object(txn_id_t txn_id, Transaction* txn) {
    // 从事务表中移除
    // std::cout << "Cleaning transaction object " << txn_id << std::endl;

    std::unique_lock lock(latch_);
    txn_map.erase(txn_id);
    lock.unlock();
    
    // 删除事务对象
    delete txn;
    
    // std::cout << "Transaction object " << txn_id << " cleaned successfully" << std::endl;
}