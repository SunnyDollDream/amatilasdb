/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "lock_manager.h"
#include <algorithm>

/**
 * @description: 申请行级共享锁
 * @return {bool} 加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {Rid&} rid 加锁的目标记录ID 记录所在的表的fd
 * @param {int} tab_fd
 */
bool LockManager::lock_shared_on_record(Transaction* txn, const Rid& rid, int tab_fd) {
    std::unique_lock<std::mutex> lock(latch_);
    
    LockDataId lock_data_id(tab_fd, rid, LockDataType::RECORD);
    
    // 检查事务是否已经持有该锁
    auto lock_set = txn->get_lock_set();
    if (lock_set->find(lock_data_id) != lock_set->end()) {
        return true; // 已经持有锁
    }
    
    // 获取或创建锁请求队列
    auto& queue = lock_table_[lock_data_id];
    
    // 检查是否可以立即获得锁
    bool can_grant = (queue.group_lock_mode_ == GroupLockMode::NON_LOCK ||
                      queue.group_lock_mode_ == GroupLockMode::IS ||
                      queue.group_lock_mode_ == GroupLockMode::S);
    
    if (can_grant) {
        // 可以立即获得锁
        LockRequest request(txn->get_transaction_id(), LockMode::SHARED);
        request.granted_ = true;
        queue.request_queue_.push_back(request);
        
        // 更新队列锁模式
        if (queue.group_lock_mode_ == GroupLockMode::NON_LOCK) {
            queue.group_lock_mode_ = GroupLockMode::S;
        }
        
        // 将锁添加到事务的锁集合中
        lock_set->insert(lock_data_id);
        return true;
    }
    
    // 不能立即获得锁，使用no-wait策略直接返回false
    return false;
}

/**
 * @description: 申请行级排他锁
 * @return {bool} 加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {Rid&} rid 加锁的目标记录ID
 * @param {int} tab_fd 记录所在的表的fd
 */
bool LockManager::lock_exclusive_on_record(Transaction* txn, const Rid& rid, int tab_fd) {
    std::unique_lock<std::mutex> lock(latch_);
    
    LockDataId lock_data_id(tab_fd, rid, LockDataType::RECORD);
    
    std::cout << "[DEBUG] lock_exclusive_on_record: txn_id=" << txn->get_transaction_id()
              << ", rid=(" << rid.page_no << "," << rid.slot_no << "), tab_fd=" << tab_fd << std::endl;
    
    // 检查事务是否已经持有该锁
    auto lock_set = txn->get_lock_set();
    if (lock_set->find(lock_data_id) != lock_set->end()) {
        std::cout << "[DEBUG] lock_exclusive_on_record: already holds lock" << std::endl;
        return true; // 已经持有锁
    }
    
    // 获取或创建锁请求队列
    auto& queue = lock_table_[lock_data_id];
    
    std::cout << "[DEBUG] lock_exclusive_on_record: current group_lock_mode=" << (int)queue.group_lock_mode_
              << ", queue_size=" << queue.request_queue_.size() << std::endl;
    
    // 检查是否可以立即获得排他锁（队列为空或只有当前事务的请求）
    bool can_grant = (queue.group_lock_mode_ == GroupLockMode::NON_LOCK);
    
    if (can_grant) {
        std::cout << "[DEBUG] lock_exclusive_on_record: can grant lock immediately" << std::endl;
        // 可以立即获得锁
        LockRequest request(txn->get_transaction_id(), LockMode::EXCLUSIVE);
        request.granted_ = true;
        queue.request_queue_.push_back(request);
        
        // 更新队列锁模式
        queue.group_lock_mode_ = GroupLockMode::X;
        
        // 将锁添加到事务的锁集合中
        lock_set->insert(lock_data_id);
        std::cout << "[DEBUG] lock_exclusive_on_record: lock granted successfully" << std::endl;
        return true;
    }
    
    std::cout << "[DEBUG] lock_exclusive_on_record: cannot grant lock, returning false" << std::endl;
    // 不能立即获得锁，使用no-wait策略直接返回false
    return false;
}

/**
 * @description: 申请表级读锁
 * @return {bool} 返回加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {int} tab_fd 目标表的fd
 */
