/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "log_recovery.h"
#include "common/config.h"

/**
 * @description: analyze阶段，需要获得脏页表（DPT）和未完成的事务列表（ATT）
 */
void RecoveryManager::analyze() {
    // 清空之前的状态
    lsn_mapping_.clear();
    active_txn_.clear();
    
    // 读取日志文件
    int log_file_size = disk_manager_->get_file_size(LOG_FILE_NAME);
    if (log_file_size <= 0) {
        printf("Log file does not exist or is empty, skipping analysis phase.\n");
        return;
    }
    
    char* log_data = new char[log_file_size];
    disk_manager_->read_log(log_data, log_file_size, 0);
    
    int offset = 0;
    while (offset < log_file_size) {
        LogRecord* log_record = nullptr;
        LogType log_type = *reinterpret_cast<LogType*>(log_data + offset + OFFSET_LOG_TYPE);
        
        switch (log_type) {
            case LogType::BEGIN: {
                BeginLogRecord* begin_record = new BeginLogRecord(INVALID_TXN_ID);
                begin_record->deserialize(log_data + offset);
                active_txn_.insert(begin_record->log_tid_);
                lsn_mapping_[begin_record->log_tid_] = begin_record->lsn_;
                log_record = begin_record;
                break;
            }
            case LogType::COMMIT: {
                CommitLogRecord* commit_record = new CommitLogRecord(INVALID_TXN_ID);
                commit_record->deserialize(log_data + offset);
                active_txn_.erase(commit_record->log_tid_);
                log_record = commit_record;
                break;
            }
            case LogType::ABORT: {
                AbortLogRecord* abort_record = new AbortLogRecord(INVALID_TXN_ID);
                abort_record->deserialize(log_data + offset);
                active_txn_.erase(abort_record->log_tid_);
                log_record = abort_record;
                break;
            }
            case LogType::INSERT: {
                RmRecord temp_record;
                Rid temp_rid;
                std::string temp_table;
                InsertLogRecord* insert_record = new InsertLogRecord(INVALID_TXN_ID, temp_record, temp_rid, temp_table);
                insert_record->deserialize(log_data + offset);
                lsn_mapping_[insert_record->log_tid_] = insert_record->lsn_;
                log_record = insert_record;
                break;
            }
            case LogType::DELETE: {
                RmRecord temp_record;
                Rid temp_rid;
                std::string temp_table;
                DeleteLogRecord* delete_record = new DeleteLogRecord(INVALID_TXN_ID, temp_record, temp_rid, temp_table, INVALID_LSN);
                delete_record->deserialize(log_data + offset);
                lsn_mapping_[delete_record->log_tid_] = delete_record->lsn_;
                log_record = delete_record;
                break;
            }
            case LogType::UPDATE: {
                RmRecord temp_old, temp_new;
                Rid temp_rid;
                std::string temp_table;
                UpdateLogRecord* update_record = new UpdateLogRecord(INVALID_TXN_ID, temp_old, temp_new, temp_rid, temp_table, INVALID_LSN);
                update_record->deserialize(log_data + offset);
                lsn_mapping_[update_record->log_tid_] = update_record->lsn_;
                log_record = update_record;
                break;
            }
            case LogType::STATIC_CHECKPOINT: {
                StaticCheckpointLogRecord* checkpoint_record = new StaticCheckpointLogRecord();
                checkpoint_record->deserialize(log_data + offset);
                // 遇到静态检查点，清空之前的状态，从检查点开始重新分析
                active_txn_.clear();
                lsn_mapping_.clear();
                log_manager_->set_checkpoint_lsn(checkpoint_record->lsn_);
                log_record = checkpoint_record;
                break;
            }
        }
        
        if (log_record) {
            offset += log_record->log_tot_len_;
            delete log_record;
        } else {
            break;
        }
    }
    
    delete[] log_data;
}

/**
 * @description: 基于静态检查点的故障恢复
 */
