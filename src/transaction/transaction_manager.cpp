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
#include "record/rm_file_handle.h"
#include "recovery/log_manager.h"
#include "system/sm_manager.h"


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

    // 1
    if (txn == nullptr) {
        // 2
        txn = new Transaction(next_txn_id_);
        next_txn_id_++;

    } else {
        // 如果重用现有事务，需要清空write_set
        txn->get_write_set()->clear();
        txn->get_lock_set()->clear();
    }
    // 3
    // 设置事务状态为DEFAULT
    txn->set_state(TransactionState::DEFAULT);
 
    // MVCC: 设置读时间戳为最后提交时间戳（快照隔离）
    txn->set_start_ts(last_commit_ts_.load());
    txn->set_read_ts(last_commit_ts_.load());

    // MVCC: 将事务添加到水印管理中
    watermark_.AddTxn(txn->get_start_ts());

    // 将事务加入到全局事务表中
    std::unique_lock<std::mutex> lock(latch_);
    txn_map[txn->get_transaction_id()] = txn;
    running_txns_.insert(txn->get_transaction_id());
    lock.unlock();

    // 记录BEGIN日志
    if (log_manager != nullptr) {
        BeginLogRecord begin_log(txn->get_transaction_id());
        begin_log.prev_lsn_ = txn->get_prev_lsn();
        lsn_t lsn = log_manager->add_log_to_buffer(&begin_log);
        txn->set_prev_lsn(lsn);
    }

    // 4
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

    // 记录COMMIT日志
    if (log_manager != nullptr) {
        CommitLogRecord commit_log(txn->get_transaction_id());
        lsn_t lsn = log_manager->add_log_to_buffer(&commit_log);
        txn->set_prev_lsn(lsn);
    }

    //  MVCC: 设置提交时间戳
    txn->set_commit_ts(next_timestamp_);
    next_timestamp_++;
    
    // MVCC: 更新全局最新提交时间戳
    last_commit_ts_.store(txn->get_commit_ts());
    
    // MVCC: 更新所有UndoLog的时间戳并标记版本为已提交
    if (concurrency_mode_ == ConcurrencyMode::MVCC) {
        auto commit_ts = txn->get_commit_ts();
        for (size_t i = 0; i < txn->GetUndoLogNum(); ++i) {
            auto undo_log = txn->GetUndoLog(i);
            undo_log.ts_ = commit_ts;
            txn->ModifyUndoLog(i, std::move(undo_log));
        }
        
        // 更新版本链，将in_progress设为false
        for (auto& write_record : *txn->get_write_set()) {
            auto version_link = GetVersionLink(write_record->GetRid(), write_record->GetTableName());
            if (version_link.has_value()) {
                version_link->in_progress_ = false;
                UpdateVersionLink(write_record->GetRid(), version_link, write_record->GetTableName());
            }
        }
    }

    // 2 释放锁
    auto lock_set = txn->get_lock_set();
    for (auto &lock_data_id: *lock_set) {
        lock_manager_->unlock(txn, lock_data_id);
    }

    // 3 释放资源
    lock_set->clear();

    // 4 日志刷入磁盘
    if (log_manager != nullptr) {
        log_manager->flush_log_to_disk();
    }

    // 5 更新事务状态
    txn->set_state(TransactionState::COMMITTED);

    // MVCC: 从水印管理中移除事务并更新提交时间戳
    watermark_.RemoveTxn(txn->get_start_ts());
    watermark_.UpdateCommitTs(txn->get_commit_ts());

    // 从运行事务集合中移除
    std::unique_lock<std::mutex> lock(latch_);
    running_txns_.erase(txn->get_transaction_id());
    lock.unlock();

    // 定期进行垃圾回收
    if (next_timestamp_ % 100 == 0) {
        GarbageCollection();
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

    // 1 回滚写操作

    auto write_set = txn->get_write_set();
    std::cout << "[DEBUG] Transaction " << txn->get_transaction_id()
              << " abort: write_set size = " << write_set->size() << std::endl;

    // 逆序回滚写操作
    for (auto i = write_set->rbegin(); i != write_set->rend(); i++) {
        WriteRecord *write_record = *i;
        auto &tab_name = write_record->GetTableName();
        auto &rid = write_record->GetRid();
        auto type = write_record->GetWriteType();

        std::cout << "[DEBUG] Rolling back operation: type="
                  << static_cast<int>(type) << ", table=" << tab_name << ", rid=("
                  << rid.page_no << "," << rid.slot_no << ")" << std::endl;

        // 获取表的文件句柄
        auto &fh = sm_manager_->fhs_[tab_name];
        auto &ih = sm_manager_->ihs_[tab_name];
        (void) ih; // 避免未使用变量警告

        // 获取表的元数据
        auto &tab_meta = sm_manager_->db_.get_table(tab_name);

        switch (type) {
            case WType::INSERT_TUPLE: {
                // 回滚插入：先删除索引项，再删除记录
                std::cout << "[DEBUG] INSERT_TUPLE rollback: deleting record at ("
                          << rid.page_no << "," << rid.slot_no << ")" << std::endl;
                // 首先获取当前记录用于删除索引项
                auto insert_record = fh->get_record(rid, nullptr);
                std::cout << "[DEBUG] Got record for index deletion" << std::endl;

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
                // 删除记录
                fh->delete_record(rid, nullptr);
                std::cout << "[DEBUG] INSERT_TUPLE rollback completed" << std::endl;
                break;
            }
            case WType::DELETE_TUPLE: {
                // 回滚删除：重新插入删除的记录和对应的索引项
                std::cout << "[DEBUG] DELETE_TUPLE rollback: reinserting record at ("
                          << rid.page_no << "," << rid.slot_no << ")" << std::endl;
                fh->insert_record(rid, write_record->GetRecord().data);
                std::cout << "[DEBUG] Record reinserted" << std::endl;
                // 重新插入索引项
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
                        memcpy(key + offset,
                               write_record->GetRecord().data + index.cols[j].offset,
                               index.cols[j].len);
                        offset += index.cols[j].len;
                    }
                    index_handle->insert_entry(key, rid, txn);
                    delete[] key;
                }
                std::cout << "[DEBUG] DELETE_TUPLE rollback completed" << std::endl;
                break;
            }
            case WType::UPDATE_TUPLE: {
                // 回滚更新：恢复原来的记录
                std::cout << "[DEBUG] UPDATE_TUPLE rollback: restoring record at ("
                          << rid.page_no << "," << rid.slot_no << ")" << std::endl;
                // 首先获取当前记录用于删除索引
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
                std::cout << "[DEBUG] UPDATE_TUPLE rollback completed" << std::endl;
                break;
            }
        }
    }

    // 2 释放锁
    auto lock_set = txn->get_lock_set();
    for (auto &lock_data_id: *lock_set) {
        lock_manager_->unlock(txn, lock_data_id);
    }

    // 3 清空资源
    lock_set->clear();
    write_set->clear();

    // 4. 刷盘
    if (log_manager != nullptr) {

        log_manager->flush_log_to_disk();
    }

    // MVCC: 清理版本链中的进行中标记
    if (concurrency_mode_ == ConcurrencyMode::MVCC) {
        for (auto& write_record : *txn->get_write_set()) {
            auto version_link = GetVersionLink(write_record->GetRid(), write_record->GetTableName());
            if (version_link.has_value() && version_link->in_progress_) {
                // 回滚到前一个版本
                if (version_link->prev_.IsValid()) {
                    auto prev_undo_log = GetUndoLogOptional(version_link->prev_);
                    if (prev_undo_log.has_value()) {
                        VersionUndoLink prev_version_link;
                        prev_version_link.prev_ = prev_undo_log->prev_version_;
                        prev_version_link.in_progress_ = false;
                        UpdateVersionLink(write_record->GetRid(), prev_version_link, write_record->GetTableName());
                    } else {
                        // 没有前一个版本，删除版本链
                        UpdateVersionLink(write_record->GetRid(), std::nullopt, write_record->GetTableName());
                    }
                } else {
                    // 没有前一个版本，删除版本链
                    UpdateVersionLink(write_record->GetRid(), std::nullopt, write_record->GetTableName());
                }
            }
        }
    }

    // 5 更新事务状态
    txn->set_state(TransactionState::ABORTED);

    // MVCC: 从水印管理中移除事务
    watermark_.RemoveTxn(txn->get_start_ts());

    // 从运行事务集合中移除
    std::unique_lock<std::mutex> lock(latch_);
    running_txns_.erase(txn->get_transaction_id());
    lock.unlock();

    // 定期进行垃圾回收
    if (next_timestamp_ % 100 == 0) {
        GarbageCollection();
    }
}

