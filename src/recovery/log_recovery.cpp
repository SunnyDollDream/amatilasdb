/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL
v2. You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERELY FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "log_recovery.h"

/**
 * @description: Analyze log, initialize active transaction table and dirty page
 * table
 */
void RecoveryManager::analyze() {
  // 清空之前的状态
  lsn_mapping_.clear();
  active_txn_.clear();
  committed_txns_.clear();

  // 读取日志文件
  int log_file_size = disk_manager_->get_file_size(LOG_FILE_NAME);
  if (log_file_size <= 0) {
    printf("Log file does not exist or is empty, skipping analysis phase.\n");
    return;
  }

  // 使用分块读取避免内存分配问题
  const int CHUNK_SIZE = 64 * 1024; // 64KB chunks
  char *chunk_buffer = new char[CHUNK_SIZE];
  std::vector<char> log_data;

  try {
    // 分块读取整个日志文件
    uint32_t bytes_read = 0;
    while (bytes_read < log_file_size) {
      uint32_t chunk_size = std::min(static_cast<uint32_t>(CHUNK_SIZE),
                                     log_file_size - bytes_read);
      disk_manager_->read_log(chunk_buffer, chunk_size, bytes_read);

      // 将数据追加到vector中
      log_data.insert(log_data.end(), chunk_buffer, chunk_buffer + chunk_size);
      bytes_read += chunk_size;
    }

    delete[] chunk_buffer;

    // 现在处理日志记录
    uint32_t offset = 0;
    while (offset < log_file_size) {
      // 删除未使用的变量声明
      LogType log_type = *reinterpret_cast<LogType *>(log_data.data() + offset +
                                                      OFFSET_LOG_TYPE);

      switch (log_type) {
      case LogType::BEGIN: {
        BeginLogRecord begin_record(INVALID_TXN_ID);
        begin_record.deserialize(log_data.data() + offset);
        active_txn_.insert(begin_record.log_tid_);
        lsn_mapping_[begin_record.lsn_] = begin_record.log_tid_;
        break;
      }
      case LogType::COMMIT: {
        CommitLogRecord commit_record(INVALID_TXN_ID);
        commit_record.deserialize(log_data.data() + offset);
        active_txn_.erase(commit_record.log_tid_);
        committed_txns_.insert(commit_record.log_tid_);
        lsn_mapping_[commit_record.lsn_] = commit_record.log_tid_;
        break;
      }
      case LogType::ABORT: {
        AbortLogRecord abort_record(INVALID_TXN_ID);
        abort_record.deserialize(log_data.data() + offset);
        active_txn_.erase(abort_record.log_tid_);
        lsn_mapping_[abort_record.lsn_] = abort_record.log_tid_;
        break;
      }
      case LogType::INSERT: {
        InsertLogRecord insert_record;
        insert_record.deserialize(log_data.data() + offset);
        lsn_mapping_[insert_record.lsn_] = insert_record.log_tid_;
        break;
      }
      case LogType::DELETE: {
        DeleteLogRecord delete_record;
        delete_record.deserialize(log_data.data() + offset);
        lsn_mapping_[delete_record.lsn_] = delete_record.log_tid_;
        break;
      }
      case LogType::UPDATE: {
        UpdateLogRecord update_record;
        update_record.deserialize(log_data.data() + offset);
        lsn_mapping_[update_record.lsn_] = update_record.log_tid_;
        break;
      }
      case LogType::STATIC_CHECKPOINT: {
        StaticCheckpointLogRecord checkpoint_record;
        checkpoint_record.deserialize(log_data.data() + offset);
        // 静态检查点：清空所有恢复状态
        active_txn_.clear();
        lsn_mapping_.clear();
        dirty_page_table_.clear();
        lsn_mapping_[checkpoint_record.lsn_] = checkpoint_record.log_tid_;
        printf("Static checkpoint found at LSN %d, cleared recovery state\n",
               checkpoint_record.lsn_);
        break;
      }
      case LogType::CREATE_INDEX: {
        CreateIndexLogRecord create_index_record;
        create_index_record.deserialize(log_data.data() + offset);
        lsn_mapping_[create_index_record.lsn_] = create_index_record.log_tid_;
        break;
      }
      case LogType::DROP_INDEX: {
        DropIndexLogRecord drop_index_record;
        drop_index_record.deserialize(log_data.data() + offset);
        lsn_mapping_[drop_index_record.lsn_] = drop_index_record.log_tid_;
        break;
      }
      }

      uint32_t log_len = *reinterpret_cast<uint32_t *>(
          log_data.data() + offset + OFFSET_LOG_TOT_LEN);
      if (log_len == 0 || log_len > log_file_size) {
        printf(
            "Warning: Invalid log length %u at offset %d, stopping analysis\n",
            log_len, offset);
        break;
      }
      offset += log_len;
    }

  } catch (const std::bad_alloc &e) {
    delete[] chunk_buffer;
    printf("Memory allocation failed during analysis: %s\n", e.what());
    throw;
  } catch (const std::exception &e) {
    delete[] chunk_buffer;
    printf("Error during analysis: %s\n", e.what());
    throw;
  }
}

/**
 * @description: Redo insert operation
 */
void RecoveryManager::redo_insert(InsertLogRecord *log_record) {
  try {
    // 检查表是否存在于数据库元数据中
    if (!sm_manager_->db_.is_table(log_record->table_name_)) {
      printf("Warning: Table %s not found in database metadata during "
             "redo_insert\n",
             log_record->table_name_.c_str());
      return;
    }

    // 检查文件句柄是否存在
    auto fh_iter = sm_manager_->fhs_.find(log_record->table_name_);
    if (fh_iter == sm_manager_->fhs_.end() || fh_iter->second == nullptr) {
      printf("Warning: File handle for table %s not found during redo_insert\n",
             log_record->table_name_.c_str());
      return;
    }

    RmFileHandle *file_handle = fh_iter->second.get();
    // 检查记录是否已存在
    bool record_exists = file_handle->is_record(log_record->rid_);
    printf("    Record status check: table=%s, RID=(%d,%d), record exists=%s\n",
           log_record->table_name_.c_str(), log_record->rid_.page_no,
           log_record->rid_.slot_no, record_exists ? "yes" : "no");

    if (!record_exists) {
      file_handle->insert_record(log_record->rid_,
                                 log_record->insert_value_.data);
      is_need_redo_indexes_ = true; // 设置索引重建标志
      printf(
          "    INSERT operation executed successfully: table=%s, RID=(%d,%d)\n",
          log_record->table_name_.c_str(), log_record->rid_.page_no,
          log_record->rid_.slot_no);
    } else {
      printf("    INSERT operation skipped: record already exists\n");
    }
  } catch (const std::exception &e) {
    printf("Error in redo_insert: %s\n", e.what());
  }
}