void RecoveryManager::recover_from_checkpoint() {
    printf("Starting checkpoint-based crash recovery...\n");
    
    // 获取最后一个检查点的LSN
    lsn_t checkpoint_lsn = get_last_checkpoint_lsn();
    
    if (checkpoint_lsn == INVALID_LSN) {
        printf("No checkpoint found, performing full recovery...\n");
        recover();
        return;
    }
    
    printf("Found checkpoint at LSN %d, starting recovery from checkpoint...\n", checkpoint_lsn);
    
    // 从检查点开始分析
    analyze_from_lsn(checkpoint_lsn);
    printf("Analysis phase completed from checkpoint. Active transactions: %zu\n", active_txn_.size());
    
    // 从检查点开始重做
    redo_from_lsn(checkpoint_lsn);
    printf("Redo phase completed from checkpoint.\n");
    
    // 回滚未完成的事务
    undo();
    printf("Undo phase completed.\n");
    
    printf("Checkpoint-based crash recovery completed successfully.\n");
}

/**
 * @description: 获取最后一个检查点的LSN
 */
lsn_t RecoveryManager::get_last_checkpoint_lsn() {
    // 读取日志文件
    int log_file_size = disk_manager_->get_file_size(LOG_FILE_NAME);
    if (log_file_size <= 0) {
        return INVALID_LSN;
    }
    
    char* log_data = new char[log_file_size];
    disk_manager_->read_log(log_data, log_file_size, 0);
    
    lsn_t last_checkpoint_lsn = INVALID_LSN;
    
    // 扫描日志文件，找到最后一个检查点
    int offset = 0;
    while (offset < log_file_size) {
        LogType log_type = *reinterpret_cast<LogType*>(log_data + offset + OFFSET_LOG_TYPE);
        
        if (log_type == LogType::STATIC_CHECKPOINT) {
            StaticCheckpointLogRecord checkpoint_record;
            checkpoint_record.deserialize(log_data + offset);
            last_checkpoint_lsn = checkpoint_record.lsn_;
        }
        
        uint32_t log_len = *reinterpret_cast<uint32_t*>(log_data + offset + OFFSET_LOG_TOT_LEN);
        offset += log_len;
    }
    
    delete[] log_data;
    return last_checkpoint_lsn;
}

/**
 * @description: 从指定LSN开始分析日志
 */
