#pragma once
#include "log_manager.h"
#include "../transaction/transaction_manager.h"
#include "../storage/buffer_pool_manager.h"
#include "../storage/disk_manager.h"
#include <fstream>
#include <chrono>
#include <thread>

enum class SystemState {
    NORMAL = 0,
    CHECKPOINT_IN_PROGRESS = 1
};

struct CheckpointInfo {
    lsn_t checkpoint_lsn;     // 检查点LSN
    off_t checkpoint_offset;  // 检查点在日志文件中的字节偏移位置
    off_t log_file_size;      // 创建检查点时的日志文件大小
};

class CheckpointManager {
private:
    TransactionManager* txn_manager_;
    LogManager* log_manager_;
    BufferPoolManager* buffer_manager_;
    DiskManager* disk_manager_;
    std::atomic<SystemState> system_state_{SystemState::NORMAL};
    
public:
    CheckpointManager(TransactionManager* txn_mgr, LogManager* log_mgr, 
                     BufferPoolManager* buffer_mgr, DiskManager* disk_mgr)
        : txn_manager_(txn_mgr), log_manager_(log_mgr), 
          buffer_manager_(buffer_mgr), disk_manager_(disk_mgr) {}
    
    /**
     * @brief 创建静态检查点
     */
    void CreateStaticCheckpoint() {
        std::cout << "Creating static checkpoint..." << std::endl;
        
        // 1. 停止接收新事务
        system_state_.store(SystemState::CHECKPOINT_IN_PROGRESS);
        
        // 2. 等待活跃事务回滚
        WaitForActiveTransactions();
        
        // 3. 刷新日志缓冲区到磁盘
        // log_manager_->flush_log_to_disk();
        
        // 4. 获取当前活跃事务列表
        auto active_txns = txn_manager_->GetActiveTransactionIds();
        
        // 5. 写入检查点记录
        CheckpointLogRecord checkpoint_record(active_txns);
        lsn_t checkpoint_lsn = log_manager_->add_log_to_buffer(&checkpoint_record);
        
        // 6. 再次刷新日志（确保检查点记录持久化）
        log_manager_->flush_log_to_disk();
        
        // 7. 刷新所有脏页到磁盘
        buffer_manager_->flush_all_pages();
        
        // 8. 更新重启文件
        UpdateRestartFile(checkpoint_lsn);
        
        // 9. 恢复正常运行
        system_state_.store(SystemState::NORMAL);
        
        std::cout << "Static checkpoint created successfully at LSN: " << checkpoint_lsn << std::endl;
    }
    
    bool IsCheckpointInProgress() const {
        return system_state_.load() == SystemState::CHECKPOINT_IN_PROGRESS;
    }
    
private:
    // void WaitForActiveTransactions() {//待完成
    //     // 简化实现：等待一小段时间让事务完成
    //     // 实际实现应该检查事务状态
    //     int max_wait_seconds = 1;
    //     int wait_interval_ms = 10;
    //     int total_waited = 0;
        
    //     while (total_waited < max_wait_seconds * 1000) {
    //         if (txn_manager_->GetActiveTransactionCount() == 0) {
    //             break;
    //         }
    //         std::this_thread::sleep_for(std::chrono::milliseconds(wait_interval_ms));
    //         total_waited += wait_interval_ms;
    //     }
        
    //     if (txn_manager_->GetActiveTransactionCount() > 0) {
    //         std::cout << "Warning: " << txn_manager_->GetActiveTransactionCount() 
    //                   << " transactions still active after waiting" << std::endl;
    //     }
    // }

    void WaitForActiveTransactions() {
        std::cout << "Stopping all active transactions for static checkpoint..." << std::endl;
        
        // 获取所有活跃事务
        auto active_txn_ids = txn_manager_->GetActiveTransactionIds();
        
        if (active_txn_ids.empty()) {
            std::cout << "No active transactions to stop." << std::endl;
            return;
        }
        
        // 强制终止所有活跃事务，防止当前事务对记录的最新修改对检查点造成干扰
        for (auto txn_id : active_txn_ids) {
            try {
                auto txn = txn_manager_->get_transaction(txn_id);
                if (txn != nullptr && txn->get_state() == TransactionState::DEFAULT) {
                    std::cout << "Force aborting transaction " << txn_id << std::endl;
                    txn_manager_->abort(txn, log_manager_);
                }
            } catch (const std::exception& e) {
                std::cerr << "Failed to abort transaction " << txn_id << ": " << e.what() << std::endl;
            }
        }
        
        std::cout << "All active transactions have been stopped." << std::endl;
    }

    void UpdateRestartFile(lsn_t checkpoint_lsn) {
        // 获取当前日志文件的大小和检查点位置
        CheckpointInfo checkpoint_info;
        checkpoint_info.checkpoint_lsn = checkpoint_lsn;
        
        // 获取当前日志缓冲区的写入位置作为检查点偏移
        checkpoint_info.checkpoint_offset = log_manager_->GetCurrentLogOffset();
        
        // 获取日志文件大小
        int fd = disk_manager_->open_file("db.log");
        if (fd != -1) {
            checkpoint_info.log_file_size = lseek(fd, 0, SEEK_END);
            disk_manager_->close_file(fd);
        } else {
            checkpoint_info.log_file_size = 0;
        }
        
        // 写入扩展的重启信息
        std::ofstream restart_file("restart.info", std::ios::binary);
        if (restart_file.is_open()) {
            restart_file.write(reinterpret_cast<const char*>(&checkpoint_info), sizeof(CheckpointInfo));
            restart_file.close();
            
            std::cout << "Updated restart file with checkpoint LSN: " << checkpoint_lsn 
                      << ", offset: " << checkpoint_info.checkpoint_offset 
                      << ", file size: " << checkpoint_info.log_file_size << std::endl;
        } else {
            throw std::runtime_error("Failed to update restart file");
        }
    }
};