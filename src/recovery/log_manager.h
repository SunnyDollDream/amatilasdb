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

#include <memory>
#include <mutex>
#include <vector>
#include <iostream>
#include "log_defs.h"
#include "../common/config.h"
#include "../record/rm_defs.h"
// #include "checkpoint_manager.h"

/* 日志记录对应操作的类型 */
enum LogType: int {
    UPDATE = 0,
    INSERT,
    DELETE,
    begin,
    commit,
    ABORT,
    CHECKPOINT = 6
};
static std::string LogTypeStr[] = {
    "UPDATE",
    "INSERT",
    "DELETE",
    "BEGIN",
    "COMMIT",
    "ABORT"
};

class LogRecord {
public:
    LogType log_type_;         /* 日志对应操作的类型 */
    lsn_t lsn_;                /* 当前日志的lsn */
    uint32_t log_tot_len_;     /* 整个日志记录的长度 */
    txn_id_t log_tid_;         /* 创建当前日志的事务ID */
    lsn_t prev_lsn_;           /* 事务创建的前一条日志记录的lsn，用于undo */

    // 把日志记录序列化到dest中
    virtual void serialize (char* dest) const {//const
        memcpy(dest + OFFSET_LOG_TYPE, &log_type_, sizeof(LogType));
        memcpy(dest + OFFSET_LSN, &lsn_, sizeof(lsn_t));
        memcpy(dest + OFFSET_LOG_TOT_LEN, &log_tot_len_, sizeof(uint32_t));
        memcpy(dest + OFFSET_LOG_TID, &log_tid_, sizeof(txn_id_t));
        memcpy(dest + OFFSET_PREV_LSN, &prev_lsn_, sizeof(lsn_t));
    }
    // 从src中反序列化出一条日志记录
    virtual void deserialize(const char* src) {
        log_type_ = *reinterpret_cast<const LogType*>(src);
        lsn_ = *reinterpret_cast<const lsn_t*>(src + OFFSET_LSN);
        log_tot_len_ = *reinterpret_cast<const uint32_t*>(src + OFFSET_LOG_TOT_LEN);
        log_tid_ = *reinterpret_cast<const txn_id_t*>(src + OFFSET_LOG_TID);
        prev_lsn_ = *reinterpret_cast<const lsn_t*>(src + OFFSET_PREV_LSN);
    }
    // used for debug
    virtual void format_print() {
        std::cout << "log type in father_function: " << LogTypeStr[log_type_] << "\n";
        printf("Print Log Record:\n");
        printf("log_type_: %s\n", LogTypeStr[log_type_].c_str());
        printf("lsn: %d\n", lsn_);
        printf("log_tot_len: %d\n", log_tot_len_);
        printf("log_tid: %ld\n", log_tid_);
        printf("prev_lsn: %d\n", prev_lsn_);
    }
};

class BeginLogRecord: public LogRecord {
public:
    BeginLogRecord() {
        log_type_ = LogType::begin;
        lsn_ = INVALID_LSN;
        log_tot_len_ = LOG_HEADER_SIZE;
        log_tid_ = INVALID_TXN_ID;
        prev_lsn_ = INVALID_LSN;
    }
    BeginLogRecord(txn_id_t txn_id) : BeginLogRecord() {
        log_tid_ = txn_id;
    }
    // 序列化Begin日志记录到dest中
    void serialize(char* dest) const override {//const
        LogRecord::serialize(dest);
    }
    // 从src中反序列化出一条Begin日志记录
    void deserialize(const char* src) override {
        LogRecord::deserialize(src);   
    }
    virtual void format_print() override {
        std::cout << "log type in son_function: " << LogTypeStr[log_type_] << "\n";
        LogRecord::format_print();
    }
};

/**
 * TODO: commit操作的日志记录
*/
class CommitLogRecord: public LogRecord {
public:
    CommitLogRecord() {
        log_type_ = LogType::commit;
        lsn_ = INVALID_LSN;
        log_tot_len_ = LOG_HEADER_SIZE;
        log_tid_ = INVALID_TXN_ID;
        prev_lsn_ = INVALID_LSN;
    }
    