void RecoveryManager::analyze_from_lsn(lsn_t start_lsn) {
    // 清空之前的状态
    lsn_mapping_.clear();
    active_txn_.clear();
    
    // 读取日志文件
    int log_file_size = disk_manager_->get_file_size(LOG_FILE_NAME);
    if (log_file_size <= 0) {
        printf("Log file does not exist or is empty, skipping analysis phase.\n");
        return;
    }
    
    char* log_data = new char[log_file_size];
    disk_manager_->read_log(log_data, log_file_size, 0);
    
    bool found_start = false;
    int offset = 0;
    
    while (offset < log_file_size) {
        LogRecord* log_record = nullptr;
        LogType log_type = *reinterpret_cast<LogType*>(log_data + offset + OFFSET_LOG_TYPE);
        lsn_t current_lsn = *reinterpret_cast<lsn_t*>(log_data + offset + OFFSET_LSN);
        
        // 找到起始LSN
        if (!found_start && current_lsn >= start_lsn) {
            found_start = true;
        }
        
        if (found_start) {
            switch (log_type) {
                case LogType::BEGIN: {
                    BeginLogRecord* begin_record = new BeginLogRecord(INVALID_TXN_ID);
                    begin_record->deserialize(log_data + offset);
                    active_txn_.insert(begin_record->log_tid_);
                    lsn_mapping_[begin_record->log_tid_] = begin_record->lsn_;
                    log_record = begin_record;
                    break;
                }
                case LogType::COMMIT: {
                    CommitLogRecord* commit_record = new CommitLogRecord(INVALID_TXN_ID);
                    commit_record->deserialize(log_data + offset);
                    active_txn_.erase(commit_record->log_tid_);
                    log_record = commit_record;
                    break;
                }
                case LogType::ABORT: {
                    AbortLogRecord* abort_record = new AbortLogRecord(INVALID_TXN_ID);
                    abort_record->deserialize(log_data + offset);
                    active_txn_.erase(abort_record->log_tid_);
                    log_record = abort_record;
                    break;
                }
                case LogType::INSERT: {
                    RmRecord temp_record;
                    Rid temp_rid;
                    std::string temp_table;
                    InsertLogRecord* insert_record = new InsertLogRecord(INVALID_TXN_ID, temp_record, temp_rid, temp_table);
                    insert_record->deserialize(log_data + offset);
                    lsn_mapping_[insert_record->log_tid_] = insert_record->lsn_;
                    log_record = insert_record;
                    break;
                }
                case LogType::DELETE: {
                    RmRecord temp_record;
                    Rid temp_rid;
                    std::string temp_table;
                    DeleteLogRecord* delete_record = new DeleteLogRecord(INVALID_TXN_ID, temp_record, temp_rid, temp_table, INVALID_LSN);
                    delete_record->deserialize(log_data + offset);
                    lsn_mapping_[delete_record->log_tid_] = delete_record->lsn_;
                    log_record = delete_record;
                    break;
                }
                case LogType::UPDATE: {
                    RmRecord temp_old, temp_new;
                    Rid temp_rid;
                    std::string temp_table;
                    UpdateLogRecord* update_record = new UpdateLogRecord(INVALID_TXN_ID, temp_old, temp_new, temp_rid, temp_table, INVALID_LSN);
                    update_record->deserialize(log_data + offset);
                    lsn_mapping_[update_record->log_tid_] = update_record->lsn_;
                    log_record = update_record;
                    break;
                }
                case LogType::STATIC_CHECKPOINT: {
                    StaticCheckpointLogRecord* checkpoint_record = new StaticCheckpointLogRecord();
                    checkpoint_record->deserialize(log_data + offset);
                    log_record = checkpoint_record;
                    break;
                }
            }
        }
        
        if (log_record) {
            offset += log_record->log_tot_len_;
            delete log_record;
        } else {
            uint32_t log_len = *reinterpret_cast<uint32_t*>(log_data + offset + OFFSET_LOG_TOT_LEN);
            offset += log_len;
        }
    }
    
    delete[] log_data;
}

/**
 * @description: 从指定LSN开始重做操作
 */
void RecoveryManager::redo_from_lsn(lsn_t start_lsn) {
    // 读取日志文件
    int log_file_size = disk_manager_->get_file_size(LOG_FILE_NAME);
    if (log_file_size <= 0) {
        printf("Log file does not exist or is empty, skipping redo phase.\n");
        return;
    }
    
    char* log_data = new char[log_file_size];
    disk_manager_->read_log(log_data, log_file_size, 0);
    
    std::set<txn_id_t> committed_txns;
    
    // 第一遍扫描：找出所有已提交的事务
    bool found_start = false;
    int offset = 0;
    while (offset < log_file_size) {
        LogType log_type = *reinterpret_cast<LogType*>(log_data + offset + OFFSET_LOG_TYPE);
        lsn_t current_lsn = *reinterpret_cast<lsn_t*>(log_data + offset + OFFSET_LSN);
        
        if (!found_start && current_lsn >= start_lsn) {
            found_start = true;
        }
        
        if (found_start && log_type == LogType::COMMIT) {
            CommitLogRecord commit_record(INVALID_TXN_ID);
            commit_record.deserialize(log_data + offset);
            committed_txns.insert(commit_record.log_tid_);
        }
        
        uint32_t log_len = *reinterpret_cast<uint32_t*>(log_data + offset + OFFSET_LOG_TOT_LEN);
        offset += log_len;
    }
    
    // 第二遍扫描：重做已提交事务的数据操作
    found_start = false;
    offset = 0;
    while (offset < log_file_size) {
        LogType log_type = *reinterpret_cast<LogType*>(log_data + offset + OFFSET_LOG_TYPE);
        lsn_t current_lsn = *reinterpret_cast<lsn_t*>(log_data + offset + OFFSET_LSN);
        txn_id_t txn_id = *reinterpret_cast<txn_id_t*>(log_data + offset + OFFSET_LOG_TID);
        
        if (!found_start && current_lsn >= start_lsn) {
            found_start = true;
        }
        
        if (found_start && committed_txns.count(txn_id) > 0) {
            switch (log_type) {
                case LogType::INSERT: {
                    InsertLogRecord* insert_record = new InsertLogRecord();
                    insert_record->deserialize(log_data + offset);
                    redo_insert(insert_record);
                    delete insert_record;
                    break;
                }
                case LogType::DELETE: {
                    RmRecord temp_record;
                    Rid temp_rid;
                    std::string temp_table;
                    DeleteLogRecord* delete_record = new DeleteLogRecord(INVALID_TXN_ID, temp_record, temp_rid, temp_table, INVALID_LSN);
                    delete_record->deserialize(log_data + offset);
                    redo_delete(delete_record);
                    delete delete_record;
                    break;
                }
                case LogType::UPDATE: {
                    RmRecord temp_old, temp_new;
                    Rid temp_rid;
                    std::string temp_table;
                    UpdateLogRecord* update_record = new UpdateLogRecord(INVALID_TXN_ID, temp_old, temp_new, temp_rid, temp_table, INVALID_LSN);
                    update_record->deserialize(log_data + offset);
                    redo_update(update_record);
                    delete update_record;
                    break;
                }
                case LogType::BEGIN:
                case LogType::COMMIT:
                case LogType::ABORT:
                case LogType::STATIC_CHECKPOINT:
                    // 这些日志类型不需要重做操作
                    break;
            }
        }
        
        uint32_t log_len = *reinterpret_cast<uint32_t*>(log_data + offset + OFFSET_LOG_TOT_LEN);
        offset += log_len;
    }
    
    delete[] log_data;
}

