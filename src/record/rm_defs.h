/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#pragma once

#include "defs.h"
#include "storage/buffer_pool_manager.h"
#include <iostream>
#include <cstring>

constexpr int RM_NO_PAGE = -1;
constexpr int RM_FILE_HDR_PAGE = 0;
constexpr int RM_FIRST_RECORD_PAGE = 1;
constexpr int RM_MAX_RECORD_SIZE = 512;

struct TupleMeta {
    timestamp_t ts_;
    bool is_deleted_;

    friend auto operator==(const TupleMeta &a, const TupleMeta &b) {
        return a.ts_ == b.ts_ && a.is_deleted_ == b.is_deleted_;
    }

    friend auto operator!=(const TupleMeta &a, const TupleMeta &b) { return !(a == b); }
};

/* 文件头，记录表数据文件的元信息，写入磁盘中文件的第0号页面 */
struct RmFileHdr {
    int record_size;            // 表中每条记录的大小，由于不包含变长字段，因此当前字段初始化后保持不变
    int num_pages;              // 文件中分配的页面个数（初始化为1）
    int num_records_per_page;   // 每个页面最多能存储的元组个数
    int first_free_page_no;     // 文件中当前第一个包含空闲空间的页面号（初始化为-1）
    int bitmap_size;            // 每个页面bitmap大小
};

/* 表数据文件中每个页面的页头，记录每个页面的元信息 */
struct RmPageHdr {
    int next_free_page_no;  // 当前页面满了之后，下一个包含空闲空间的页面号（初始化为-1）
    int num_records;        // 当前页面中当前已经存储的记录个数（初始化为0）
};

/* 表中的记录 */
struct RmRecord {
    char* data;  // 记录的数据
    int size;    // 记录的大小
    bool allocated_ = false;    // 是否已经为数据分配空间

    RmRecord() : data(nullptr), size(0), allocated_(false) {}

    RmRecord(const RmRecord& other) {
        size = other.size;
        data = new char[size];
        memcpy(data, other.data, size);
        allocated_ = true;
    };


    RmRecord &operator=(const RmRecord& other) {
        if (this != &other) {
            if(allocated_) {
                delete[] data;
            }
            size = other.size;
            data = new char[size];
            memcpy(data, other.data, size);
            allocated_ = true;
        }
        return *this;
    };

    // 移动构造函数
    RmRecord(RmRecord&& other) noexcept {
        size = other.size;
        data = other.data;
        allocated_ = other.allocated_;
        
        // 清空源对象
        other.data = nullptr;
        other.allocated_ = false;
        other.size = 0;
    }

    // 移动赋值运算符
    RmRecord& operator=(RmRecord&& other) noexcept {
        if (this != &other) {
            // 释放当前资源
            if(allocated_ && data != nullptr) {
                delete[] data;
            }
            
            // 移动资源
            size = other.size;
            data = other.data;
            allocated_ = other.allocated_;
            
            // 清空源对象
            other.data = nullptr;
            other.allocated_ = false;
            other.size = 0;
        }
        return *this;
    }

    RmRecord(int size_) {
        size = size_;
        data = new char[size_];
        allocated_ = true;
    }

    RmRecord(int size_, char* data_) {
        size = size_;
        data = new char[size_];
        memcpy(data, data_, size_);
        allocated_ = true;
    }

    void SetData(char* data_) {
        memcpy(data, data_, size);
    }

    void Deserialize(const char* data_) {
        size = *reinterpret_cast<const int*>(data_);
        if(allocated_) {
            delete[] data;
        }
        data = new char[size];
        memcpy(data, data_ + sizeof(int), size);
        allocated_ = true;
    }

    ~RmRecord() {
        if(allocated_ && data != nullptr) {
            delete[] data;
        }
        allocated_ = false;
        data = nullptr;
    }
    
    // 比较运算符，用于在容器中使用
    bool operator==(const RmRecord& other) const {
        if (size != other.size) return false;
        if (data == nullptr && other.data == nullptr) return true;
        if (data == nullptr || other.data == nullptr) return false;
        return memcmp(data, other.data, size) == 0;
    }
    
    bool operator!=(const RmRecord& other) const {
        return !(*this == other);
    }
};

// 为RmRecord定义哈希函数，以便在unordered_map中使用
namespace std {
    template<>
    struct hash<RmRecord> {
        std::size_t operator()(const RmRecord& record) const {
            if (record.data == nullptr || record.size == 0) {
                return 0;
            }
            
            std::size_t hash_value = 0;
            const char* data_ptr = record.data;
            
            // 使用简单的哈希算法
            for (int i = 0; i < record.size; ++i) {
                hash_value = hash_value * 31 + static_cast<std::size_t>(data_ptr[i]);
            }
            
            return hash_value;
        }
    };
}