    CommitLogRecord(txn_id_t txn_id) : CommitLogRecord() {
        log_tid_ = txn_id;
    }
    
    // 序列化Commit日志记录到dest中
    void serialize(char* dest) const override {//const
        LogRecord::serialize(dest);
    }
    
    // 从src中反序列化出一条Commit日志记录
    void deserialize(const char* src) override {
        LogRecord::deserialize(src);   
    }
    
    void format_print() override {
        printf("commit record\n");
        LogRecord::format_print();
    }
};

/**
 * TODO: abort操作的日志记录
*/
class AbortLogRecord: public LogRecord {
public:
    AbortLogRecord() {
        log_type_ = LogType::ABORT;
        lsn_ = INVALID_LSN;
        log_tot_len_ = LOG_HEADER_SIZE;
        log_tid_ = INVALID_TXN_ID;
        prev_lsn_ = INVALID_LSN;
    }
    
    AbortLogRecord(txn_id_t txn_id) : AbortLogRecord() {
        log_tid_ = txn_id;
    }
    
    // 序列化Abort日志记录到dest中
    void serialize(char* dest) const override {//const
        LogRecord::serialize(dest);
    }
    
    // 从src中反序列化出一条Abort日志记录
    void deserialize(const char* src) override {
        LogRecord::deserialize(src);   
    }
    
    void format_print() override {
        printf("abort record\n");
        LogRecord::format_print();
    }
};

class InsertLogRecord: public LogRecord {
public:
    InsertLogRecord() {
        log_type_ = LogType::INSERT;
        lsn_ = INVALID_LSN;
        log_tot_len_ = LOG_HEADER_SIZE;
        log_tid_ = INVALID_TXN_ID;
        prev_lsn_ = INVALID_LSN;
        table_name_ = nullptr;
    }
    InsertLogRecord(txn_id_t txn_id, RmRecord& insert_value, Rid& rid, std::string table_name) 
        : InsertLogRecord() {
        log_tid_ = txn_id;
        insert_value_ = insert_value;
        rid_ = rid;
        log_tot_len_ += sizeof(int);
        log_tot_len_ += insert_value_.size;
        log_tot_len_ += sizeof(Rid);
        table_name_size_ = table_name.length();
        table_name_ = new char[table_name_size_];
        memcpy(table_name_, table_name.c_str(), table_name_size_);
        log_tot_len_ += sizeof(size_t) + table_name_size_;
    }

    // 把insert日志记录序列化到dest中
    void serialize(char* dest) const override {//const
        LogRecord::serialize(dest);
        int offset = OFFSET_LOG_DATA;
        memcpy(dest + offset, &insert_value_.size, sizeof(int));
        offset += sizeof(int);
        memcpy(dest + offset, insert_value_.data, insert_value_.size);
        offset += insert_value_.size;
        memcpy(dest + offset, &rid_, sizeof(Rid));
        offset += sizeof(Rid);
        memcpy(dest + offset, &table_name_size_, sizeof(size_t));
        offset += sizeof(size_t);
        memcpy(dest + offset, table_name_, table_name_size_);
    }
    // 从src中反序列化出一条Insert日志记录
    void deserialize(const char* src) override {
        LogRecord::deserialize(src);  
        insert_value_.Deserialize(src + OFFSET_LOG_DATA);
        int offset = OFFSET_LOG_DATA + insert_value_.size + sizeof(int);
        rid_ = *reinterpret_cast<const Rid*>(src + offset);
        offset += sizeof(Rid);
        table_name_size_ = *reinterpret_cast<const size_t*>(src + offset);
        offset += sizeof(size_t);
        table_name_ = new char[table_name_size_];
        memcpy(table_name_, src + offset, table_name_size_);
    }
    void format_print() override {
        printf("insert record\n");
        LogRecord::format_print();
        printf("insert_value: %s\n", insert_value_.data);
        printf("insert rid: %d, %d\n", rid_.page_no, rid_.slot_no);
        printf("table name: %s\n", table_name_);
    }