/**
 * @description: 执行完整的故障恢复流程
 */
void RecoveryManager::recover() {
    printf("Starting crash recovery...\n");
    
    // 分析阶段
    analyze();
    printf("Analysis phase completed. Active transactions: %zu\n", active_txn_.size());
    
    // 重做阶段
    redo();
    printf("Redo phase completed.\n");
    
    // 回滚阶段
    undo();
    printf("Undo phase completed.\n");
    
    printf("Crash recovery completed successfully.\n");
}

/**
 * @description: 重做插入操作
 */
void RecoveryManager::redo_insert(InsertLogRecord* log_record) {
    try {
        // 检查表是否存在于数据库元数据中
        std::string table_name(log_record->table_name_);
        if (!sm_manager_->db_.is_table(table_name)) {
            printf("Warning: Table %s not found in database metadata during redo_insert\n", log_record->table_name_);
            return;
        }
        
        // 检查文件句柄是否存在
        auto fh_iter = sm_manager_->fhs_.find(table_name);
        if (fh_iter == sm_manager_->fhs_.end() || fh_iter->second == nullptr) {
            printf("Warning: File handle for table %s not found during redo_insert\n", log_record->table_name_);
            return;
        }
        
        RmFileHandle* file_handle = fh_iter->second.get();
        // 检查记录是否已存在
        if (!file_handle->is_record(log_record->rid_)) {
            file_handle->insert_record(log_record->rid_, log_record->insert_value_.data);
            printf("Redo insert: table=%s, rid=(%d,%d)\n", log_record->table_name_, 
                   log_record->rid_.page_no, log_record->rid_.slot_no);
        }
    } catch (const std::exception& e) {
        printf("Error in redo_insert: %s\n", e.what());
    }
}

/**
 * @description: 重做删除操作
 */
void RecoveryManager::redo_delete(DeleteLogRecord* log_record) {
    try {
        // 检查表是否存在于数据库元数据中
        if (!sm_manager_->db_.is_table(log_record->table_name_)) {
            printf("Warning: Table %s not found in database metadata during redo_delete\n", log_record->table_name_.c_str());
            return;
        }
        
        // 检查文件句柄是否存在
        auto fh_iter = sm_manager_->fhs_.find(log_record->table_name_);
        if (fh_iter == sm_manager_->fhs_.end() || fh_iter->second == nullptr) {
            printf("Warning: File handle for table %s not found during redo_delete\n", log_record->table_name_.c_str());
            return;
        }
        
        RmFileHandle* file_handle = fh_iter->second.get();
        // 检查记录是否存在
        if (file_handle->is_record(log_record->rid_)) {
            file_handle->delete_record(log_record->rid_, nullptr);
            printf("Redo delete: table=%s, rid=(%d,%d)\n", log_record->table_name_.c_str(), 
                   log_record->rid_.page_no, log_record->rid_.slot_no);
        }
    } catch (const std::exception& e) {
        printf("Error in redo_delete: %s\n", e.what());
    }
}