/**
 * @description: Redo delete operation
 */
void RecoveryManager::redo_delete(DeleteLogRecord *log_record) {
  try {
    // 检查表是否存在于数据库元数据中
    if (!sm_manager_->db_.is_table(log_record->table_name_)) {
      printf("Warning: Table %s not found in database metadata during "
             "redo_delete\n",
             log_record->table_name_.c_str());
      return;
    }

    // 检查文件句柄是否存在
    auto fh_iter = sm_manager_->fhs_.find(log_record->table_name_);
    if (fh_iter == sm_manager_->fhs_.end() || fh_iter->second == nullptr) {
      printf("Warning: File handle for table %s not found during redo_delete\n",
             log_record->table_name_.c_str());
      return;
    }

    RmFileHandle *file_handle = fh_iter->second.get();
    // 检查记录是否存在
    bool record_exists = file_handle->is_record(log_record->rid_);
    printf("    Record status check: table=%s, RID=(%d,%d), record exists=%s\n",
           log_record->table_name_.c_str(), log_record->rid_.page_no,
           log_record->rid_.slot_no, record_exists ? "yes" : "no");

    if (record_exists) {
      file_handle->delete_record(log_record->rid_, nullptr);
      is_need_redo_indexes_ = true; // 设置索引重建标志
      printf(
          "    DELETE operation executed successfully: table=%s, RID=(%d,%d)\n",
          log_record->table_name_.c_str(), log_record->rid_.page_no,
          log_record->rid_.slot_no);
    } else {
      printf("    DELETE operation skipped: record does not exist\n");
    }
  } catch (const std::exception &e) {
    printf("Error in redo_delete: %s\n", e.what());
  }
}

/**
 * @description: Redo update operation
 */
void RecoveryManager::redo_update(UpdateLogRecord *log_record) {
  try {
    // 检查表是否存在于数据库元数据中
    if (!sm_manager_->db_.is_table(log_record->table_name_)) {
      printf("Warning: Table %s not found in database metadata during "
             "redo_update\n",
             log_record->table_name_.c_str());
      return;
    }

    // 检查文件句柄是否存在
    auto fh_iter = sm_manager_->fhs_.find(log_record->table_name_);
    if (fh_iter == sm_manager_->fhs_.end() || fh_iter->second == nullptr) {
      printf("Warning: File handle for table %s not found during redo_update\n",
             log_record->table_name_.c_str());
      return;
    }

    RmFileHandle *file_handle = fh_iter->second.get();
    // 检查记录是否存在
    bool record_exists = file_handle->is_record(log_record->rid_);
    printf("    Record status check: table=%s, RID=(%d,%d), record exists=%s\n",
           log_record->table_name_.c_str(), log_record->rid_.page_no,
           log_record->rid_.slot_no, record_exists ? "yes" : "no");

    if (record_exists) {
      file_handle->update_record(log_record->rid_, log_record->new_value_.data,
                                 nullptr);
      is_need_redo_indexes_ = true; // 设置索引重建标志
      printf(
          "    UPDATE operation executed successfully: table=%s, RID=(%d,%d)\n",
          log_record->table_name_.c_str(), log_record->rid_.page_no,
          log_record->rid_.slot_no);
    } else {
      printf("    UPDATE operation skipped: record does not exist\n");
    }
  } catch (const std::exception &e) {
    printf("Error in redo_update: %s\n", e.what());
  }
}

/**
 * @description: Undo insert operation (delete record)
 */
void RecoveryManager::undo_insert(InsertLogRecord *log_record) {
  try {
    // 检查表是否存在于数据库元数据中
    if (!sm_manager_->db_.is_table(log_record->table_name_)) {
      printf("Warning: Table %s not found in database metadata during "
             "undo_insert\n",
             log_record->table_name_.c_str());
      return;
    }

    // 检查文件句柄是否存在
    auto fh_iter = sm_manager_->fhs_.find(log_record->table_name_);
    if (fh_iter == sm_manager_->fhs_.end() || fh_iter->second == nullptr) {
      printf("Warning: File handle for table %s not found during undo_insert\n",
             log_record->table_name_.c_str());
      return;
    }

    RmFileHandle *file_handle = fh_iter->second.get();
    // 检查记录是否存在
    if (file_handle->is_record(log_record->rid_)) {
      file_handle->delete_record(log_record->rid_, nullptr);
      is_need_redo_indexes_ = true; // 设置索引重建标志
      printf("Undo insert: table=%s, rid=(%d,%d)\n",
             log_record->table_name_.c_str(), log_record->rid_.page_no,
             log_record->rid_.slot_no);
    }
  } catch (const std::exception &e) {
    printf("Error in undo_insert: %s\n", e.what());
  }
}

/**
 * @description: Undo delete operation (reinsert record)
 */
void RecoveryManager::undo_delete(DeleteLogRecord *log_record) {
  try {
    // 检查表是否存在于数据库元数据中
    if (!sm_manager_->db_.is_table(log_record->table_name_)) {
      printf("Warning: Table %s not found in database metadata during "
             "undo_delete\n",
             log_record->table_name_.c_str());
      return;
    }

    // 检查文件句柄是否存在
    auto fh_iter = sm_manager_->fhs_.find(log_record->table_name_);
    if (fh_iter == sm_manager_->fhs_.end() || fh_iter->second == nullptr) {
      printf("Warning: File handle for table %s not found during undo_delete\n",
             log_record->table_name_.c_str());
      return;
    }

    RmFileHandle *file_handle = fh_iter->second.get();
    // 检查记录是否不存在
    if (!file_handle->is_record(log_record->rid_)) {
      file_handle->insert_record(log_record->rid_,
                                 log_record->delete_value_.data);
      is_need_redo_indexes_ = true; // 设置索引重建标志
      printf("Undo delete: table=%s, rid=(%d,%d)\n",
             log_record->table_name_.c_str(), log_record->rid_.page_no,
             log_record->rid_.slot_no);
    }
  } catch (const std::exception &e) {
    printf("Error in undo_delete: %s\n", e.what());
  }
}

