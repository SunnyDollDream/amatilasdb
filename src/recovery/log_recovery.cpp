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
#include "common/config.h"
#include "common/common.h"
#include "system/sm_manager.h"
#include "storage/page.h"
#include "storage/buffer_pool_manager.h"
#include "record/rm_file_handle.h"
#include <queue>

/**
 * @description: 处理BEGIN类型日志记录
 */
void RecoveryManager::analyze_begin(int pos) {
    auto *log = new BeginLogRecord;
    log->deserialize(buffer_.buffer_ + buffer_.offset_);

    txn_id_t txn_id = log->log_tid_;
    lsn_t lsn = log->lsn_;

    active_txn_[txn_id] = lsn;
    lsn_mapping_.emplace(lsn, pos);

    buffer_.offset_ += log->log_tot_len_;
    delete log;
}

/**
 * @description: 处理COMMIT类型日志记录
 */
void RecoveryManager::analyze_commit(int pos) {
    auto *log = new CommitLogRecord;
    log->deserialize(buffer_.buffer_ + buffer_.offset_);

    txn_id_t txn_id = log->log_tid_;
    lsn_t lsn = log->lsn_;

    active_txn_.erase(txn_id);
    committed_txns_.insert(txn_id);
    lsn_mapping_.emplace(lsn, pos);

    buffer_.offset_ += log->log_tot_len_;
    delete log;
}

/**
 * @description: 处理ABORT类型日志记录
 */
void RecoveryManager::analyze_abort(int pos) {
    auto *log = new AbortLogRecord;
    log->deserialize(buffer_.buffer_ + buffer_.offset_);

    txn_id_t txn_id = log->log_tid_;
    lsn_t lsn = log->lsn_;

    active_txn_.erase(txn_id);
    lsn_mapping_.emplace(lsn, pos);

    buffer_.offset_ += log->log_tot_len_;
    delete log;
}

/**
 * @description: 处理INSERT类型日志记录
 */
void RecoveryManager::analyze_insert(int pos) {
    auto *log = new InsertLogRecord;
    log->deserialize(buffer_.buffer_ + buffer_.offset_);

    txn_id_t txn_id = log->log_tid_;
    lsn_t lsn = log->lsn_;
    active_txn_[txn_id] = lsn;
    lsn_mapping_.emplace(lsn, pos);

    std::string table_name = log->table_name_;
    auto fh = sm_manager_->fhs_.at(table_name).get();

    page_id_t page_id = log->rid_.page_no;
    try {
        fh->fetch_page_handle(page_id);
    } catch (RMDBError &e) {
        fh->create_new_page_handle();
    }

    auto page_handle = fh->fetch_page_handle(page_id);
    lsn_t page_lsn = page_handle.page->get_page_lsn();
    if (page_lsn < lsn) {
        dirty_page_table_.emplace_back(lsn);
        page_handle.page->set_page_lsn(lsn);
    }

    PageId page_id_obj = page_handle.page->get_page_id();
    buffer_pool_manager_->unpin_page(page_id_obj, true);
    buffer_pool_manager_->unpin_page(page_id_obj, true);

    buffer_.offset_ += log->log_tot_len_;
    delete log;
}

/**
 * @description: 处理DELETE类型日志记录
 */
void RecoveryManager::analyze_delete(int pos) {
    auto *log = new DeleteLogRecord;
    log->deserialize(buffer_.buffer_ + buffer_.offset_);

    txn_id_t txn_id = log->log_tid_;
    lsn_t lsn = log->lsn_;
    active_txn_[txn_id] = lsn;
    lsn_mapping_.emplace(lsn, pos);

    std::string table_name = log->table_name_;
    auto fh = sm_manager_->fhs_.at(table_name).get();

    page_id_t page_id = log->rid_.page_no;
    try {
        fh->fetch_page_handle(page_id);
    } catch (RMDBError &e) {
        fh->create_new_page_handle();
    }

    auto page_handle = fh->fetch_page_handle(page_id);
    lsn_t page_lsn = page_handle.page->get_page_lsn();
    if (page_lsn < lsn) {
        dirty_page_table_.emplace_back(lsn);
        page_handle.page->set_page_lsn(lsn);
    }

    PageId page_id_obj = page_handle.page->get_page_id();
    buffer_pool_manager_->unpin_page(page_id_obj, true);
    buffer_pool_manager_->unpin_page(page_id_obj, true);

    buffer_.offset_ += log->log_tot_len_;
    delete log;
}