    RmRecord insert_value_;     // 插入的记录
    Rid rid_;                   // 记录插入的位置
    char* table_name_;          // 插入记录的表名称
    size_t table_name_size_;    // 表名称的大小
};

/**
 * TODO: delete操作的日志记录
*/
class DeleteLogRecord: public LogRecord {
public:
    DeleteLogRecord() {
        log_type_ = LogType::DELETE;
        lsn_ = INVALID_LSN;
        log_tot_len_ = LOG_HEADER_SIZE;
        log_tid_ = INVALID_TXN_ID;
        prev_lsn_ = INVALID_LSN;
        table_name_ = nullptr;
    }
    
    DeleteLogRecord(txn_id_t txn_id, RmRecord& delete_value, Rid& rid, std::string table_name) 
        : DeleteLogRecord() {
        log_tid_ = txn_id;
        delete_value_ = delete_value;
        rid_ = rid;
        log_tot_len_ += sizeof(int);
        log_tot_len_ += delete_value_.size;
        log_tot_len_ += sizeof(Rid);
        table_name_size_ = table_name.length();
        table_name_ = new char[table_name_size_];
        memcpy(table_name_, table_name.c_str(), table_name_size_);
        log_tot_len_ += sizeof(size_t) + table_name_size_;
    }

    ~DeleteLogRecord() {
        if (table_name_ != nullptr) {
            delete[] table_name_;
            table_name_ = nullptr;
        }
    }

    // 把delete日志记录序列化到dest中
    void serialize(char* dest) const override {//const
        LogRecord::serialize(dest);
        int offset = OFFSET_LOG_DATA;
        memcpy(dest + offset, &delete_value_.size, sizeof(int));
        offset += sizeof(int);
        memcpy(dest + offset, delete_value_.data, delete_value_.size);
        offset += delete_value_.size;
        memcpy(dest + offset, &rid_, sizeof(Rid));
        offset += sizeof(Rid);
        memcpy(dest + offset, &table_name_size_, sizeof(size_t));
        offset += sizeof(size_t);
        memcpy(dest + offset, table_name_, table_name_size_);
    }
    
    // 从src中反序列化出一条Delete日志记录
    void deserialize(const char* src) override {
        LogRecord::deserialize(src);  
        delete_value_.Deserialize(src + OFFSET_LOG_DATA);
        int offset = OFFSET_LOG_DATA + delete_value_.size + sizeof(int);
        rid_ = *reinterpret_cast<const Rid*>(src + offset);
        offset += sizeof(Rid);
        table_name_size_ = *reinterpret_cast<const size_t*>(src + offset);
        offset += sizeof(size_t);
        table_name_ = new char[table_name_size_];
        memcpy(table_name_, src + offset, table_name_size_);
    }
    
    void format_print() override {
        printf("delete record\n");
        LogRecord::format_print();
        printf("delete_value: %s\n", delete_value_.data);
        printf("delete rid: %d, %d\n", rid_.page_no, rid_.slot_no);
        printf("table name: %s\n", table_name_);
    }

    RmRecord delete_value_;     // 删除的记录内容（用于回滚）
    Rid rid_;                   // 删除记录的位置
    char* table_name_;          // 删除记录的表名称
    size_t table_name_size_;    // 表名称的大小
};

/**
 * TODO: update操作的日志记录
*/
class UpdateLogRecord: public LogRecord {
public:
    UpdateLogRecord() {
        log_type_ = LogType::UPDATE;
        lsn_ = INVALID_LSN;
        log_tot_len_ = LOG_HEADER_SIZE;
        log_tid_ = INVALID_TXN_ID;
        prev_lsn_ = INVALID_LSN;
        table_name_ = nullptr;
    }
    
    UpdateLogRecord(txn_id_t txn_id, RmRecord& old_value, RmRecord& new_value, Rid& rid, std::string table_name) 
        : UpdateLogRecord() {
        log_tid_ = txn_id;
        old_value_ = old_value;
        new_value_ = new_value;
        rid_ = rid;
        
        // 计算总长度
        log_tot_len_ += sizeof(int) * 2;  // 两个记录的size字段
        log_tot_len_ += old_value_.size;
        log_tot_len_ += new_value_.size;
        log_tot_len_ += sizeof(Rid);
        
        table_name_size_ = table_name.length();
        table_name_ = new char[table_name_size_];
        memcpy(table_name_, table_name.c_str(), table_name_size_);
        log_tot_len_ += sizeof(size_t) + table_name_size_;
    }