/**
 * @description: 重做更新操作
 */
void RecoveryManager::redo_update(UpdateLogRecord* log_record) {
    try {
        // 检查表是否存在于数据库元数据中
        if (!sm_manager_->db_.is_table(log_record->table_name_)) {
            printf("Warning: Table %s not found in database metadata during redo_update\n", log_record->table_name_.c_str());
            return;
        }
        
        // 检查文件句柄是否存在
        auto fh_iter = sm_manager_->fhs_.find(log_record->table_name_);
        if (fh_iter == sm_manager_->fhs_.end() || fh_iter->second == nullptr) {
            printf("Warning: File handle for table %s not found during redo_update\n", log_record->table_name_.c_str());
            return;
        }
        
        RmFileHandle* file_handle = fh_iter->second.get();
        // 检查记录是否存在
        if (file_handle->is_record(log_record->rid_)) {
            file_handle->update_record(log_record->rid_, log_record->new_value_.data, nullptr);
            printf("Redo update: table=%s, rid=(%d,%d)\n", log_record->table_name_.c_str(), 
                   log_record->rid_.page_no, log_record->rid_.slot_no);
        }
    } catch (const std::exception& e) {
        printf("Error in redo_update: %s\n", e.what());
    }
}

/**
 * @description: 撤销插入操作（删除记录）
 */
void RecoveryManager::undo_insert(InsertLogRecord* log_record) {
    try {
        // 检查表是否存在于数据库元数据中
        std::string table_name(log_record->table_name_);
        if (!sm_manager_->db_.is_table(table_name)) {
            printf("Warning: Table %s not found in database metadata during undo_insert\n", log_record->table_name_);
            return;
        }
        
        // 检查文件句柄是否存在
        auto fh_iter = sm_manager_->fhs_.find(table_name);
        if (fh_iter == sm_manager_->fhs_.end() || fh_iter->second == nullptr) {
            printf("Warning: File handle for table %s not found during undo_insert\n", log_record->table_name_);
            return;
        }
        
        RmFileHandle* file_handle = fh_iter->second.get();
        // 检查记录是否存在
        if (file_handle->is_record(log_record->rid_)) {
            file_handle->delete_record(log_record->rid_, nullptr);
            printf("Undo insert: table=%s, rid=(%d,%d)\n", log_record->table_name_, 
                   log_record->rid_.page_no, log_record->rid_.slot_no);
        }
    } catch (const std::exception& e) {
        printf("Error in undo_insert: %s\n", e.what());
    }
}

/**
 * @description: 撤销删除操作（重新插入记录）
 */
void RecoveryManager::undo_delete(DeleteLogRecord* log_record) {
    try {
        // 检查表是否存在于数据库元数据中
        if (!sm_manager_->db_.is_table(log_record->table_name_)) {
            printf("Warning: Table %s not found in database metadata during undo_delete\n", log_record->table_name_.c_str());
            return;
        }
        
        // 检查文件句柄是否存在
        auto fh_iter = sm_manager_->fhs_.find(log_record->table_name_);
        if (fh_iter == sm_manager_->fhs_.end() || fh_iter->second == nullptr) {
            printf("Warning: File handle for table %s not found during undo_delete\n", log_record->table_name_.c_str());
            return;
        }
        
        RmFileHandle* file_handle = fh_iter->second.get();
        // 检查记录是否不存在
        if (!file_handle->is_record(log_record->rid_)) {
            file_handle->insert_record(log_record->rid_, log_record->delete_value_.data);
            printf("Undo delete: table=%s, rid=(%d,%d)\n", log_record->table_name_.c_str(), 
                   log_record->rid_.page_no, log_record->rid_.slot_no);
        }
    } catch (const std::exception& e) {
        printf("Error in undo_delete: %s\n", e.what());
    }
}