/**
 * @description: 处理UPDATE类型日志记录
 */
void RecoveryManager::analyze_update(int pos) {
    auto *log = new UpdateLogRecord;
    log->deserialize(buffer_.buffer_ + buffer_.offset_);

    txn_id_t txn_id = log->log_tid_;
    lsn_t lsn = log->lsn_;
    active_txn_[txn_id] = lsn;
    lsn_mapping_.emplace(lsn, pos);

    std::string table_name = log->table_name_;
    auto fh = sm_manager_->fhs_.at(table_name).get();

    page_id_t page_id = log->rid_.page_no;
    try {
        fh->fetch_page_handle(page_id);
    } catch (RMDBError &e) {
        fh->create_new_page_handle();
    }

    auto page_handle = fh->fetch_page_handle(page_id);
    lsn_t page_lsn = page_handle.page->get_page_lsn();
    if (page_lsn < lsn) {
        dirty_page_table_.emplace_back(lsn);
        page_handle.page->set_page_lsn(lsn);
    }

    PageId page_id_obj = page_handle.page->get_page_id();
    buffer_pool_manager_->unpin_page(page_id_obj, true);
    buffer_pool_manager_->unpin_page(page_id_obj, true);

    buffer_.offset_ += log->log_tot_len_;
    delete log;
}

/**
 * @description: 处理STATIC_CHECKPOINT类型日志记录
 */
void RecoveryManager::analyze_static_checkpoint(int pos) {
    auto *log = new StaticCheckpointLogRecord;
    log->deserialize(buffer_.buffer_ + buffer_.offset_);
    
    // 记录检查点位置，用于调试
    lsn_t lsn = log->lsn_;
    lsn_mapping_.emplace(lsn, pos);
    
    // 更新日志管理器的检查点LSN
    log_manager_->set_checkpoint_lsn(lsn);
    
    // 输出调试信息
    printf("[DEBUG] Found static checkpoint at LSN %d, position %d\n", lsn, pos);
    
    buffer_.offset_ += log->log_tot_len_;
    delete log;
}

/**
 * @description: analyze阶段，需要获得脏页表（DPT）和未完成的事务列表（ATT）
 */
