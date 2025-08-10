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

#include <map>
#include <unordered_map>
#include "../common/config.h"
#include "log_manager.h"
#include "../storage/disk_manager.h"
#include "../system/sm_manager.h"

class RedoLogsInPage {
public:
    RedoLogsInPage() { table_file_ = nullptr; }
    RmFileHandle* table_file_;
    std::vector<lsn_t> redo_logs_;   // 在该page上需要redo的操作的lsn
};

class RecoveryManager {
public:
    RecoveryManager(DiskManager* disk_manager, BufferPoolManager* buffer_pool_manager, SmManager* sm_manager) {
        disk_manager_ = disk_manager;
        buffer_pool_manager_ = buffer_pool_manager;
        sm_manager_ = sm_manager;
    }

    void analyze();
    void redo();
    void undo();
    void recovery_complete();
private:
    // REDO操作的具体实现
    void redo_insert(InsertLogRecord* log_record);
    void redo_delete(DeleteLogRecord* log_record);
    void redo_update(UpdateLogRecord* log_record);
    
    // UNDO操作的具体实现
    void undo_insert(InsertLogRecord* log_record);
    void undo_delete(DeleteLogRecord* log_record);
    void undo_update(UpdateLogRecord* log_record);

    //清理
    void reset_recovery_manager();
    void cleanup_recovery_state();

    lsn_t GetLastCheckpointLSN();
    LogBuffer buffer_;                                              // 读入日志
    DiskManager* disk_manager_;                                     // 用来读写文件
    BufferPoolManager* buffer_pool_manager_;                        // 对页面进行读写
    SmManager* sm_manager_;                                         // 访问数据库元数据
    // ANALYZE阶段的结果数据结构
    std::unordered_map<txn_id_t, lsn_t> active_txns_;              // 活跃（未提交）事务及其最后LSN
    std::unordered_set<txn_id_t> committed_txns_;                  // 已提交事务列表
    std::vector<std::unique_ptr<LogRecord>> pending_redo_logs_;    // 待处理的数据操作日志
    txn_id_t last_txn_id;
    off_t checkpoint_offset_ = -1;
};