/**
 * @description: 撤销更新操作（恢复到旧值）
 */
void RecoveryManager::undo_update(UpdateLogRecord* log_record) {
    try {
        // 检查表是否存在于数据库元数据中
        if (!sm_manager_->db_.is_table(log_record->table_name_)) {
            printf("Warning: Table %s not found in database metadata during undo_update\n", log_record->table_name_.c_str());
            return;
        }
        
        // 检查文件句柄是否存在
        auto fh_iter = sm_manager_->fhs_.find(log_record->table_name_);
        if (fh_iter == sm_manager_->fhs_.end() || fh_iter->second == nullptr) {
            printf("Warning: File handle for table %s not found during undo_update\n", log_record->table_name_.c_str());
            return;
        }
        
        RmFileHandle* file_handle = fh_iter->second.get();
        // 检查记录是否存在
        if (file_handle->is_record(log_record->rid_)) {
            file_handle->update_record(log_record->rid_, log_record->old_value_.data, nullptr);
            printf("Undo update: table=%s, rid=(%d,%d)\n", log_record->table_name_.c_str(), 
                   log_record->rid_.page_no, log_record->rid_.slot_no);
        }
    } catch (const std::exception& e) {
        printf("Error in undo_update: %s\n", e.what());
    }
}

/**
 * @description: 重做所有未落盘的操作
 */
void RecoveryManager::redo() {
    // 读取日志文件
    int log_file_size = disk_manager_->get_file_size(LOG_FILE_NAME);
    if (log_file_size <= 0) {
        printf("Log file does not exist or is empty, skipping redo phase.\n");
        return;
    }
    
    char* log_data = new char[log_file_size];
    disk_manager_->read_log(log_data, log_file_size, 0);
    
    std::set<txn_id_t> committed_txns;
    std::vector<LogRecord*> data_records;
    
    // 第一遍扫描：找出所有已提交的事务
    int offset = 0;
    while (offset < log_file_size) {
        LogType log_type = *reinterpret_cast<LogType*>(log_data + offset + OFFSET_LOG_TYPE);
        
        if (log_type == LogType::COMMIT) {
            CommitLogRecord commit_record(INVALID_TXN_ID);
            commit_record.deserialize(log_data + offset);
            committed_txns.insert(commit_record.log_tid_);
        }
        
        uint32_t log_len = *reinterpret_cast<uint32_t*>(log_data + offset + OFFSET_LOG_TOT_LEN);
        offset += log_len;
    }
    
    // 第二遍扫描：重做已提交事务的数据操作
    offset = 0;
    while (offset < log_file_size) {
        LogType log_type = *reinterpret_cast<LogType*>(log_data + offset + OFFSET_LOG_TYPE);
        txn_id_t txn_id = *reinterpret_cast<txn_id_t*>(log_data + offset + OFFSET_LOG_TID);
        
        if (committed_txns.count(txn_id) > 0) {
            switch (log_type) {
                case LogType::INSERT: {
                    InsertLogRecord* insert_record = new InsertLogRecord();
                    insert_record->deserialize(log_data + offset);
                    redo_insert(insert_record);
                    delete insert_record;
                    break;
                }
                case LogType::DELETE: {
                    RmRecord temp_record;
                    Rid temp_rid;
                    std::string temp_table;
                    DeleteLogRecord* delete_record = new DeleteLogRecord(INVALID_TXN_ID, temp_record, temp_rid, temp_table, INVALID_LSN);
                    delete_record->deserialize(log_data + offset);
                    redo_delete(delete_record);
                    delete delete_record;
                    break;
                }
                case LogType::UPDATE: {
                    RmRecord temp_old, temp_new;
                    Rid temp_rid;
                    std::string temp_table;
                    UpdateLogRecord* update_record = new UpdateLogRecord(INVALID_TXN_ID, temp_old, temp_new, temp_rid, temp_table, INVALID_LSN);
                    update_record->deserialize(log_data + offset);
                    redo_update(update_record);
                    delete update_record;
                    break;
                }
                case LogType::BEGIN:
                case LogType::COMMIT:
                case LogType::ABORT:
                case LogType::STATIC_CHECKPOINT:
                    // 这些日志类型不需要重做操作
                    break;
            }
        }
        
        uint32_t log_len = *reinterpret_cast<uint32_t*>(log_data + offset + OFFSET_LOG_TOT_LEN);
        offset += log_len;
    }
    
    delete[] log_data;
}