void RecoveryManager::analyze() {
    lsn_mapping_.clear();
    active_txn_.clear();
    committed_txns_.clear();
    dirty_page_table_.clear();

    buffer_.offset_ = 0;
    memset(buffer_.buffer_, 0, LOG_BUFFER_SIZE);

    // 首先扫描整个日志文件找到最后一个检查点
    int checkpoint_offset = -1;
    lsn_t last_checkpoint_lsn = INVALID_LSN;
    int scan_offset = 0;
    int n;
    
    printf("[DEBUG] Starting checkpoint scan...\n");
    
    // 第一遍扫描：找到最后一个检查点
    do {
        n = disk_manager_->read_log(buffer_.buffer_ + buffer_.offset_, LOG_BUFFER_SIZE - buffer_.offset_, scan_offset);
        
        while (buffer_.offset_ < n) {
            int pos = scan_offset + buffer_.offset_;
            LogType *type = reinterpret_cast<LogType *>(buffer_.buffer_ + buffer_.offset_ + OFFSET_LOG_TYPE);
            
            if (*type == STATIC_CHECKPOINT) {
                auto *log = new StaticCheckpointLogRecord;
                log->deserialize(buffer_.buffer_ + buffer_.offset_);
                checkpoint_offset = pos;
                last_checkpoint_lsn = log->lsn_;
                printf("[DEBUG] Found checkpoint at offset %d, LSN %d\n", checkpoint_offset, last_checkpoint_lsn);
                delete log;
            }
            
            // 移动到下一条日志记录
            // 读取日志记录的长度字段（位于OFFSET_LOG_TOT_LEN处）
            uint32_t log_len = *reinterpret_cast<const uint32_t *>(buffer_.buffer_ + buffer_.offset_ + OFFSET_LOG_TOT_LEN);
            buffer_.offset_ += log_len;
        }
        
        scan_offset += buffer_.offset_;
        buffer_.offset_ = 0;
        memset(buffer_.buffer_, 0, LOG_BUFFER_SIZE);
        
    } while (n > 0);
    
    // 确定开始分析的位置
    int start_offset = 0;
    if (checkpoint_offset != -1) {
        start_offset = checkpoint_offset;
        log_manager_->set_checkpoint_lsn(last_checkpoint_lsn);
        printf("[DEBUG] Starting recovery from checkpoint at offset %d, LSN %d\n", start_offset, last_checkpoint_lsn);
    } else {
        printf("[DEBUG] No checkpoint found, performing full recovery\n");
    }
    
    // 重置缓冲区
    buffer_.offset_ = 0;
    memset(buffer_.buffer_, 0, LOG_BUFFER_SIZE);
    
    // 第二遍扫描：从检查点（或开头）开始分析
    int offset = start_offset;
    
    do {
        n = disk_manager_->read_log(buffer_.buffer_ + buffer_.offset_, LOG_BUFFER_SIZE - buffer_.offset_, offset);

        while (buffer_.offset_ < n) {
            int pos = offset + buffer_.offset_;

            LogType *type = reinterpret_cast<LogType *>(buffer_.buffer_ + buffer_.offset_ + OFFSET_LOG_TYPE);

            switch (*type) {
                case BEGIN:
                    analyze_begin(pos);
                    break;
                case COMMIT:
                    analyze_commit(pos);
                    break;
                case ABORT:
                    analyze_abort(pos);
                    break;
                case INSERT:
                    analyze_insert(pos);
                    break;
                case DELETE:
                    analyze_delete(pos);
                    break;
                case UPDATE:
                    analyze_update(pos);
                    break;
                case STATIC_CHECKPOINT:
                    analyze_static_checkpoint(pos);
                    break;
                default:
                    break;
            }
        }

        offset += buffer_.offset_;
        buffer_.offset_ = 0;
        memset(buffer_.buffer_, 0, LOG_BUFFER_SIZE);

    } while (n > 0);
    
    printf("[DEBUG] Analysis complete. Last checkpoint LSN: %d\n", log_manager_->get_checkpoint_lsn());
}

/**
 * @description: 重做所有未落盘的操作
 */
void RecoveryManager::redo() {
    for (auto it = dirty_page_table_.begin(); it != dirty_page_table_.end(); ++it) {
        lsn_t lsn = *it;
        int pos = lsn_mapping_[lsn];
        disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, pos);

        LogType *type = reinterpret_cast<LogType *>(buffer_.buffer_ + OFFSET_LOG_TYPE);

        switch (*type) {
            case INSERT:
                redo_insert();
                break;
            case DELETE:
                redo_delete();
                break;
            case UPDATE:
                redo_update();
                break;
            default:
                break;
        }
    }
}

void RecoveryManager::redo_insert() {
    auto log = new InsertLogRecord;
    log->deserialize(buffer_.buffer_);

    std::string table_name = log->table_name_;
    auto fh = sm_manager_->fhs_.at(table_name).get();
    Rid rid = log->rid_;
    char *data = log->insert_value_.data;
    fh->insert_record(rid, data);

    delete log;
}

void RecoveryManager::redo_delete() {
    auto log = new DeleteLogRecord;
    log->deserialize(buffer_.buffer_);

    std::string table_name = log->table_name_;
    auto fh = sm_manager_->fhs_.at(table_name).get();
    Rid rid = log->rid_;
    fh->delete_record(rid, nullptr);

    delete log;
}

void RecoveryManager::redo_update() {
    auto log = new UpdateLogRecord;
    log->deserialize(buffer_.buffer_);

    std::string table_name = log->table_name_;
    auto fh = sm_manager_->fhs_.at(table_name).get();
    Rid rid = log->rid_;
    char *data = log->new_value_.data;
    fh->update_record(rid, data, nullptr);

    delete log;
}

/**
 * @description: 回滚未完成的事务
 */
