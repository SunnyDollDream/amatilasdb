/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL
v2. You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#pragma once

#include "log_manager.h"
#include "storage/disk_manager.h"
#include "system/sm_manager.h"
#include "record/rm_scan.h"
#include "transaction/transaction_manager.h"
#include <set>
#include <unordered_map>
#include <queue>

class RedoLogsInPage {
public:
    RedoLogsInPage() { table_file_ = nullptr; }

    RmFileHandle *table_file_;
    std::vector<lsn_t> redo_logs_; // 在该page上需要redo的操作的lsn
};

class RecoveryManager {
public:
    RecoveryManager(DiskManager *disk_manager,
                    BufferPoolManager *buffer_pool_manager, SmManager *sm_manager,
                    LogManager *log_manager, TransactionManager *transaction_manager)
            : disk_manager_(disk_manager), buffer_pool_manager_(buffer_pool_manager),
              sm_manager_(sm_manager), log_manager_(log_manager),
              transaction_manager_(transaction_manager), transaction_(666) {
    }

    void analyze();

    void redo();

    void undo();

private:
    LogBuffer buffer_;                       // 读入日志
    DiskManager *disk_manager_;              // 用来读写文件
    BufferPoolManager *buffer_pool_manager_; // 对页面进行读写
    SmManager *sm_manager_;                  // 访问数据库元数据
    LogManager *log_manager_;                // 日志管理器
    TransactionManager *transaction_manager_; // 事务管理器

    /** Maintain active transactions and its corresponding latest lsn. */
    std::unordered_map<txn_id_t, lsn_t> active_txn_;
    /** Mapping the log sequence number to log file offset for undos. */
    std::unordered_map<lsn_t, int> lsn_mapping_;
    /** DPT for redo. */
    std::deque<lsn_t> dirty_page_table_;
    std::set<txn_id_t> committed_txns_;               // 已提交事务集合

    Transaction transaction_;                  // 用于索引重建的事务对象

    // 重建所有表的索引
    void redo_indexes();

    // analyze阶段辅助函数
    void analyze_begin(int pos);

    void analyze_commit(int pos);

    void analyze_abort(int pos);

    void analyze_insert(int pos);

    void analyze_delete(int pos);

    void analyze_update(int pos);

    void analyze_static_checkpoint(int pos);

    // redo阶段辅助函数
    void redo_insert();

    void redo_delete();

    void redo_update();

    // undo阶段辅助函数
    lsn_t undo_begin();

    lsn_t undo_commit();

    lsn_t undo_abort();

    lsn_t undo_insert(std::priority_queue<lsn_t> &pq);

    lsn_t undo_delete(std::priority_queue<lsn_t> &pq);

    lsn_t undo_update(std::priority_queue<lsn_t> &pq);
};