/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include <cstring>
#include "log_manager.h"

/**
 * @description: 添加日志记录到日志缓冲区中，并返回日志记录号
 * @param {LogRecord*} log_record 要写入缓冲区的日志记录
 * @return {lsn_t} 返回该日志的日志记录号
 */
lsn_t LogManager::add_log_to_buffer(LogRecord* log_record) {
     // 争用互斥锁
    std::scoped_lock lock(latch_);
    if(log_buffer_.is_full(log_record->log_tot_len_)){//如果缓冲区已满
        latch_.unlock();
        flush_log_to_disk();
        latch_.lock();
    }
    // 分配一个日志记录号
    log_record->lsn_ = global_lsn_++;
    // 将日志记录添加到缓冲区中
    log_buffer_.append(log_record);
    // 设置脏标志
    is_dirty_ = true;
    return log_record->lsn_;

}

/**
 * @description: 把日志缓冲区的内容刷到磁盘中，由于目前只设置了一个缓冲区，因此需要阻塞其他日志操作
 */
void LogManager::flush_log_to_disk() {
    std::scoped_lock lock(latch_);
    
    // 如果缓冲区没有脏数据，直接返回
    if (!is_dirty_ || log_buffer_.offset_ == 0) {
        return;
    }
    
    // 关键：将缓冲区内容写入磁盘
    int log_fd = disk_manager_->open_file("db.log");
    if (log_fd == -1) {
        // 如果文件不存在，创建新的日志文件
        disk_manager_->create_file("db.log");
        log_fd = disk_manager_->open_file("db.log");
    }
    
    // 写入日志数据到文件末尾
    off_t current_pos = lseek(log_fd, 0, SEEK_END);
    if (current_pos == -1) {
        throw std::runtime_error("LogManager::flush_log_to_disk lseek error");
    }
    
    ssize_t bytes_written = write(log_fd, log_buffer_.buffer_, log_buffer_.offset_);
    if (bytes_written != log_buffer_.offset_) {
        throw std::runtime_error("LogManager::flush_log_to_disk write error");
    }
    
    // 强制刷新到磁盘
    if (fsync(log_fd) == -1) {
        throw std::runtime_error("LogManager::flush_log_to_disk fsync error");
    }
    
    // 更新持久化LSN
    persist_lsn_ = global_lsn_.load() - 1;
    
    // 清空缓冲区
    memset(log_buffer_.buffer_, 0, sizeof(log_buffer_.buffer_));
    log_buffer_.offset_ = 0;
    log_buffer_.file_offset_ = current_pos;
    is_dirty_ = false;
    
    disk_manager_->close_file(log_fd);
}