    ~UpdateLogRecord() {
        if (table_name_ != nullptr) {
            delete[] table_name_;
            table_name_ = nullptr;
        }
    }

    // 把update日志记录序列化到dest中
    void serialize(char* dest) const override {//const
        LogRecord::serialize(dest);
        int offset = OFFSET_LOG_DATA;
        
        // 序列化旧值
        memcpy(dest + offset, &old_value_.size, sizeof(int));
        offset += sizeof(int);
        memcpy(dest + offset, old_value_.data, old_value_.size);
        offset += old_value_.size;
        
        // 序列化新值
        memcpy(dest + offset, &new_value_.size, sizeof(int));
        offset += sizeof(int);
        memcpy(dest + offset, new_value_.data, new_value_.size);
        offset += new_value_.size;
        
        // 序列化rid
        memcpy(dest + offset, &rid_, sizeof(Rid));
        offset += sizeof(Rid);
        
        // 序列化表名
        memcpy(dest + offset, &table_name_size_, sizeof(size_t));
        offset += sizeof(size_t);
        memcpy(dest + offset, table_name_, table_name_size_);
    }
    
    // 从src中反序列化出一条Update日志记录
    void deserialize(const char* src) override {
        LogRecord::deserialize(src);  
        int offset = OFFSET_LOG_DATA;
        
        // 反序列化旧值
        old_value_.Deserialize(src + offset);
        offset += old_value_.size + sizeof(int);
        
        // 反序列化新值
        new_value_.Deserialize(src + offset);
        offset += new_value_.size + sizeof(int);
        
        // 反序列化rid
        rid_ = *reinterpret_cast<const Rid*>(src + offset);
        offset += sizeof(Rid);
        
        // 反序列化表名
        table_name_size_ = *reinterpret_cast<const size_t*>(src + offset);
        offset += sizeof(size_t);
        table_name_ = new char[table_name_size_];
        memcpy(table_name_, src + offset, table_name_size_);
    }
    
    void format_print() override {
        printf("update record\n");
        LogRecord::format_print();
        printf("old_value: %s\n", old_value_.data);
        printf("new_value: %s\n", new_value_.data);
        printf("update rid: %d, %d\n", rid_.page_no, rid_.slot_no);
        printf("table name: %s\n", table_name_);
    }

    RmRecord old_value_;        // 更新前的记录内容（用于回滚）
    RmRecord new_value_;        // 更新后的记录内容
    Rid rid_;                   // 更新记录的位置
    char* table_name_;          // 更新记录的表名称
    size_t table_name_size_;    // 表名称的大小
};


/**
 * @brief 检查点日志记录
 */
class CheckpointLogRecord : public LogRecord {
public:
    std::vector<txn_id_t> active_txns_;  // 检查点时的活跃事务
    size_t len;
    CheckpointLogRecord(){
        log_type_ = LogType::CHECKPOINT;
        lsn_ = INVALID_LSN;
        log_tot_len_ = LOG_HEADER_SIZE;
        log_tid_ = INVALID_TXN_ID;
        prev_lsn_ = INVALID_LSN;
    }
    CheckpointLogRecord(std::vector<txn_id_t> active_txns) : CheckpointLogRecord() {
        len = active_txns.size();
        active_txns_ = std::move(active_txns);
        log_tot_len_ += sizeof(size_t) + sizeof(txn_id_t) * active_txns_.size();
    }

    void serialize(char* dest) const override {
        LogRecord::serialize(dest);
        int offset = OFFSET_LOG_DATA;

        memcpy(dest + offset, &len, sizeof(size_t));
        offset += sizeof(size_t);

        for (auto txn_id : active_txns_) {
            memcpy(dest + offset, &txn_id, sizeof(txn_id_t));
            offset += sizeof(txn_id_t);
        }
    }
    
