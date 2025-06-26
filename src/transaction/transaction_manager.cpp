/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL
v2. You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "transaction_manager.h"
#include "record/rm_file_handle.h"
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
    }
    // 3
    // 设置事务状态为DEFAULT
    txn->set_state(TransactionState::DEFAULT);
    // 设置int64_t的时间戳
    txn->set_start_ts(next_timestamp_);

    //将事务加入到全局事务表中
    txn_map[txn->get_transaction_id()] = txn;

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

    // 1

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
    // 逆序回滚写操作
    for (auto i = write_set->rbegin(); i != write_set->rend(); i++) {
        WriteRecord *write_record = *i;
        auto &tab_name = write_record->GetTableName();
        auto &rid = write_record->GetRid();
        auto type = write_record->GetWriteType();

        // 获取表的文件句柄
        auto &fh = sm_manager_->fhs_[tab_name];
        auto &ih = sm_manager_->ihs_[tab_name];

        // 获取表的元数据
        auto &tab_meta = sm_manager_->db_.get_table(tab_name);
        
        switch (type) {
            case WType::INSERT_TUPLE:
                // 回滚插入：先删除索引项，再删除记录
                // 删除索引项
                for(size_t idx = 0; idx < tab_meta.indexes.size(); ++idx) {
                    auto& index = tab_meta.indexes[idx];
                    auto index_handle = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name, index.cols)).get();
                    char* key = new char[index.col_tot_len];
                    int offset = 0;
                    for(int j = 0; j < index.col_num; ++j) {
                        memcpy(key + offset, write_record->GetRecord().data + index.cols[j].offset, index.cols[j].len);
                        offset += index.cols[j].len;
                    }
                    index_handle->delete_entry(key, txn);
                    delete[] key;
                }
                // 删除记录
                fh->delete_record(rid, nullptr);
                break;
            case WType::DELETE_TUPLE:
                // 回滚删除：重新插入删除的记录和对应的索引项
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
            case WType::UPDATE_TUPLE:
                // 回滚更新：恢复原来的记录
                // 首先需要获取当前记录用于删除索引
                auto current_record = fh->get_record(rid, nullptr);
                // 更新索引：删除旧索引项，插入新索引项
                for(size_t idx = 0; idx < tab_meta.indexes.size(); ++idx) {
                    auto& index = tab_meta.indexes[idx];
                    auto index_handle = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name, index.cols)).get();
                    
                    // 删除当前记录的索引项
                    char* old_key = new char[index.col_tot_len];
                    int offset = 0;
                    for(int j = 0; j < index.col_num; ++j) {
                        memcpy(old_key + offset, current_record->data + index.cols[j].offset, index.cols[j].len);
                        offset += index.cols[j].len;
                    }
                    index_handle->delete_entry(old_key, txn);
                    delete[] old_key;
                    
                    // 插入恢复后记录的索引项
                    char* new_key = new char[index.col_tot_len];
                    offset = 0;
                    for(int j = 0; j < index.col_num; ++j) {
                        memcpy(new_key + offset, write_record->GetRecord().data + index.cols[j].offset, index.cols[j].len);
                        offset += index.cols[j].len;
                    }
                    index_handle->insert_entry(new_key, rid, txn);
                    delete[] new_key;
                }
                // 更新记录
                fh->update_record(rid, write_record->GetRecord().data, nullptr);
                break;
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

    // 5 更新事务状态
    txn->set_state(TransactionState::ABORTED);
}