bool LockManager::lock_shared_on_table(Transaction* txn, int tab_fd) {
    std::unique_lock<std::mutex> lock(latch_);
    
    LockDataId lock_data_id(tab_fd, LockDataType::TABLE);
    
    // 检查事务是否已经持有该锁
    auto lock_set = txn->get_lock_set();
    if (lock_set->find(lock_data_id) != lock_set->end()) {
        return true; // 已经持有锁
    }
    
    // 获取或创建锁请求队列
    auto& queue = lock_table_[lock_data_id];
    
    // 检查是否可以立即获得表级共享锁
    bool can_grant = (queue.group_lock_mode_ == GroupLockMode::NON_LOCK ||
                      queue.group_lock_mode_ == GroupLockMode::IS ||
                      queue.group_lock_mode_ == GroupLockMode::S);
    
    if (can_grant) {
        // 可以立即获得锁
        LockRequest request(txn->get_transaction_id(), LockMode::SHARED);
        request.granted_ = true;
        queue.request_queue_.push_back(request);
        
        // 更新队列锁模式
        if (queue.group_lock_mode_ == GroupLockMode::NON_LOCK) {
            queue.group_lock_mode_ = GroupLockMode::S;
        }
        
        // 将锁添加到事务的锁集合中
        lock_set->insert(lock_data_id);
        return true;
    }
    
    // 不能立即获得锁，使用no-wait策略直接返回false
    return false;
}

/**
 * @description: 申请表级写锁
 * @return {bool} 返回加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {int} tab_fd 目标表的fd
 */
bool LockManager::lock_exclusive_on_table(Transaction* txn, int tab_fd) {
    std::unique_lock<std::mutex> lock(latch_);
    
    LockDataId lock_data_id(tab_fd, LockDataType::TABLE);
    
    // 检查事务是否已经持有该锁
    auto lock_set = txn->get_lock_set();
    if (lock_set->find(lock_data_id) != lock_set->end()) {
        return true; // 已经持有锁
    }
    
    // 获取或创建锁请求队列
    auto& queue = lock_table_[lock_data_id];
    
    // 检查是否可以立即获得表级排他锁（队列为空）
    bool can_grant = (queue.group_lock_mode_ == GroupLockMode::NON_LOCK);
    
    if (can_grant) {
        // 可以立即获得锁
        LockRequest request(txn->get_transaction_id(), LockMode::EXCLUSIVE);
        request.granted_ = true;
        queue.request_queue_.push_back(request);
        
        // 更新队列锁模式
        queue.group_lock_mode_ = GroupLockMode::X;
        
        // 将锁添加到事务的锁集合中
        lock_set->insert(lock_data_id);
        return true;
    }
    
    // 不能立即获得锁，使用no-wait策略直接返回false
    return false;
}

/**
 * @description: 申请表级意向读锁
 * @return {bool} 返回加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {int} tab_fd 目标表的fd
 */
bool LockManager::lock_IS_on_table(Transaction* txn, int tab_fd) {
    std::unique_lock<std::mutex> lock(latch_);
    
    LockDataId lock_data_id(tab_fd, LockDataType::TABLE);
    
    // 检查事务是否已经持有该锁
    auto lock_set = txn->get_lock_set();
    if (lock_set->find(lock_data_id) != lock_set->end()) {
        return true; // 已经持有锁
    }
    
    // 获取或创建锁请求队列
    auto& queue = lock_table_[lock_data_id];
    
    // IS锁与IS、IX、S、SIX兼容，不与X兼容
    bool can_grant = (queue.group_lock_mode_ != GroupLockMode::X);
    
    if (can_grant) {
        // 可以立即获得锁
        LockRequest request(txn->get_transaction_id(), LockMode::INTENTION_SHARED);
        request.granted_ = true;
        queue.request_queue_.push_back(request);
        
        // 更新队列锁模式
        if (queue.group_lock_mode_ == GroupLockMode::NON_LOCK) {
            queue.group_lock_mode_ = GroupLockMode::IS;
        }
        
        // 将锁添加到事务的锁集合中
        lock_set->insert(lock_data_id);
        return true;
    }
    
    // 不能立即获得锁，使用no-wait策略直接返回false
    return false;
}

/**
 * @description: 申请表级意向写锁
 * @return {bool} 返回加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {int} tab_fd 目标表的fd
 */
bool LockManager::lock_IX_on_table(Transaction* txn, int tab_fd) {
    std::unique_lock<std::mutex> lock(latch_);
    
    LockDataId lock_data_id(tab_fd, LockDataType::TABLE);
    
    // 检查事务是否已经持有该锁
    auto lock_set = txn->get_lock_set();
    if (lock_set->find(lock_data_id) != lock_set->end()) {
        return true; // 已经持有锁
    }
    
    // 获取或创建锁请求队列
    auto& queue = lock_table_[lock_data_id];
    
    // IX锁与IS、IX兼容，不与S、X、SIX兼容
    bool can_grant = (queue.group_lock_mode_ == GroupLockMode::NON_LOCK ||
                      queue.group_lock_mode_ == GroupLockMode::IS ||
                      queue.group_lock_mode_ == GroupLockMode::IX);
    
    if (can_grant) {
        // 可以立即获得锁
        LockRequest request(txn->get_transaction_id(), LockMode::INTENTION_EXCLUSIVE);
        request.granted_ = true;
        queue.request_queue_.push_back(request);
        
        // 更新队列锁模式
        if (queue.group_lock_mode_ == GroupLockMode::NON_LOCK) {
            queue.group_lock_mode_ = GroupLockMode::IX;
        } else if (queue.group_lock_mode_ == GroupLockMode::IS) {
            queue.group_lock_mode_ = GroupLockMode::IX;
        }
        
        // 将锁添加到事务的锁集合中
        lock_set->insert(lock_data_id);
        return true;
    }
    
    // 不能立即获得锁，使用no-wait策略直接返回false
    return false;
}