/**
 * @description: Undo update operation (restore to old value)
 */
void RecoveryManager::undo_update(UpdateLogRecord *log_record) {
  try {
    // 检查表是否存在于数据库元数据中
    if (!sm_manager_->db_.is_table(log_record->table_name_)) {
      printf("Warning: Table %s not found in database metadata during "
             "undo_update\n",
             log_record->table_name_.c_str());
      return;
    }

    // 检查文件句柄是否存在
    auto fh_iter = sm_manager_->fhs_.find(log_record->table_name_);
    if (fh_iter == sm_manager_->fhs_.end() || fh_iter->second == nullptr) {
      printf("Warning: File handle for table %s not found during undo_update\n",
             log_record->table_name_.c_str());
      return;
    }

    RmFileHandle *file_handle = fh_iter->second.get();
    // 检查记录是否存在
    if (file_handle->is_record(log_record->rid_)) {
      file_handle->update_record(log_record->rid_, log_record->old_value_.data,
                                 nullptr);
      is_need_redo_indexes_ = true; // 设置索引重建标志
      printf("Undo update: table=%s, rid=(%d,%d)\n",
             log_record->table_name_.c_str(), log_record->rid_.page_no,
             log_record->rid_.slot_no);
    }
  } catch (const std::exception &e) {
    printf("Error in undo_update: %s\n", e.what());
  }
}

/**
 * @description: Redo all operations not persisted to disk - Memory optimized
 * version
 */