// MVCC相关方法实现

/**
 * @description: 更新元组的undo链接
 * @param {RID} rid 记录ID
 * @param {UndoLink} undo_link undo链接
 * @param {std::string} table_name 表名
 */
void TransactionManager::UpdateUndoLink(Rid rid,
                                        std::optional<UndoLink> undo_link,
                                        const std::string &table_name) {
    std::unique_lock<std::shared_mutex> lock(page_version_info_mutex_);
    auto key = std::make_pair(table_name, rid);
    if (undo_link.has_value()) {
        page_version_info_[key].undo_link_ = undo_link.value();
    } else {
        page_version_info_.erase(key);
    }
}

/**
 * @description: 更新元组的版本链接
 * @param {Rid} rid 记录ID
 * @param {VersionUndoLink} version_link 版本链接
 * @param {std::string} table_name 表名
 */
void TransactionManager::UpdateVersionLink(
        Rid rid, std::optional<VersionUndoLink> version_link,
        const std::string &table_name) {
    std::unique_lock<std::shared_mutex> lock(page_version_info_mutex_);
    auto key = std::make_pair(table_name, rid);
    if (version_link.has_value()) {
        page_version_info_[key].version_link_ = version_link.value();
    } else {
        page_version_info_[key].version_link_ = std::nullopt;
    }
}