    void deserialize(const char* src) override {
        LogRecord::deserialize(src);
        int offset = OFFSET_LOG_DATA;
        len = *reinterpret_cast<const size_t*>(src + offset);
        offset += sizeof(size_t);
        
        for (size_t i = 0; i < len; ++i) {
            txn_id_t txn_id = *reinterpret_cast<const txn_id_t*>(src + offset);
            active_txns_.push_back(txn_id);
            offset += sizeof(txn_id_t);
        }
    }
    
    void format_print() override {
        std::cout << "checkpoint record with " << active_txns_.size() 
                  << " active transactions: [";
        for (size_t i = 0; i < active_txns_.size(); ++i) {
            std::cout << active_txns_[i];
            if (i < active_txns_.size() - 1) std::cout << ", ";
        }
        std::cout << "]" << std::endl;
        LogRecord::format_print();
    }
};

/* 日志缓冲区，只有一个buffer，因此需要阻塞地去把日志写入缓冲区中 */

class LogBuffer {
public:
    LogBuffer() { 
        offset_ = 0; 
        file_offset_ = 0;
        read_offset_ = 0;
        memset(buffer_, 0, sizeof(buffer_));
    }

    bool is_full(int append_size) {
        if(offset_ + append_size > LOG_BUFFER_SIZE)
            return true;
        return false;
    }
    void append(LogRecord* log_record) {
        log_record->serialize(buffer_ + offset_);
        offset_ += log_record->log_tot_len_;
    }
    void load_from_checkpoint(DiskManager* disk_manager, lsn_t checkpoint_lsn, off_t checkpoint_offset = -1) {
        int fd = disk_manager->open_file("db.log");
        if (fd == -1) {
            offset_ = 0;
            read_offset_ = 0;
            return;
        }
        
        off_t file_size = lseek(fd, 0, SEEK_END);
        if (file_size == -1 || file_size == 0) {
            disk_manager->close_file(fd);
            offset_ = 0;
            read_offset_ = 0;
            return;
        }
        
        if (file_size > LOG_BUFFER_SIZE) {
            throw std::runtime_error("Log file too large for buffer");
        }
        
        // 读取整个日志文件
        lseek(fd, 0, SEEK_SET);
        ssize_t bytes_read = read(fd, buffer_, file_size);
        if (bytes_read != file_size) {
            throw std::runtime_error("Failed to read log file");
        }
        
        offset_ = file_size;
        read_offset_ = checkpoint_offset;
        // // 如果有检查点偏移位置，直接跳转
        // if (checkpoint_offset != -1 && checkpoint_offset < file_size) {
        //     read_offset_ = checkpoint_offset;
        //     // std::cout << "Jumping directly to checkpoint at offset: " << checkpoint_offset << std::endl;
        // } else {
        //     // 回退到原来的查找逻辑
        //     read_offset_ = 0;
        //     while (read_offset_ < offset_) {
        //         if (read_offset_ + sizeof(LogType) + sizeof(lsn_t) + sizeof(uint32_t) > offset_) {
        //             break;
        //         }
                
        //         LogType log_type = *reinterpret_cast<LogType*>(buffer_ + read_offset_);
        //         lsn_t current_lsn = *reinterpret_cast<lsn_t*>(buffer_ + read_offset_ + sizeof(LogType));
        //         uint32_t log_size = *reinterpret_cast<uint32_t*>(buffer_ + read_offset_ + sizeof(LogType) + sizeof(lsn_t));
                
        //         if (log_type == LogType::CHECKPOINT && current_lsn == checkpoint_lsn) {
        //             std::cout << "Found checkpoint at LSN " << checkpoint_lsn << ", offset " << read_offset_ << std::endl;
        //             break;
        //         }
                
        //         read_offset_ += log_size;
        //     }
        // }
        
        disk_manager->close_file(fd);
    }
    // 从磁盘加载日志到缓冲区
    void load_from_disk(DiskManager* disk_manager) {
        int fd = disk_manager->open_file("db.log");
        if (fd == -1) {
            // 日志文件不存在，初始化为空
            offset_ = 0;
            read_offset_ = 0;
            return;
        }
        
        // 获取文件大小
        off_t file_size = lseek(fd, 0, SEEK_END);
        if (file_size == -1 || file_size == 0) {
            disk_manager->close_file(fd);
            offset_ = 0;
            read_offset_ = 0;
            return;
        }
        
        // 重置到文件开头
        lseek(fd, 0, SEEK_SET);
        
        // 读取整个日志文件到缓冲区
        if (file_size > LOG_BUFFER_SIZE) {
            throw std::runtime_error("Log file too large for buffer");
        }
        
        ssize_t bytes_read = read(fd, buffer_, file_size);
        if (bytes_read != file_size) {
            throw std::runtime_error("Failed to read log file");
        }
        
        offset_ = file_size;
        read_offset_ = 0;
        disk_manager->close_file(fd);
    }
    