/**
 * @description: 释放锁
 * @return {bool} 返回解锁是否成功
 * @param {Transaction*} txn 要释放锁的事务对象指针
 * @param {LockDataId} lock_data_id 要释放的锁ID
 */
bool LockManager::unlock(Transaction* txn, LockDataId lock_data_id) {
    std::unique_lock<std::mutex> lock(latch_);
    
    std::cout << "[DEBUG] unlock: txn_id=" << txn->get_transaction_id() 
              << ", lock_data_id=(fd=" << lock_data_id.fd_ << ", type=" << (int)lock_data_id.type_;
    if (lock_data_id.type_ == LockDataType::RECORD) {
        std::cout << ", rid=(" << lock_data_id.rid_.page_no << "," << lock_data_id.rid_.slot_no << ")";
    }
    std::cout << ")" << std::endl;
    
    // 检查锁表中是否存在该锁
    auto it = lock_table_.find(lock_data_id);
    if (it == lock_table_.end()) {
        std::cout << "[DEBUG] unlock: lock not found in table" << std::endl;
        return false; // 锁不存在
    }
    
    auto& queue = it->second;
    auto txn_id = txn->get_transaction_id();
    
    // 在队列中查找并移除该事务的锁请求
    auto& request_queue = queue.request_queue_;
    auto req_it = request_queue.end();
    for (auto it = request_queue.begin(); it != request_queue.end(); ++it) {
        if (it->txn_id_ == txn_id) {
            req_it = it;
            break;
        }
    }
    
    if (req_it == request_queue.end()) {
        std::cout << "[DEBUG] unlock: transaction does not hold this lock" << std::endl;
        return false; // 事务没有持有该锁
    }
    
    std::cout << "[DEBUG] unlock: removing lock request, lock_mode=" << (int)req_it->lock_mode_ << std::endl;
    
    // 移除锁请求
    request_queue.erase(req_it);
    
    // 从事务的锁集合中移除
    auto lock_set = txn->get_lock_set();
    lock_set->erase(lock_data_id);
    
    // 如果队列为空，重置组锁模式并可能删除队列
    if (request_queue.empty()) {
        std::cout << "[DEBUG] unlock: queue empty, removing from lock_table" << std::endl;
        queue.group_lock_mode_ = GroupLockMode::NON_LOCK;
        lock_table_.erase(it);
    } else {
        std::cout << "[DEBUG] unlock: queue not empty, updating group lock mode" << std::endl;
        // 重新计算组锁模式
        update_group_lock_mode(queue);
    }
    
    std::cout << "[DEBUG] unlock: success" << std::endl;
    return true;
}

/**
 * @description: 更新队列的组锁模式
 * @param {LockRequestQueue&} queue 锁请求队列
 */
void LockManager::update_group_lock_mode(LockRequestQueue& queue) {
    if (queue.request_queue_.empty()) {
        queue.group_lock_mode_ = GroupLockMode::NON_LOCK;
        return;
    }
    
    bool has_x = false, has_s = false, has_ix = false, has_is = false;
    
    for (const auto& request : queue.request_queue_) {
        if (!request.granted_) continue;
        
        switch (request.lock_mode_) {
            case LockMode::SHARED:
                has_s = true;
                break;
            case LockMode::EXCLUSIVE:
                has_x = true;
                break;
            case LockMode::INTENTION_SHARED:
                has_is = true;
                break;
            case LockMode::INTENTION_EXCLUSIVE:
                has_ix = true;
                break;
            case LockMode::S_IX:
                has_s = true;
                has_ix = true;
                break;
        }
    }
    
    if (has_x) {
        queue.group_lock_mode_ = GroupLockMode::X;
    } else if (has_s && has_ix) {
        queue.group_lock_mode_ = GroupLockMode::SIX;
    } else if (has_s) {
        queue.group_lock_mode_ = GroupLockMode::S;
    } else if (has_ix) {
        queue.group_lock_mode_ = GroupLockMode::IX;
    } else if (has_is) {
        queue.group_lock_mode_ = GroupLockMode::IS;
    } else {
        queue.group_lock_mode_ = GroupLockMode::NON_LOCK;
    }
}