void RecoveryManager::redo() {
  // 读取日志文件
  uint32_t log_file_size =
      static_cast<uint32_t>(disk_manager_->get_file_size(LOG_FILE_NAME));
  if (log_file_size == 0) {
    printf("Log file does not exist or is empty, skipping redo phase.\n");
    return;
  }

  printf("Starting redo phase with log file size: %d bytes\n", log_file_size);

  // 使用分块读取避免内存分配问题
  const int CHUNK_SIZE = 64 * 1024; // 64KB chunks
  char *chunk_buffer = new char[CHUNK_SIZE];
  std::vector<char> log_data;

  try {
    // 分块读取整个日志文件
    uint32_t bytes_read = 0;
    while (bytes_read < log_file_size) {
      uint32_t chunk_size = std::min(static_cast<uint32_t>(CHUNK_SIZE),
                                     log_file_size - bytes_read);
      disk_manager_->read_log(chunk_buffer, chunk_size, bytes_read);

      // 将数据追加到vector中
      log_data.insert(log_data.end(), chunk_buffer, chunk_buffer + chunk_size);
      bytes_read += chunk_size;

      // 打印进度
      if (bytes_read % (256 * 1024) == 0 || bytes_read == log_file_size) {
        printf("Read %d/%d bytes (%.1f%%)\n", bytes_read, log_file_size,
               100.0 * bytes_read / log_file_size);
      }
    }

    delete[] chunk_buffer;

    // 第一遍扫描：找出所有已提交的事务（使用analyze阶段收集的信息）
    printf("=== First scan: Finding committed transactions ===\n");
    uint32_t offset = 0;
    int log_record_count = 0;
    while (offset < log_data.size()) {
      LogType log_type = *reinterpret_cast<LogType *>(log_data.data() + offset +
                                                      OFFSET_LOG_TYPE);
      lsn_t lsn =
          *reinterpret_cast<lsn_t *>(log_data.data() + offset + OFFSET_LSN);
      txn_id_t txn_id = *reinterpret_cast<txn_id_t *>(log_data.data() + offset +
                                                      OFFSET_LOG_TID);
      uint32_t log_len = *reinterpret_cast<uint32_t *>(
          log_data.data() + offset + OFFSET_LOG_TOT_LEN);

      log_record_count++;
      printf(
          "Log record #%d: offset=%u, type=%d, LSN=%u, txn_id=%lu, length=%u\n",
          log_record_count, offset, (int)log_type, lsn, txn_id, log_len);

      if (log_type == LogType::COMMIT) {
        CommitLogRecord commit_record(INVALID_TXN_ID);
        commit_record.deserialize(log_data.data() + offset);
        // committed_txns_已经在analyze阶段收集，这里只是验证
        printf("  -> Found committed transaction: %lu\n",
               commit_record.log_tid_);
      }

      if (log_len == 0 || log_len > log_data.size()) {
        printf("Warning: Invalid log length %u at offset %d, stopping redo\n",
               log_len, offset);
        break;
      }
      offset += log_len;
    }

    printf("Found %zu committed transactions: ", committed_txns_.size());
    for (const auto &txn : committed_txns_) {
      printf("%lu ", txn);
    }
    printf("\n");

    // 第二遍扫描：重做已提交事务的数据操作
    printf("\n=== Second scan: Redoing operations of committed transactions "
           "===\n");
    offset = 0; // 重置offset开始第二遍扫描
    int redo_count = 0;
    log_record_count = 0;
    while (offset < log_data.size()) { // 使用log_data.size()而不是log_file_size
      LogType log_type = *reinterpret_cast<LogType *>(log_data.data() + offset +
                                                      OFFSET_LOG_TYPE);
      txn_id_t txn_id = *reinterpret_cast<txn_id_t *>(log_data.data() + offset +
                                                      OFFSET_LOG_TID);
      lsn_t lsn =
          *reinterpret_cast<lsn_t *>(log_data.data() + offset + OFFSET_LSN);

      log_record_count++;
      printf("Checking log record #%d: type=%d, txn_id=%lu, LSN=%u\n",
             log_record_count, (int)log_type, txn_id, lsn);

      if (committed_txns_.count(txn_id) > 0) {
        printf("  -> Transaction %lu is committed, needs redo\n", txn_id);
        switch (log_type) {
        case LogType::INSERT: {
          InsertLogRecord *insert_record = new InsertLogRecord();
          insert_record->deserialize(log_data.data() + offset);
          printf("  -> Redoing INSERT operation: table=%s, RID=(%d,%d)\n",
                 insert_record->table_name_.c_str(),
                 insert_record->rid_.page_no, insert_record->rid_.slot_no);
          redo_insert(insert_record);
          delete insert_record;
          redo_count++;
          printf("  -> INSERT redo completed\n");
          break;
        }
        case LogType::DELETE: {
          DeleteLogRecord *delete_record = new DeleteLogRecord();
          delete_record->deserialize(log_data.data() + offset);
          printf("  -> Redoing DELETE operation: table=%s, RID=(%d,%d)\n",
                 delete_record->table_name_.c_str(),
                 delete_record->rid_.page_no, delete_record->rid_.slot_no);
          redo_delete(delete_record);
          delete delete_record;
          redo_count++;
          printf("  -> DELETE redo completed\n");
          break;
        }
        case LogType::UPDATE: {
          UpdateLogRecord *update_record = new UpdateLogRecord();
          update_record->deserialize(log_data.data() + offset);
          printf("  -> Redoing UPDATE operation: table=%s, RID=(%d,%d)\n",
                 update_record->table_name_.c_str(),
                 update_record->rid_.page_no, update_record->rid_.slot_no);
          redo_update(update_record);
          delete update_record;
          redo_count++;
          printf("  -> UPDATE redo completed\n");
          break;
        }
        case LogType::CREATE_INDEX: {
           CreateIndexLogRecord *create_index_record = new CreateIndexLogRecord();
           create_index_record->deserialize(log_data.data() + offset);
           std::string col_names_str = "";
           for (size_t i = 0; i < create_index_record->col_names_.size(); ++i) {
             if (i > 0) col_names_str += ",";
             col_names_str += create_index_record->col_names_[i];
           }
           printf("  -> Redoing CREATE_INDEX operation: table=%s, columns=%s\n",
                  create_index_record->table_name_.c_str(),
                  col_names_str.c_str());
           // CREATE_INDEX在redo时需要重新创建索引
           is_need_redo_indexes_ = true;
           delete create_index_record;
           redo_count++;
           printf("  -> CREATE_INDEX redo completed\n");
           break;
         }
         case LogType::DROP_INDEX: {
           DropIndexLogRecord *drop_index_record = new DropIndexLogRecord();
           drop_index_record->deserialize(log_data.data() + offset);
           std::string col_names_str = "";
           for (size_t i = 0; i < drop_index_record->col_names_.size(); ++i) {
             if (i > 0) col_names_str += ",";
             col_names_str += drop_index_record->col_names_[i];
           }
           printf("  -> Redoing DROP_INDEX operation: table=%s, columns=%s\n",
                  drop_index_record->table_name_.c_str(),
                  col_names_str.c_str());
           // DROP_INDEX在redo时不需要特殊处理，因为索引会在最后统一重建
           delete drop_index_record;
           redo_count++;
           printf("  -> DROP_INDEX redo completed\n");
           break;
         }
        case LogType::BEGIN:
        case LogType::COMMIT:
        case LogType::ABORT:
        case LogType::STATIC_CHECKPOINT:
          printf("  -> Skipping log type %d (no redo needed)\n", (int)log_type);
          break;
        }
      } else {
        printf("  -> Transaction %lu not committed, skipping\n", txn_id);
      }

      uint32_t log_len = *reinterpret_cast<uint32_t *>(
          log_data.data() + offset + OFFSET_LOG_TOT_LEN);
      if (log_len == 0 || log_len > log_data.size()) {
        printf("Warning: Invalid log length %u at offset %d, stopping redo\n",
               log_len, offset);
        break;
      }
      offset += log_len;
    }

    printf("Redo phase completed. Redid %d operations\n", redo_count);

  } catch (const std::bad_alloc &e) {
    delete[] chunk_buffer;
    printf("Memory allocation failed during redo: %s\n", e.what());
    throw;
  } catch (const std::exception &e) {
    delete[] chunk_buffer;
    printf("Error during redo: %s\n", e.what());
    throw;
  }
}

/**
 * @description: Rollback incomplete transactions - Memory optimized version
 */