void RecoveryManager::undo() {
    std::priority_queue<lsn_t> pq;

    for (auto it = active_txn_.begin(); it != active_txn_.end(); ++it) {
        lsn_t lsn = it->second;
        pq.emplace(lsn);
    }

    lsn_t lsn;
    while (!pq.empty()) {
        lsn = pq.top();
        pq.pop();

        int pos = lsn_mapping_[lsn];
        disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, pos);

        LogType *type = reinterpret_cast<LogType *>(buffer_.buffer_ + OFFSET_LOG_TYPE);

        switch (*type) {
            case BEGIN:
                lsn = undo_begin();
                break;
            case COMMIT:
                lsn = undo_commit();
                break;
            case ABORT:
                lsn = undo_abort();
                break;
            case INSERT:
                lsn = undo_insert(pq);
                break;
            case DELETE:
                lsn = undo_delete(pq);
                break;
            case UPDATE:
                lsn = undo_update(pq);
                break;
            default:
                break;
        }
    }
}

lsn_t RecoveryManager::undo_begin() {
    auto log = new BeginLogRecord;
    log->deserialize(buffer_.buffer_);
    lsn_t prev_lsn = log->prev_lsn_;
    delete log;
    return prev_lsn;
}

lsn_t RecoveryManager::undo_commit() {
    auto log = new CommitLogRecord;
    log->deserialize(buffer_.buffer_);
    lsn_t prev_lsn = log->prev_lsn_;
    delete log;
    return prev_lsn;
}

lsn_t RecoveryManager::undo_abort() {
    auto log = new AbortLogRecord;
    log->deserialize(buffer_.buffer_);
    lsn_t prev_lsn = log->prev_lsn_;
    delete log;
    return prev_lsn;
}

lsn_t RecoveryManager::undo_insert(std::priority_queue<lsn_t> &pq) {
    auto log = new InsertLogRecord;
    log->deserialize(buffer_.buffer_);

    std::string table_name = log->table_name_;
    auto fh = sm_manager_->fhs_.at(table_name).get();
    Rid rid = log->rid_;
    fh->delete_record(rid, nullptr);

    lsn_t prev_lsn = log->prev_lsn_;
    if (prev_lsn != INVALID_LSN) {
        pq.emplace(prev_lsn);
    }

    delete log;
    return prev_lsn;
}

lsn_t RecoveryManager::undo_delete(std::priority_queue<lsn_t> &pq) {
    auto log = new DeleteLogRecord;
    log->deserialize(buffer_.buffer_);

    std::string table_name = log->table_name_;
    auto fh = sm_manager_->fhs_.at(table_name).get();
    Rid rid = log->rid_;
    char *data = log->delete_value_.data;
    fh->insert_record(rid, data);

    lsn_t prev_lsn = log->prev_lsn_;
    if (prev_lsn != INVALID_LSN) {
        pq.emplace(prev_lsn);
    }

    delete log;
    return prev_lsn;
}

lsn_t RecoveryManager::undo_update(std::priority_queue<lsn_t> &pq) {
    auto log = new UpdateLogRecord;
    log->deserialize(buffer_.buffer_);

    std::string table_name = log->table_name_;
    auto fh = sm_manager_->fhs_.at(table_name).get();
    Rid rid = log->rid_;
    char *data = log->old_value_.data;
    fh->update_record(rid, data, nullptr);

    lsn_t prev_lsn = log->prev_lsn_;
    if (prev_lsn != INVALID_LSN) {
        pq.emplace(prev_lsn);
    }

    delete log;
    return prev_lsn;
}

/**
 * @description: 重做每个表的索引
 */
void RecoveryManager::redo_indexes() {
    std::vector<std::string> col_names;
    auto *context = new Context(nullptr, nullptr, &transaction_);
    for (auto &[table_name, _]: sm_manager_->fhs_) {
        auto &table_meta = sm_manager_->db_.get_table(table_name);
        for (auto &index_meta: table_meta.indexes) {
            for (auto &col: index_meta.cols) {
                col_names.emplace_back(col.name);
            }
            std::string index_name = table_name;
            for (auto &col: index_meta.cols) {
                index_name += "_" + col.name;
            }
            sm_manager_->redo_index(table_name, table_meta, col_names, index_name, context);
            col_names.clear();
        }
    }
    delete context;
}