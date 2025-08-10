/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL
v2. You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERLY FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "log_recovery.h"
#include "../execution/executor_delete.h"
#include "checkpoint_manager.h"
#include <unordered_set>
#include <algorithm>

/**
 * @description: analyze阶段，需要获得脏页表（DPT）和未完成的事务列表（ATT）
 */
void RecoveryManager::analyze() {
    std::cout << "Starting ANALYZE phase..." << std::endl;
    
    // 清空之前的状态
    active_txns_.clear();
    committed_txns_.clear();
    
    // 从磁盘加载日志到缓冲区
    buffer_.load_from_disk(disk_manager_);
    lsn_t checkpoint_lsn = GetLastCheckpointLSN();
    
    if (checkpoint_lsn != INVALID_LSN) {
        std::cout << "Found checkpoint at LSN: " << checkpoint_lsn << std::endl;
        
        // 从检查点开始加载日志
        buffer_.load_from_checkpoint(disk_manager_, checkpoint_lsn, checkpoint_offset_);
        
        // 处理检查点记录
        if (buffer_.has_next_log()) {
            auto checkpoint_record = buffer_.get_next_log();
            if (checkpoint_record->log_type_ == LogType::CHECKPOINT) {
                auto* cp_record = static_cast<CheckpointLogRecord*>(checkpoint_record.get());
                
                // 将检查点时的活跃事务加入undo_list
                for (auto txn_id : cp_record->active_txns_) {
                    active_txns_[txn_id] = checkpoint_lsn;
                    std::cout << "Checkpoint active transaction: " << txn_id << std::endl;
                }
            }
        }
    } else {
        std::cout << "No checkpoint found, starting from beginning" << std::endl;
        buffer_.load_from_disk(disk_manager_);
    }
    // 扫描所有日志记录
    while (buffer_.has_next_log()) {
        auto log_record = buffer_.get_next_log();
        if (!log_record) break;
        
        txn_id_t txn_id = log_record->log_tid_;
        
        switch (log_record->log_type_) {
            case LogType::begin: {
                // 事务开始，加入活跃事务列表
                active_txns_[txn_id] = log_record->lsn_;
                std::cout << "Found BEGIN for transaction " << txn_id << " at LSN " << log_record->lsn_ << std::endl;
                break;
            }
            
            case LogType::INSERT:
            case LogType::DELETE:
            case LogType::UPDATE: {
                // 数据操作，更新活跃事务的最后LSN
                if (active_txns_.find(txn_id) != active_txns_.end()) {
                    active_txns_[txn_id] = log_record->lsn_;
                }
                
                // 记录需要REDO的操作（所有已提交的事务操作）
                // 这里先记录所有操作，后面会根据事务状态过滤
                pending_redo_logs_.push_back(std::move(log_record));
                break;
            }
            
            case LogType::commit: {
                // 事务提交
                if (active_txns_.find(txn_id) != active_txns_.end()) {
                    committed_txns_.insert(txn_id);
                    active_txns_.erase(txn_id);
                    std::cout << "Transaction " << txn_id << " committed at LSN " << log_record->lsn_ << std::endl;
                }
                break;
            }
            
            case LogType::ABORT: {
                // 事务中止，从活跃列表中移除
                active_txns_.erase(txn_id);
                std::cout << "Transaction " << txn_id << " aborted at LSN " << log_record->lsn_ << std::endl;
                break;
            }
            case LogType::CHECKPOINT: {
                // 跳过检查点记录，已经处理过了
                break;
            }
        }
    }
    
    // 分析结果
    std::cout << "ANALYZE phase completed:" << std::endl;
    std::cout << "- Active (uncommitted) transactions: " << active_txns_.size() << std::endl;
    std::cout << "- Committed transactions: " << committed_txns_.size() << std::endl;
    
    // 输出活跃事务列表（需要UNDO）
//     for (const auto& pair : active_txns_) {
//         std::cout << "  Uncommitted txn " << pair.first << " (last LSN: " << pair.second << ")" << std::endl;
//     }
}

/**
 * @brief 获取最后一个检查点的LSN
 */