/**
 * @description: 回滚未完成的事务
 */
void RecoveryManager::undo() {
    // 读取日志文件
    int log_file_size = disk_manager_->get_file_size(LOG_FILE_NAME);
    if (log_file_size <= 0) {
        printf("Log file does not exist or is empty, skipping undo phase.\n");
        return;
    }
    
    char* log_data = new char[log_file_size];
    disk_manager_->read_log(log_data, log_file_size, 0);
    
    // 收集未完成事务的所有操作记录
    std::vector<LogRecord*> undo_records;
    
    int offset = 0;
    while (offset < log_file_size) {
        LogType log_type = *reinterpret_cast<LogType*>(log_data + offset + OFFSET_LOG_TYPE);
        txn_id_t txn_id = *reinterpret_cast<txn_id_t*>(log_data + offset + OFFSET_LOG_TID);
        
        if (active_txn_.count(txn_id) > 0) {
            switch (log_type) {
                case LogType::INSERT: {
                    RmRecord temp_record;
                    Rid temp_rid;
                    std::string temp_table;
                    InsertLogRecord* insert_record = new InsertLogRecord(INVALID_TXN_ID, temp_record, temp_rid, temp_table);
                    insert_record->deserialize(log_data + offset);
                    undo_records.push_back(insert_record);
                    break;
                }
                case LogType::DELETE: {
                    RmRecord temp_record;
                    Rid temp_rid;
                    std::string temp_table;
                    DeleteLogRecord* delete_record = new DeleteLogRecord(INVALID_TXN_ID, temp_record, temp_rid, temp_table, INVALID_LSN);
                    delete_record->deserialize(log_data + offset);
                    undo_records.push_back(delete_record);
                    break;
                }
                case LogType::UPDATE: {
                    RmRecord temp_old, temp_new;
                    Rid temp_rid;
                    std::string temp_table;
                    UpdateLogRecord* update_record = new UpdateLogRecord(INVALID_TXN_ID, temp_old, temp_new, temp_rid, temp_table, INVALID_LSN);
                    update_record->deserialize(log_data + offset);
                    undo_records.push_back(update_record);
                    break;
                }
                case LogType::BEGIN:
                case LogType::COMMIT:
                case LogType::ABORT:
                case LogType::STATIC_CHECKPOINT:
                    // 这些日志类型不需要收集到撤销记录中
                    break;
            }
        }
        
        uint32_t log_len = *reinterpret_cast<uint32_t*>(log_data + offset + OFFSET_LOG_TOT_LEN);
        offset += log_len;
    }
    
    // 按LSN逆序回滚
    std::sort(undo_records.begin(), undo_records.end(), 
              [](const LogRecord* a, const LogRecord* b) {
                  return a->lsn_ > b->lsn_;
              });
    
    for (LogRecord* record : undo_records) {
        switch (record->log_type_) {
            case LogType::INSERT: {
                InsertLogRecord* insert_record = static_cast<InsertLogRecord*>(record);
                undo_insert(insert_record);
                break;
            }
            case LogType::DELETE: {
                DeleteLogRecord* delete_record = static_cast<DeleteLogRecord*>(record);
                undo_delete(delete_record);
                break;
            }
            case LogType::UPDATE: {
                UpdateLogRecord* update_record = static_cast<UpdateLogRecord*>(record);
                undo_update(update_record);
                break;
            }
            case LogType::BEGIN:
            case LogType::COMMIT:
            case LogType::ABORT:
            case LogType::STATIC_CHECKPOINT:
                // 这些日志类型不需要撤销操作
                break;
        }
        delete record;
    }
    
    delete[] log_data;
}