/**
 * @description: 获取元组的undo链接
 * @param {Rid} rid 记录ID
 * @param {std::string} table_name 表名
 * @return {std::optional<UndoLink>} undo链接
 */
std::optional<UndoLink>
TransactionManager::GetUndoLink(Rid rid, const std::string &table_name) {
    std::shared_lock<std::shared_mutex> lock(page_version_info_mutex_);
    auto key = std::make_pair(table_name, rid);
    auto it = page_version_info_.find(key);
    if (it != page_version_info_.end()) {
        return it->second.undo_link_;
    }
    return std::nullopt;
}

/**
 * @description: 获取元组的版本链接
 * @param {Rid} rid 记录ID
 * @param {std::string} table_name 表名
 * @return {std::optional<VersionUndoLink>} 版本链接
 */
std::optional<VersionUndoLink>
TransactionManager::GetVersionLink(Rid rid, const std::string &table_name) {
    std::shared_lock<std::shared_mutex> lock(page_version_info_mutex_);
    auto key = std::make_pair(table_name, rid);
    auto it = page_version_info_.find(key);
    if (it != page_version_info_.end()) {
        return it->second.version_link_;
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
    return watermark_.GetWatermark();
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

/**
 * @brief 检查写写冲突
 * @param rid 记录位置
 * @param table_name 表名
 * @param txn 当前事务
 * @return true 如果存在冲突，false 否则
 */
bool TransactionManager::CheckWriteWriteConflict(Rid rid, const std::string &table_name, Transaction *txn) {
    // 获取该记录的最新版本链接
    auto version_link = GetVersionLink(rid, table_name);
    
    if (!version_link.has_value()) {
        // 没有版本链，说明是新记录，无冲突
        return false;
    }
    
    // 检查最新版本是否正在进行中（属于其他未提交事务）
    if (version_link->in_progress_) {
        // 如果最新版本属于其他事务，则存在写写冲突
         if (version_link->prev_.prev_txn_ != txn->get_transaction_id()) {
             return true;
         }
    } else {
        // 版本已提交，检查提交时间戳是否大于当前事务的读时间戳
        auto undo_log_opt = GetUndoLogOptional(version_link->prev_);
        if (undo_log_opt.has_value()) {
            auto &undo_log = undo_log_opt.value();
            // 如果最新版本的提交时间戳大于当前事务的读时间戳，则存在冲突
            if (undo_log.ts_ > txn->get_start_ts()) {
                return true;
            }
        }
    }
    
    return false;
}

/**
 * @brief 为INSERT操作创建UndoLog并更新版本链
 */
void TransactionManager::CreateInsertUndoLog(Rid rid, const std::string &table_name, Transaction *txn) {
    // 获取当前版本链
    auto current_version_link = GetVersionLink(rid, table_name);
    
    // 创建INSERT的UndoLog（标记为删除，因为回滚时需要删除这条记录）
    UndoLog undo_log;
    undo_log.is_deleted_ = true;  // INSERT的回滚是删除
    undo_log.ts_ = 0;  // 初始时间戳为0，提交时更新
    if (current_version_link.has_value()) {
        undo_log.prev_version_ = current_version_link->prev_;
    }
    
    // 将UndoLog添加到事务中
    auto undo_link = txn->AppendUndoLog(std::move(undo_log));
    
    // 更新版本链
    VersionUndoLink new_version_link;
    new_version_link.prev_ = undo_link;
    new_version_link.in_progress_ = true;  // 标记为进行中
    UpdateVersionLink(rid, new_version_link, table_name);
}

/**
 * @brief 为UPDATE操作创建UndoLog并更新版本链
 */
void TransactionManager::CreateUpdateUndoLog(Rid rid, const std::string &table_name, const RmRecord &old_record, Transaction *txn) {
    // 获取当前版本链
    auto current_version_link = GetVersionLink(rid, table_name);
    
    // 创建UPDATE的UndoLog（保存旧值）
    UndoLog undo_log;
    undo_log.is_deleted_ = false;
    undo_log.ts_ = 0;  // 初始时间戳为0，提交时更新
    undo_log.tuple_test_ = new RmRecord(old_record);  // 保存完整的旧记录
    if (current_version_link.has_value()) {
        undo_log.prev_version_ = current_version_link->prev_;
    }
    
    // 将UndoLog添加到事务中
    auto undo_link = txn->AppendUndoLog(std::move(undo_log));
    
    // 更新版本链
    VersionUndoLink new_version_link;
    new_version_link.prev_ = undo_link;
    new_version_link.in_progress_ = true;  // 标记为进行中
    UpdateVersionLink(rid, new_version_link, table_name);
}

/**
 * @brief 为DELETE操作创建UndoLog并更新版本链
 */
void TransactionManager::CreateDeleteUndoLog(Rid rid, const std::string &table_name, const RmRecord &old_record, Transaction *txn) {
    // 获取当前版本链
    auto current_version_link = GetVersionLink(rid, table_name);
    
    // 创建DELETE的UndoLog（保存被删除的记录）
    UndoLog undo_log;
    undo_log.is_deleted_ = true;
    undo_log.ts_ = 0;  // 初始时间戳为0，提交时更新
    undo_log.tuple_test_ = new RmRecord(old_record);  // 保存完整的被删除记录
    if (current_version_link.has_value()) {
        undo_log.prev_version_ = current_version_link->prev_;
    }
    
    // 将UndoLog添加到事务中
    auto undo_link = txn->AppendUndoLog(std::move(undo_log));
    
    // 更新版本链
    VersionUndoLink new_version_link;
    new_version_link.prev_ = undo_link;
    new_version_link.in_progress_ = true;  // 标记为进行中
    UpdateVersionLink(rid, new_version_link, table_name);
}