lsn_t RecoveryManager::GetLastCheckpointLSN() {
    std::ifstream restart_file("restart.info", std::ios::binary);
    if (!restart_file.is_open()) {
        std::cout << "No restart.info found" << std::endl;
        return INVALID_LSN;
    }
    
    // 读取扩展的检查点信息
    CheckpointInfo checkpoint_info;
    restart_file.read(reinterpret_cast<char*>(&checkpoint_info), sizeof(CheckpointInfo));
    restart_file.close();
    
    // 存储检查点位置供load_from_checkpoint使用
    checkpoint_offset_ = checkpoint_info.checkpoint_offset;
    
    std::cout << "Found checkpoint at LSN: " << checkpoint_info.checkpoint_lsn 
              << ", offset: " << checkpoint_info.checkpoint_offset << std::endl;
    
    return checkpoint_info.checkpoint_lsn;
}

/**
 * @description: 重做所有未落盘的操作
 */
void RecoveryManager::redo() {
    std::cout << "Starting REDO phase..." << std::endl;
    
    int redo_count = 0;
    
    // 重做所有已提交事务的操作
    for (const auto& log_record : pending_redo_logs_) {
        last_txn_id = log_record->log_tid_;
        
        // 只重做已提交事务的操作
        if (committed_txns_.find(last_txn_id) != committed_txns_.end()) {
            switch (log_record->log_type_) {
                case LogType::INSERT: {
                    redo_insert(static_cast<InsertLogRecord*>(log_record.get()));
                    redo_count++;
                    break;
                }
                case LogType::DELETE: {
                    redo_delete(static_cast<DeleteLogRecord*>(log_record.get()));
                    redo_count++;
                    break;
                }
                case LogType::UPDATE: {
                    redo_update(static_cast<UpdateLogRecord*>(log_record.get()));
                    redo_count++;
                    break;
                }
            }
        }
    }
    extern std::unique_ptr<TransactionManager> txn_manager;
    txn_manager->SetNextTransactionId(last_txn_id + 1);
    std::cout << "REDO phase completed. Redid " << redo_count << " operations." << std::endl;
}

/**
 * @description: 回滚未完成的事务
 */
void RecoveryManager::undo() {
    std::cout << "Starting UNDO phase..." << std::endl;
    
    int undo_count = 0;
    
    // 为每个未提交事务收集需要撤销的操作
    std::vector<LogRecord*> undo_operations;
    
    for (const auto& log_record : pending_redo_logs_) {
        last_txn_id = log_record->log_tid_;
        
        // 只处理未提交事务的操作
        if (active_txns_.find(last_txn_id) != active_txns_.end()) {
            undo_operations.push_back(log_record.get());
        }
    }
    
    // 按LSN逆序排序（后进先出）
    std::sort(undo_operations.begin(), undo_operations.end(),
              [](const LogRecord* a, const LogRecord* b) {
                  return a->lsn_ > b->lsn_;
              });
    
    // 执行撤销操作
    for (LogRecord* log_record : undo_operations) {
        switch (log_record->log_type_) {
            case LogType::INSERT: {
                undo_insert(static_cast<InsertLogRecord*>(log_record));
                undo_count++;
                break;
            }
            case LogType::DELETE: {
                undo_delete(static_cast<DeleteLogRecord*>(log_record));
                undo_count++;
                break;
            }
            case LogType::UPDATE: {
                undo_update(static_cast<UpdateLogRecord*>(log_record));
                undo_count++;
                break;
            }
        }
    }
    extern std::unique_ptr<TransactionManager> txn_manager;
    txn_manager->SetNextTransactionId(last_txn_id + 1);
    std::cout << "UNDO phase completed. Undid " << undo_count << " operations." << std::endl;
}


void RecoveryManager::redo_insert(InsertLogRecord* log_record) {
    try {
        std::string table_name(log_record->table_name_, log_record->table_name_size_);
        auto fh = sm_manager_->fhs_[table_name].get();
        
        // 重新插入记录到指定位置
        fh->insert_record_at_rid(log_record->rid_, log_record->insert_value_.data);
        
        std::cout << "REDO INSERT: table=" << table_name 
                  << " rid=(" << log_record->rid_.page_no << "," << log_record->rid_.slot_no << ")" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "REDO INSERT failed: " << e.what() << std::endl;
    }
}