    // 检查是否还有下一条日志记录
    bool has_next_log() {
        return read_offset_ < offset_;
    }
    
    // 获取下一条日志记录
    std::unique_ptr<LogRecord> get_next_log() {
        if (!has_next_log()) {
            return nullptr;
        }
        
        // 先读取日志类型来确定具体的日志记录类型
        LogType log_type = *reinterpret_cast<LogType*>(buffer_ + read_offset_);
        std::unique_ptr<LogRecord> log_record;
        
        switch (log_type) {
            case LogType::begin:
                log_record = std::make_unique<BeginLogRecord>();
                break;
            case LogType::commit:
                log_record = std::make_unique<CommitLogRecord>();
                break;
            case LogType::ABORT:
                log_record = std::make_unique<AbortLogRecord>();
                break;
            case LogType::INSERT:
                log_record = std::make_unique<InsertLogRecord>();
                break;
            case LogType::DELETE:
                log_record = std::make_unique<DeleteLogRecord>();
                break;
            case LogType::UPDATE:
                log_record = std::make_unique<UpdateLogRecord>();
                break;
            case LogType::CHECKPOINT:
                log_record = std::make_unique<CheckpointLogRecord>();
                break;
            default:
                throw std::runtime_error("Unknown log type");
        }
        
        // 反序列化日志记录
        log_record->deserialize(buffer_ + read_offset_);
        
        // 移动读取偏移量
        read_offset_ += log_record->log_tot_len_;
        
        return log_record;
    }
    
    // 新增：重置读取位置
    void reset_read_position() {
        read_offset_ = 0;
    }

    char buffer_[LOG_BUFFER_SIZE+1];
    int offset_;    // 写入log的offset
    uint64_t file_offset_;
    int read_offset_;   // 读取log的offset
};

/* 日志管理器，负责把日志写入日志缓冲区，以及把日志缓冲区中的内容写入磁盘中 */
class LogManager {
public:
    LogManager(DiskManager* disk_manager) { disk_manager_ = disk_manager; }
    
    lsn_t add_log_to_buffer(LogRecord* log_record);
    void flush_log_to_disk();

    LogBuffer* get_log_buffer() { return &log_buffer_; }

    // 添加获取持久化LSN的方法
    lsn_t get_persist_lsn() const { return persist_lsn_; }
    
    // 添加强制刷新方法（用于WAL）
    void force_flush() {
        if (is_dirty_) {
            flush_log_to_disk();
        }
    }
    /**
     * @description: 获取当前日志写入位置的偏移量
     * @return {off_t} 当前偏移量
     */
    off_t GetCurrentLogOffset() const {
        return log_buffer_.file_offset_+log_buffer_.offset_;
    }

private:    
    std::atomic<lsn_t> global_lsn_{0};  // 全局lsn，递增，用于为每条记录分发lsn
    std::mutex latch_;                  // 用于对log_buffer_的互斥访问
    LogBuffer log_buffer_;              // 日志缓冲区
    lsn_t persist_lsn_;                 // 记录已经持久化到磁盘中的最后一条日志的日志号
    DiskManager* disk_manager_;
    bool is_dirty_ = false;             // 标记log_buffer_是否被修改
}; 