void RecoveryManager::undo() {
  // 读取日志文件
  uint32_t log_file_size =
      static_cast<uint32_t>(disk_manager_->get_file_size(LOG_FILE_NAME));
  if (log_file_size == 0) {
    printf("Log file does not exist or is empty, skipping undo phase.\n");
    return;
  }

  printf("Starting undo phase with %zu active transactions\n",
         active_txn_.size());

  // 打印活跃事务ID
  printf("Active transaction IDs: ");
  for (const auto &txn_id : active_txn_) {
    printf("%ld ", txn_id);
  }
  printf("\n");

  if (active_txn_.empty()) {
    printf("No active transactions to undo\n");
    return;
  }

  // 使用分块读取避免内存分配问题
  const int CHUNK_SIZE = 64 * 1024; // 64KB chunks
  char *chunk_buffer = new char[CHUNK_SIZE];
  std::vector<char> log_data;

  try {
    // 分块读取整个日志文件
    uint32_t bytes_read = 0;
    while (bytes_read < log_file_size) {
      uint32_t chunk_size = std::min(static_cast<uint32_t>(CHUNK_SIZE),
                                     log_file_size - bytes_read);
      disk_manager_->read_log(chunk_buffer, chunk_size, bytes_read);

      // 将数据追加到vector中
      log_data.insert(log_data.end(), chunk_buffer, chunk_buffer + chunk_size);
      bytes_read += chunk_size;
    }

    delete[] chunk_buffer;

    // 收集未完成事务的所有操作记录
    std::vector<LogRecord *> undo_records;

    uint32_t offset = 0;
    while (offset < log_file_size) {
      LogType log_type = *reinterpret_cast<LogType *>(log_data.data() + offset +
                                                      OFFSET_LOG_TYPE);
      txn_id_t txn_id = *reinterpret_cast<txn_id_t *>(log_data.data() + offset +
                                                      OFFSET_LOG_TID);

      // 打印所有日志记录的信息
      printf("Log record: txn_id=%ld, log_type=%d (%s)\n", txn_id,
             static_cast<int>(log_type),
             log_type == LogType::UPDATE   ? "UPDATE"
             : log_type == LogType::INSERT ? "INSERT"
             : log_type == LogType::DELETE ? "DELETE"
             : log_type == LogType::BEGIN  ? "BEGIN"
             : log_type == LogType::COMMIT ? "COMMIT"
             : log_type == LogType::ABORT  ? "ABORT"
                                           : "UNKNOWN");

      if (active_txn_.count(txn_id) > 0) {
        printf("Found operation for active txn %ld, log_type=%d (%s)\n", txn_id,
               static_cast<int>(log_type),
               log_type == LogType::UPDATE   ? "UPDATE"
               : log_type == LogType::INSERT ? "INSERT"
               : log_type == LogType::DELETE ? "DELETE"
               : log_type == LogType::BEGIN  ? "BEGIN"
               : log_type == LogType::COMMIT ? "COMMIT"
               : log_type == LogType::ABORT  ? "ABORT"
                                             : "UNKNOWN");
        switch (log_type) {
        case LogType::INSERT: {
          InsertLogRecord *insert_record = new InsertLogRecord();
          insert_record->deserialize(log_data.data() + offset);
          undo_records.push_back(insert_record);
          break;
        }
        case LogType::DELETE: {
          DeleteLogRecord *delete_record = new DeleteLogRecord();
          delete_record->deserialize(log_data.data() + offset);
          undo_records.push_back(delete_record);
          break;
        }
        case LogType::UPDATE: {
          UpdateLogRecord *update_record = new UpdateLogRecord();
          update_record->deserialize(log_data.data() + offset);
          undo_records.push_back(update_record);
          break;
        }
        case LogType::CREATE_INDEX: {
          CreateIndexLogRecord *create_index_record = new CreateIndexLogRecord();
          create_index_record->deserialize(log_data.data() + offset);
          undo_records.push_back(create_index_record);
          break;
        }
        case LogType::DROP_INDEX: {
          DropIndexLogRecord *drop_index_record = new DropIndexLogRecord();
          drop_index_record->deserialize(log_data.data() + offset);
          undo_records.push_back(drop_index_record);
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

      uint32_t log_len = *reinterpret_cast<uint32_t *>(
          log_data.data() + offset + OFFSET_LOG_TOT_LEN);
      if (log_len == 0 || log_len > log_file_size) {
        printf("Warning: Invalid log length %u at offset %d, stopping undo\n",
               log_len, offset);
        break;
      }
      offset += log_len;
    }

    printf("Found %zu operations to undo\n", undo_records.size());

    // 按LSN逆序回滚
    std::sort(undo_records.begin(), undo_records.end(),
              [](const LogRecord *a, const LogRecord *b) {
                return a->lsn_ > b->lsn_;
              });

    int undo_count = 0;
    for (LogRecord *record : undo_records) {
      switch (record->log_type_) {
      case LogType::INSERT: {
        InsertLogRecord *insert_record = static_cast<InsertLogRecord *>(record);
        undo_insert(insert_record);
        undo_count++;
        break;
      }
      case LogType::DELETE: {
        DeleteLogRecord *delete_record = static_cast<DeleteLogRecord *>(record);
        undo_delete(delete_record);
        undo_count++;
        break;
      }
      case LogType::UPDATE: {
        UpdateLogRecord *update_record = static_cast<UpdateLogRecord *>(record);
        undo_update(update_record);
        undo_count++;
        break;
      }
      case LogType::CREATE_INDEX: {
        CreateIndexLogRecord *create_index_record = static_cast<CreateIndexLogRecord *>(record);
        undo_create_index(create_index_record);
        undo_count++;
        break;
      }
      case LogType::DROP_INDEX: {
        DropIndexLogRecord *drop_index_record = static_cast<DropIndexLogRecord *>(record);
        undo_drop_index(drop_index_record);
        undo_count++;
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

    printf("Undo phase completed. Undid %d operations\n", undo_count);

  } catch (const std::bad_alloc &e) {
    delete[] chunk_buffer;
    printf("Memory allocation failed during undo: %s\n", e.what());
    throw;
  } catch (const std::exception &e) {
    delete[] chunk_buffer;
    printf("Error during undo: %s\n", e.what());
    throw;
  }
}

/**
 * @description: 基于静态检查点的故障恢复
 */
void RecoveryManager::recover_from_checkpoint() {
  printf("Starting checkpoint-based recovery...\n");

  // 获取最后一个检查点的LSN
  lsn_t checkpoint_lsn = get_last_checkpoint_lsn();

  if (checkpoint_lsn == INVALID_LSN) {
    printf("No checkpoint found, performing full recovery...\n");
    // 没有检查点，执行完整的恢复流程
    analyze();
    redo();
    undo();
  } else {
    printf("Found checkpoint at LSN %d, starting recovery from checkpoint...\n",
           checkpoint_lsn);
    // 从检查点开始恢复
    analyze_from_lsn(checkpoint_lsn);
    redo_from_lsn(checkpoint_lsn);
    undo();
  }

  // 只在需要时恢复索引
  if (is_need_redo_indexes_) {
    printf("Data modifications detected, rebuilding indexes...\n");
    redo_indexes();
  } else {
    printf("No data modifications detected, skipping index rebuild.\n");
  }

  printf("Checkpoint-based recovery completed.\n");
}

/**
 * @description: 获取最后一个检查点的LSN
 * @return {lsn_t} 最后一个检查点的LSN，如果没有找到则返回INVALID_LSN
 */
lsn_t RecoveryManager::get_last_checkpoint_lsn() {
  int log_file_size = disk_manager_->get_file_size(LOG_FILE_NAME);
  if (log_file_size <= 0) {
    return INVALID_LSN;
  }

  // 从后往前扫描日志文件，查找最后一个检查点
  const int CHUNK_SIZE = 64 * 1024;
  char *chunk_buffer = new char[CHUNK_SIZE];
  std::vector<char> log_data;

  try {
    // 读取整个日志文件
    uint32_t bytes_read = 0;
    while (bytes_read < log_file_size) {
      uint32_t chunk_size = std::min(static_cast<uint32_t>(CHUNK_SIZE),
                                     log_file_size - bytes_read);
      disk_manager_->read_log(chunk_buffer, chunk_size, bytes_read);
      log_data.insert(log_data.end(), chunk_buffer, chunk_buffer + chunk_size);
      bytes_read += chunk_size;
    }

    delete[] chunk_buffer;

    // 从后往前扫描查找最后一个检查点
    lsn_t last_checkpoint_lsn = INVALID_LSN;
    uint32_t offset = 0;

    while (offset < log_file_size) {
      LogType log_type = *reinterpret_cast<LogType *>(log_data.data() + offset +
                                                      OFFSET_LOG_TYPE);

      if (log_type == LogType::STATIC_CHECKPOINT) {
        StaticCheckpointLogRecord checkpoint_record;
        checkpoint_record.deserialize(log_data.data() + offset);
        last_checkpoint_lsn = checkpoint_record.lsn_;
        printf("Found checkpoint at LSN %d\n", last_checkpoint_lsn);
      }

      uint32_t log_len = *reinterpret_cast<uint32_t *>(
          log_data.data() + offset + OFFSET_LOG_TOT_LEN);
      if (log_len == 0 || log_len > log_file_size) {
        break;
      }
      offset += log_len;
    }

    return last_checkpoint_lsn;

  } catch (const std::exception &e) {
    delete[] chunk_buffer;
    printf("Error finding checkpoint: %s\n", e.what());
    return INVALID_LSN;
  }
}

/**
 * @description: 从指定LSN开始分析日志
 * @param {lsn_t} start_lsn 开始分析的LSN
 */
void RecoveryManager::analyze_from_lsn(lsn_t start_lsn) {
  // 清空之前的状态
  lsn_mapping_.clear();
  active_txn_.clear();
  committed_txns_.clear();

  int log_file_size = disk_manager_->get_file_size(LOG_FILE_NAME);
  if (log_file_size <= 0) {
    printf("Log file does not exist or is empty, skipping analysis phase.\n");
    return;
  }

  const int CHUNK_SIZE = 64 * 1024;
  char *chunk_buffer = new char[CHUNK_SIZE];
  std::vector<char> log_data;

  try {
    // 读取整个日志文件
    uint32_t bytes_read = 0;
    while (bytes_read < log_file_size) {
      uint32_t chunk_size = std::min(static_cast<uint32_t>(CHUNK_SIZE),
                                     log_file_size - bytes_read);
      disk_manager_->read_log(chunk_buffer, chunk_size, bytes_read);
      log_data.insert(log_data.end(), chunk_buffer, chunk_buffer + chunk_size);
      bytes_read += chunk_size;
    }

    delete[] chunk_buffer;

    // 从指定LSN开始分析
    uint32_t offset = 0;
    bool found_start = false;

    while (offset < log_file_size) {
      LogType log_type = *reinterpret_cast<LogType *>(log_data.data() + offset +
                                                      OFFSET_LOG_TYPE);
      lsn_t current_lsn =
          *reinterpret_cast<lsn_t *>(log_data.data() + offset + OFFSET_LSN);

      // 找到起始LSN后开始分析
      if (!found_start && current_lsn >= start_lsn) {
        found_start = true;
      }

      if (found_start) {
        switch (log_type) {
        case LogType::BEGIN: {
          BeginLogRecord begin_record(INVALID_TXN_ID);
          begin_record.deserialize(log_data.data() + offset);
          active_txn_.insert(begin_record.log_tid_);
          lsn_mapping_[begin_record.lsn_] = begin_record.log_tid_;
          break;
        }
        case LogType::COMMIT: {
          CommitLogRecord commit_record(INVALID_TXN_ID);
          commit_record.deserialize(log_data.data() + offset);
          active_txn_.erase(commit_record.log_tid_);
          committed_txns_.insert(commit_record.log_tid_);
          lsn_mapping_[commit_record.lsn_] = commit_record.log_tid_;
          break;
        }
        case LogType::ABORT: {
          AbortLogRecord abort_record(INVALID_TXN_ID);
          abort_record.deserialize(log_data.data() + offset);
          active_txn_.erase(abort_record.log_tid_);
          lsn_mapping_[abort_record.lsn_] = abort_record.log_tid_;
          break;
        }
        case LogType::INSERT: {
          InsertLogRecord insert_record;
          insert_record.deserialize(log_data.data() + offset);
          lsn_mapping_[insert_record.lsn_] = insert_record.log_tid_;
          break;
        }
        case LogType::DELETE: {
          DeleteLogRecord delete_record;
          delete_record.deserialize(log_data.data() + offset);
          lsn_mapping_[delete_record.lsn_] = delete_record.log_tid_;
          break;
        }
        case LogType::UPDATE: {
          UpdateLogRecord update_record;
          update_record.deserialize(log_data.data() + offset);
          lsn_mapping_[update_record.lsn_] = update_record.log_tid_;
          break;
        }
        case LogType::CREATE_INDEX: {
          CreateIndexLogRecord create_index_record;
          create_index_record.deserialize(log_data.data() + offset);
          lsn_mapping_[create_index_record.lsn_] = create_index_record.log_tid_;
          break;
        }
        case LogType::DROP_INDEX: {
          DropIndexLogRecord drop_index_record;
          drop_index_record.deserialize(log_data.data() + offset);
          lsn_mapping_[drop_index_record.lsn_] = drop_index_record.log_tid_;
          break;
        }
        case LogType::STATIC_CHECKPOINT: {
          StaticCheckpointLogRecord checkpoint_record;
          checkpoint_record.deserialize(log_data.data() + offset);
          // 静态检查点：清空所有恢复状态
          active_txn_.clear();
          lsn_mapping_.clear();
          dirty_page_table_.clear();
          lsn_mapping_[checkpoint_record.lsn_] = checkpoint_record.log_tid_;
          printf(
              "Static checkpoint found at LSN %d during checkpoint analysis\n",
              checkpoint_record.lsn_);
          break;
        }
        }
      }

      uint32_t log_len = *reinterpret_cast<uint32_t *>(
          log_data.data() + offset + OFFSET_LOG_TOT_LEN);
      if (log_len == 0 || log_len > log_file_size) {
        printf(
            "Warning: Invalid log length %u at offset %d, stopping analysis\n",
            log_len, offset);
        break;
      }
      offset += log_len;
    }

  } catch (const std::exception &e) {
    delete[] chunk_buffer;
    printf("Error during checkpoint analysis: %s\n", e.what());
    throw;
  }
}

/**
 * @description: 从指定LSN开始重做操作
 * @param {lsn_t} start_lsn 开始重做的LSN
 */
void RecoveryManager::redo_from_lsn(lsn_t start_lsn) {
  int log_file_size = disk_manager_->get_file_size(LOG_FILE_NAME);
  if (log_file_size <= 0) {
    printf("Log file does not exist or is empty, skipping redo phase.\n");
    return;
  }

  printf("Starting redo phase from LSN %d with log file size: %d bytes\n",
         start_lsn, log_file_size);

  const int CHUNK_SIZE = 64 * 1024;
  char *chunk_buffer = new char[CHUNK_SIZE];
  std::vector<char> log_data;

  try {
    // 读取整个日志文件
    uint32_t bytes_read = 0;
    while (bytes_read < log_file_size) {
      uint32_t chunk_size = std::min(static_cast<uint32_t>(CHUNK_SIZE),
                                     log_file_size - bytes_read);
      disk_manager_->read_log(chunk_buffer, chunk_size, bytes_read);
      log_data.insert(log_data.end(), chunk_buffer, chunk_buffer + chunk_size);
      bytes_read += chunk_size;
    }

    delete[] chunk_buffer;

    // 从指定LSN开始重做
    uint32_t offset = 0;
    bool found_start = false;
    int redo_count = 0;

    while (offset < log_file_size) {
      LogType log_type = *reinterpret_cast<LogType *>(log_data.data() + offset +
                                                      OFFSET_LOG_TYPE);
      lsn_t current_lsn =
          *reinterpret_cast<lsn_t *>(log_data.data() + offset + OFFSET_LSN);
      txn_id_t txn_id = *reinterpret_cast<txn_id_t *>(log_data.data() + offset +
                                                      OFFSET_LOG_TID);

      // 找到起始LSN后开始重做
      if (!found_start && current_lsn >= start_lsn) {
        found_start = true;
      }

      if (found_start && committed_txns_.count(txn_id) > 0) {
        printf("Processing log LSN=%d, type=%d, txn_id=%lu\n", current_lsn,
               (int)log_type, txn_id);

        switch (log_type) {
        case LogType::INSERT: {
          InsertLogRecord *insert_record = new InsertLogRecord();
          insert_record->deserialize(log_data.data() + offset);
          printf("  -> Redoing INSERT operation: table=%s, RID=(%d,%d)\n",
                 insert_record->table_name_.c_str(),
                 insert_record->rid_.page_no, insert_record->rid_.slot_no);
          redo_insert(insert_record);
          delete insert_record;
          redo_count++;
          break;
        }
        case LogType::DELETE: {
          DeleteLogRecord *delete_record = new DeleteLogRecord();
          delete_record->deserialize(log_data.data() + offset);
          printf("  -> Redoing DELETE operation: table=%s, RID=(%d,%d)\n",
                 delete_record->table_name_.c_str(),
                 delete_record->rid_.page_no, delete_record->rid_.slot_no);
          redo_delete(delete_record);
          delete delete_record;
          redo_count++;
          break;
        }
        case LogType::UPDATE: {
          UpdateLogRecord *update_record = new UpdateLogRecord();
          update_record->deserialize(log_data.data() + offset);
          printf("  -> Redoing UPDATE operation: table=%s, RID=(%d,%d)\n",
                 update_record->table_name_.c_str(),
                 update_record->rid_.page_no, update_record->rid_.slot_no);
          redo_update(update_record);
          delete update_record;
          redo_count++;
          break;
        }
        case LogType::CREATE_INDEX: {
          CreateIndexLogRecord *create_index_record = new CreateIndexLogRecord();
          create_index_record->deserialize(log_data.data() + offset);
          std::string col_names_str = "";
          for (size_t i = 0; i < create_index_record->col_names_.size(); ++i) {
            if (i > 0) col_names_str += ",";
            col_names_str += create_index_record->col_names_[i];
          }
          printf("  -> Redoing CREATE_INDEX operation: table=%s, columns=%s\n",
                 create_index_record->table_name_.c_str(),
                 col_names_str.c_str());
          // CREATE_INDEX在redo时需要重新创建索引
          is_need_redo_indexes_ = true;
          delete create_index_record;
          redo_count++;
          printf("  -> CREATE_INDEX redo completed\n");
          break;
        }
        case LogType::DROP_INDEX: {
          DropIndexLogRecord *drop_index_record = new DropIndexLogRecord();
          drop_index_record->deserialize(log_data.data() + offset);
          std::string col_names_str = "";
          for (size_t i = 0; i < drop_index_record->col_names_.size(); ++i) {
            if (i > 0) col_names_str += ",";
            col_names_str += drop_index_record->col_names_[i];
          }
          printf("  -> Redoing DROP_INDEX operation: table=%s, columns=%s\n",
                 drop_index_record->table_name_.c_str(),
                 col_names_str.c_str());
          // DROP_INDEX在redo时不需要特殊处理，因为索引会在最后统一重建
          delete drop_index_record;
          redo_count++;
          printf("  -> DROP_INDEX redo completed\n");
          break;
        }
        case LogType::BEGIN:
        case LogType::COMMIT:
        case LogType::ABORT:
        case LogType::STATIC_CHECKPOINT:
          printf("  -> Skipping log type %d (no redo needed)\n", (int)log_type);
          break;
        }
      }

      uint32_t log_len = *reinterpret_cast<uint32_t *>(
          log_data.data() + offset + OFFSET_LOG_TOT_LEN);
      if (log_len == 0 || log_len > log_file_size) {
        printf("Warning: Invalid log length %u at offset %d, stopping redo\n",
               log_len, offset);
        break;
      }
      offset += log_len;
    }

    printf("Redo phase from checkpoint completed. Redid %d operations\n",
           redo_count);

  } catch (const std::exception &e) {
    delete[] chunk_buffer;
    printf("Error during checkpoint redo: %s\n", e.what());
    throw;
  }
}

/**
 * @description: 重建所有表的索引
 */
void RecoveryManager::redo_indexes() {
  std::vector<std::string> col_names;
  auto *context = new Context(nullptr, nullptr, &transaction_);
  for (auto &[table_name, _] : sm_manager_->fhs_) {
    auto &table_meta = sm_manager_->db_.get_table(table_name);
    for (auto &index_meta : table_meta.indexes) {
      for (auto &col : index_meta.cols) {
        col_names.emplace_back(col.name);
      }
      // 生成正确的索引名称：表名 + "_" + 列名1 + "_" + 列名2 + ... + ".idx"
      std::string index_name =
          sm_manager_->get_ix_manager()->get_index_name(table_name, col_names);
      sm_manager_->redo_index(table_name, table_meta, col_names, index_name,
                              context);
      col_names.clear();
    }
  }
  delete context;
}

/**
 * @description: 撤销创建索引操作
 * @param {CreateIndexLogRecord*} log_record 创建索引日志记录
 */
void RecoveryManager::undo_create_index(CreateIndexLogRecord *log_record) {
  printf("Undoing CREATE_INDEX: table=%s\n", log_record->table_name_.c_str());
  
  try {
    // 撤销创建索引操作：删除索引
    if (sm_manager_->get_ix_manager()->exists(log_record->table_name_, log_record->col_names_)) {
      std::string index_name = sm_manager_->get_ix_manager()->get_index_name(log_record->table_name_, log_record->col_names_);
      
      // 检查索引是否在ihs_中打开，如果是则先关闭
      auto ihs_iter = sm_manager_->ihs_.find(index_name);
      if (ihs_iter != sm_manager_->ihs_.end()) {
        IxIndexHandle *index = ihs_iter->second.get();
        // 清除缓存
        for (int i = 0; i < index->get_pages_num(); i++) {
          PageId page_id = {index->get_fd(), i};
          while (buffer_pool_manager_->unpin_page(page_id, true));
          buffer_pool_manager_->delete_page(page_id);
        }
        sm_manager_->get_ix_manager()->close_index(index);
        sm_manager_->ihs_.erase(ihs_iter);
      }
      
      // 删除索引文件
      sm_manager_->get_ix_manager()->destroy_index(log_record->table_name_, log_record->col_names_);
      
      // 从表元数据中移除索引信息
      if (sm_manager_->db_.is_table(log_record->table_name_)) {
        TabMeta &tab = sm_manager_->db_.get_table(log_record->table_name_);
        auto index_iter = std::find_if(tab.indexes.begin(), tab.indexes.end(),
          [&](const IndexMeta& idx) {
            if (idx.cols.size() != log_record->col_names_.size()) return false;
            for (size_t i = 0; i < idx.cols.size(); i++) {
              if (idx.cols[i].name != log_record->col_names_[i]) return false;
            }
            return true;
          });
        if (index_iter != tab.indexes.end()) {
          tab.indexes.erase(index_iter);
        }
      }
      
      printf("Successfully undid CREATE_INDEX for table %s\n", log_record->table_name_.c_str());
    } else {
      printf("Index does not exist for table %s, no undo needed\n", log_record->table_name_.c_str());
    }
  } catch (const std::exception &e) {
    printf("Error undoing CREATE_INDEX for table %s: %s\n", 
           log_record->table_name_.c_str(), e.what());
  }
}

/**
 * @description: 撤销删除索引操作
 * @param {DropIndexLogRecord*} log_record 删除索引日志记录
 */
void RecoveryManager::undo_drop_index(DropIndexLogRecord *log_record) {
  printf("Undoing DROP_INDEX: table=%s\n", log_record->table_name_.c_str());
  
  try {
    // 撤销删除索引操作：重新创建索引
    // 检查表是否存在
    if (!sm_manager_->db_.is_table(log_record->table_name_)) {
      printf("Table %s does not exist, cannot undo DROP_INDEX\n", log_record->table_name_.c_str());
      return;
    }
    
    // 检查索引是否已经存在
    if (sm_manager_->get_ix_manager()->exists(log_record->table_name_, log_record->col_names_)) {
      printf("Index already exists for table %s, no undo needed\n", log_record->table_name_.c_str());
      return;
    }
    
    // 重新创建索引
    auto &table_meta = sm_manager_->db_.get_table(log_record->table_name_);
    std::vector<ColMeta> index_cols;
    for (const std::string &col_name : log_record->col_names_) {
      auto col_iter = const_cast<TabMeta&>(table_meta).get_col(col_name);
      index_cols.emplace_back(*col_iter);
    }
    
    // 将索引信息添加回表的元数据中
    IndexMeta index_meta;
    index_meta.tab_name = log_record->table_name_;
    index_meta.cols = index_cols;
    const_cast<TabMeta&>(table_meta).indexes.emplace_back(index_meta);
    
    auto *context = new Context(nullptr, nullptr, &transaction_);
    std::string index_name = sm_manager_->get_ix_manager()->get_index_name(log_record->table_name_, log_record->col_names_);
    sm_manager_->redo_index(log_record->table_name_, table_meta, log_record->col_names_, index_name, context);
    delete context;
    
    printf("Successfully undid DROP_INDEX for table %s\n", log_record->table_name_.c_str());
  } catch (const std::exception &e) {
    printf("Error undoing DROP_INDEX for table %s: %s\n", 
           log_record->table_name_.c_str(), e.what());
  }
}