void RecoveryManager::redo_delete(DeleteLogRecord* log_record) {
    try {
        std::string table_name(log_record->table_name_, log_record->table_name_size_);
        auto fh = sm_manager_->fhs_[table_name].get();
        
        // 重新删除记录
        fh->delete_record(log_record->rid_, nullptr);
        
        std::cout << "REDO DELETE: table=" << table_name 
                  << " rid=(" << log_record->rid_.page_no << "," << log_record->rid_.slot_no << ")" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "REDO DELETE failed: " << e.what() << std::endl;
    }
}

void RecoveryManager::redo_update(UpdateLogRecord* log_record) {
    try {
        std::string table_name(log_record->table_name_, log_record->table_name_size_);
        auto fh = sm_manager_->fhs_[table_name].get();
        
        // 重新更新记录为新值
        fh->update_record(log_record->rid_, log_record->new_value_.data, nullptr);
        
        std::cout << "REDO UPDATE: table=" << table_name 
                  << " rid=(" << log_record->rid_.page_no << "," << log_record->rid_.slot_no << ")" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "REDO UPDATE failed: " << e.what() << std::endl;
    }
}

void RecoveryManager::undo_insert(InsertLogRecord* log_record) {
    try {
        std::string table_name(log_record->table_name_, log_record->table_name_size_);
        auto fh = sm_manager_->fhs_[table_name].get();
        
        // 撤销插入 = 删除记录
        fh->delete_record(log_record->rid_, nullptr);
        
        std::cout << "UNDO INSERT: table=" << table_name 
                  << " rid=(" << log_record->rid_.page_no << "," << log_record->rid_.slot_no << ")" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "UNDO INSERT failed: " << e.what() << std::endl;
    }
}

void RecoveryManager::undo_delete(DeleteLogRecord* log_record) {
    try {
        std::string table_name(log_record->table_name_, log_record->table_name_size_);
        auto fh = sm_manager_->fhs_[table_name].get();
        
        // 撤销删除 = 重新插入原记录
        fh->insert_record_at_rid(log_record->rid_, log_record->delete_value_.data);
        
        std::cout << "UNDO DELETE: table=" << table_name 
                  << " rid=(" << log_record->rid_.page_no << "," << log_record->rid_.slot_no << ")" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "UNDO DELETE failed: " << e.what() << std::endl;
    }
}

void RecoveryManager::undo_update(UpdateLogRecord* log_record) {
    try {
        std::string table_name(log_record->table_name_, log_record->table_name_size_);
        auto fh = sm_manager_->fhs_[table_name].get();
        
        // 撤销更新 = 恢复为旧值
        fh->update_record(log_record->rid_, log_record->old_value_.data, nullptr);
        
        std::cout << "UNDO UPDATE: table=" << table_name 
                  << " rid=(" << log_record->rid_.page_no << "," << log_record->rid_.slot_no << ")" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "UNDO UPDATE failed: " << e.what() << std::endl;
    }
}

/**
 * @description: 恢复完成，清理恢复相关临时文件和状态
 */
void RecoveryManager::recovery_complete() {
    std::cout << "Starting recovery completion phase..." << std::endl;
    
    try {
        
        // 重置恢复管理器状态
        reset_recovery_manager();
        
        // 清理内存中的恢复状态
        cleanup_recovery_state();
        
        // 强制刷新所有缓冲区（确保数据一致性）
        // buffer_pool_manager_->flush_all_pages();
        
        std::cout << "=== Recovery completed successfully ===" << std::endl;
        std::cout << "Database is now in consistent state and ready for normal operations." << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error during recovery completion: " << e.what() << std::endl;
        throw;
    }
}

/**
 * @description: 清理恢复相关的内存状态
 */
void RecoveryManager::cleanup_recovery_state() {
    std::cout << "Cleaning up recovery state..." << std::endl;
    
    // 清空所有恢复相关的数据结构
    active_txns_.clear();
    committed_txns_.clear();
    pending_redo_logs_.clear();
    
    // 重置日志缓冲区的读取位置
    buffer_.reset_read_position();
    
    std::cout << "Recovery state cleaned up." << std::endl;
}

/**
 * @description: 重置恢复管理器到初始状态
 */
void RecoveryManager::reset_recovery_manager() {
    std::cout << "Resetting recovery manager state..." << std::endl;
    
    // 重置缓冲区
    memset(buffer_.buffer_, 0, sizeof(buffer_.buffer_));
    buffer_.offset_ = 0;
    buffer_.read_offset_ = 0;
    
    std::cout << "Recovery manager reset completed." << std::endl;
}