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
#include "system/sm_manager.h"
#include "recovery/log_manager.h"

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
    // 设置int64_t的时间戳
    txn->set_start_ts(next_timestamp_);
    next_timestamp_++;

    // MVCC: 将事务添加到水印管理中
    watermark_.AddTxn(txn->get_start_ts());
    
    // MVCC: 将事务添加到活跃事务集合中
    MVCCManager::get_instance().add_active_txn(txn->get_transaction_id());
    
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

    // 1 MVCC: 先设置提交时间戳，再从运行事务集合中移除
    std::unique_lock<std::mutex> lock(latch_);
    
    // 设置提交时间戳
    txn->set_commit_ts(next_timestamp_);
    next_timestamp_++;
    
    // 从运行事务集合中移除（在设置提交时间戳之后）
    running_txns_.erase(txn->get_transaction_id());
    lock.unlock();
    
    // MVCC: 分配提交时间戳并更新版本链
    MVCCManager::get_instance().assign_commit_timestamp(txn->get_transaction_id(), txn->get_commit_ts());
    
    // MVCC: 从活跃事务集合中移除（必须在assign_commit_timestamp之后）
    MVCCManager::get_instance().remove_active_txn(txn->get_transaction_id());

    // 2 释放锁
    auto lock_set = txn->get_lock_set();
    // 创建lock_set的副本来避免在遍历时修改容器
    std::unordered_set<LockDataId> lock_set_copy = *lock_set;
    for (auto &lock_data_id: lock_set_copy) {
        lock_manager_->unlock(txn, lock_data_id);
    }

    // 3 释放资源
    lock_set->clear();
    
    // 释放write_set中的WriteRecord指针
    auto write_set = txn->get_write_set();
    std::cout << "[DEBUG] TransactionManager::commit: cleaning write_set with " << write_set->size() << " records" << std::endl;
    for (auto* write_record : *write_set) {
        delete write_record;
    }
    write_set->clear();

    // 4 日志刷入磁盘
    if (log_manager != nullptr) {
        log_manager->flush_log_to_disk();
    }

    // 5 更新事务状态
    txn->set_state(TransactionState::COMMITTED);
    
    // MVCC: 从水印管理中移除事务并更新提交时间戳
    watermark_.RemoveTxn(txn->get_start_ts());
    watermark_.UpdateCommitTs(txn->get_commit_ts());
    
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
    std::cout << "[DEBUG] Transaction " << txn->get_transaction_id() << " abort: write_set size = " << write_set->size() << std::endl;
    
    // 逆序回滚写操作
    for (auto i = write_set->rbegin(); i != write_set->rend(); i++) {
        WriteRecord *write_record = *i;
        auto &tab_name = write_record->GetTableName();
        auto &rid = write_record->GetRid();
        auto type = write_record->GetWriteType();
        
        std::cout << "[DEBUG] Rolling back operation: type=" << static_cast<int>(type) 
                  << ", table=" << tab_name << ", rid=(" << rid.page_no << "," << rid.slot_no << ")" << std::endl;

        // 获取表的文件句柄
        auto &fh = sm_manager_->fhs_[tab_name];
        auto &ih = sm_manager_->ihs_[tab_name];
        (void)ih; // 避免未使用变量警告

        // 获取表的元数据
        auto &tab_meta = sm_manager_->db_.get_table(tab_name);
        
        switch (type) {
            case WType::INSERT_TUPLE: {
                // 回滚插入：先删除索引项，再删除记录
                std::cout << "[DEBUG] INSERT_TUPLE rollback: deleting record at (" << rid.page_no << "," << rid.slot_no << ")" << std::endl;
                
                try {
                    // 首先获取当前记录用于删除索引项
                    auto insert_record = fh->get_record(rid, nullptr);
                    
                    // 删除索引项
                    for(size_t idx = 0; idx < tab_meta.indexes.size(); ++idx) {
                        auto& index = tab_meta.indexes[idx];
                        auto index_handle = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name, index.cols)).get();
                        char* key = new char[index.col_tot_len];
                        int offset = 0;
                        for(int j = 0; j < index.col_num; ++j) {
                            memcpy(key + offset, insert_record->data + index.cols[j].offset, index.cols[j].len);
                            offset += index.cols[j].len;
                        }
                        index_handle->delete_entry(key, txn);
                        delete[] key;
                    }
                    
                    // 尝试删除记录，如果失败则忽略（可能记录只存在于MVCC版本链中）
                     fh->delete_record(rid, nullptr);
                    
                } catch (const std::exception& e) {
                    std::cout << "[DEBUG] INSERT_TUPLE rollback error: " << e.what() << std::endl;
                    // 即使删除失败，也要继续处理其他回滚操作
                }
                
                // MVCC: 清理undo_link信息
                UpdateUndoLink(rid, std::nullopt, tab_name);
                break;
            }
            case WType::DELETE_TUPLE: {
                // 回滚删除：重新插入删除的记录和对应的索引项
                std::cout << "[DEBUG] DELETE_TUPLE rollback: reinserting record at (" << rid.page_no << "," << rid.slot_no << ")" << std::endl;
                fh->insert_record(rid, write_record->GetRecord().data);
                // 重新插入索引项
                for(size_t idx = 0; idx < tab_meta.indexes.size(); ++idx) {
                    auto& index = tab_meta.indexes[idx];
                    auto index_handle = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name, index.cols)).get();
                    char* key = new char[index.col_tot_len];
                    int offset = 0;
                    for(int j = 0; j < index.col_num; ++j) {
                        memcpy(key + offset, write_record->GetRecord().data + index.cols[j].offset, index.cols[j].len);
                        offset += index.cols[j].len;
                    }
                    index_handle->insert_entry(key, rid, txn);
                    delete[] key;
                }
                break;
            }
            case WType::UPDATE_TUPLE: {
                // 回滚更新：恢复原来的记录
                std::cout << "[DEBUG] UPDATE_TUPLE rollback: restoring record at (" << rid.page_no << "," << rid.slot_no << ")" << std::endl;
                // 首先获取当前记录用于删除索引
                auto update_current_record = fh->get_record(rid, nullptr);
                
                // 更新索引：删除当前记录的索引项，插入原始记录的索引项
                for(size_t idx = 0; idx < tab_meta.indexes.size(); ++idx) {
                    auto& index = tab_meta.indexes[idx];
                    auto index_handle = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name, index.cols)).get();
                    
                    // 删除当前记录的索引项
                    char* current_key = new char[index.col_tot_len];
                    int offset = 0;
                    for(int j = 0; j < index.col_num; ++j) {
                        memcpy(current_key + offset, update_current_record->data + index.cols[j].offset, index.cols[j].len);
                        offset += index.cols[j].len;
                    }
                    index_handle->delete_entry(current_key, txn);
                    delete[] current_key;
                    
                    // 插入原始记录的索引项
                    char* original_key = new char[index.col_tot_len];
                    offset = 0;
                    for(int j = 0; j < index.col_num; ++j) {
                        memcpy(original_key + offset, write_record->GetRecord().data + index.cols[j].offset, index.cols[j].len);
                        offset += index.cols[j].len;
                    }
                    index_handle->insert_entry(original_key, rid, txn);
                    delete[] original_key;
                }
                
                // 恢复记录到原始状态
                fh->update_record(rid, write_record->GetRecord().data, nullptr);
                break;
            }
        }
    }


    // 2 释放锁
    auto lock_set = txn->get_lock_set();
    // 创建lock_set的副本，避免在遍历时修改原容器导致迭代器失效
    auto lock_set_copy = *lock_set;
    for (auto &lock_data_id: lock_set_copy) {
        lock_manager_->unlock(txn, lock_data_id);
    }

    // 3 释放资源
    lock_set->clear();
    
    // 释放write_set中的WriteRecord指针
    for (auto* write_record : *write_set) {
        delete write_record;
    }
    write_set->clear();

    // 4. 刷盘
    if (log_manager != nullptr) {

        log_manager->flush_log_to_disk();
    }

    // 5 更新事务状态
    txn->set_state(TransactionState::ABORTED);
    
    // 6 MVCC: 先从活跃事务集合中移除，这样其他事务就不会看到已回滚事务的版本
    MVCCManager::get_instance().remove_active_txn(txn->get_transaction_id());
    
    // 从运行事务集合中移除
    std::unique_lock<std::mutex> lock(latch_);
    running_txns_.erase(txn->get_transaction_id());
    lock.unlock();
    
    // 然后回滚事务的所有版本
    MVCCManager::get_instance().rollback_transaction(txn->get_transaction_id());
    
    // MVCC: 从水印管理中移除事务
    watermark_.RemoveTxn(txn->get_start_ts());
    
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
void TransactionManager::UpdateUndoLink(Rid rid, std::optional<UndoLink> undo_link, const std::string& table_name) {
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
void TransactionManager::UpdateVersionLink(Rid rid, std::optional<VersionUndoLink> version_link, const std::string& table_name) {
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
std::optional<UndoLink> TransactionManager::GetUndoLink(Rid rid, const std::string& table_name) {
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
std::optional<VersionUndoLink> TransactionManager::GetVersionLink(Rid rid, const std::string& table_name) {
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
std::optional<UndoLog> TransactionManager::GetUndoLogOptional(UndoLink undo_link) {
    if (!undo_link.IsValid()) {
        return std::nullopt;
    }
    
    // 使用线程安全的方式检查事务是否存在
    std::unique_lock<std::mutex> lock(latch_);
    auto it = txn_map.find(undo_link.prev_txn_);
    if (it == txn_map.end()) {
        lock.unlock();
        return std::nullopt;
    }
    
    // 获取事务对象
    auto txn = it->second;
    lock.unlock();
    
    // 直接获取undo日志，不检查线程ID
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
 * @description: MVCC可见性判断：判断给定版本对当前事务是否可见
 * @param {Transaction*} txn 事务指针
 * @param {txn_id_t} version_txn_id 版本事务ID
 * @param {timestamp_t} version_ts 版本时间戳
 * @return {bool} 是否可见
 */
bool TransactionManager::IsVisible(Transaction* txn, txn_id_t version_txn_id, timestamp_t version_ts) {
    // 如果是当前事务修改的，则可见
    if (version_txn_id == txn->get_transaction_id()) {
        return true;
    }
    
    // 检查修改事务是否还在运行
    std::unique_lock<std::mutex> lock(latch_);
    bool is_running = (running_txns_.find(version_txn_id) != running_txns_.end());
    
    if (is_running) {
        // 修改事务还在运行，不可见
        lock.unlock();
        return false;
    }
    
    // 检查事务是否存在于txn_map中
    auto txn_it = txn_map.find(version_txn_id);
    if (txn_it != txn_map.end()) {
        // 事务存在但不在running_txns_中，说明已经提交，检查提交时间戳
        Transaction* version_txn = txn_it->second;
        timestamp_t commit_ts = version_txn->get_commit_ts();
        lock.unlock();
        
        // 如果提交时间戳无效，说明事务还未提交，不可见
        if (commit_ts == INVALID_TS) {
            return false;
        }
        
        // 检查提交时间戳是否在当前事务开始之前
        return commit_ts < txn->get_start_ts();
    } else {
        // 事务不存在，说明已经中止，不可见
        lock.unlock();
        return false;
    }
}

/**
 * @description: 重构元组：根据undo日志链重构指定版本的元组
 * @param {RmRecord*} base_record 基础记录
 * @param {UndoLink} undo_link undo链接
 * @param {Transaction*} txn 事务指针
 * @param {std::string} table_name 表名
 * @return {std::unique_ptr<RmRecord>} 重构的记录
 */
std::unique_ptr<RmRecord> TransactionManager::ReconstructTuple(const RmRecord* base_record, 
                                                               UndoLink undo_link, 
                                                               Transaction* txn, 
                                                               const std::string& table_name) {
    if (!undo_link.IsValid()) {
        // 没有undo链接，返回基础记录的副本
        return std::make_unique<RmRecord>(base_record->size, base_record->data);
    }
    
    // 创建基础记录的副本
    auto result = std::make_unique<RmRecord>(base_record->size, base_record->data);
    
    // 沿着undo链向前回溯
    auto current_undo_link = undo_link;
    while (current_undo_link.IsValid()) {
        auto undo_log_opt = GetUndoLogOptional(current_undo_link);
        if (!undo_log_opt.has_value()) {
            break;
        }
        
        auto undo_log = undo_log_opt.value();
        auto modifier_txn_id = current_undo_link.prev_txn_;
        
        // 检查这个版本对当前事务是否可见
        if (IsVisible(txn, modifier_txn_id, undo_log.ts_)) {
            // 如果可见，使用这个版本并停止回溯
            if (undo_log.tuple_test_ != nullptr) {
                result = std::make_unique<RmRecord>(undo_log.tuple_test_->size, undo_log.tuple_test_->data);
            }
            break;
        }
        // 如果不可见，继续回溯到更早的版本
        
        // 移动到下一个undo链接
        current_undo_link = undo_log.prev_version_;
    }
    
    return result;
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
        auto* txn = it->second;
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