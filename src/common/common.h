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

#include <cassert>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "defs.h"
#include "record/rm_defs.h"

// 全局变量：控制输出文件开关
extern bool g_enable_output_file;
inline std::vector<std::shared_ptr<RmRecord> > record_pool;
inline bool is_init = false;

struct TabCol {
    std::string tab_name;
    std::string col_name;

    friend bool operator<(const TabCol &x, const TabCol &y) {
        return std::make_pair(x.tab_name, x.col_name) < std::make_pair(y.tab_name, y.col_name);
    }
};

struct Value {
    ColType type;  // type of value
    union {
        int int_val;      // int value
        float float_val;  // float value
    };
    std::string str_val;  // string value

    std::shared_ptr<RmRecord> raw;  // raw record buffer

    Value() {
        type = TYPE_INT;
        int_val = 0;
    }

    Value(ColType type_, char *val, int len) {
        type = type_;
        switch (type) {
            case TYPE_INT:
                assert(len == sizeof(int));
                int_val = *(int *) (val);
                break;
            case TYPE_FLOAT:
                assert(len == sizeof(float));
                float_val = *(float *) (val);
                break;
            case TYPE_STRING:
                str_val = std::string(val, len);
                break;
            default:
                break;
        }
    }

    void set_int(int int_val_) {
        type = TYPE_INT;
        int_val = int_val_;
    }

    void set_float(float float_val_) {
        type = TYPE_FLOAT;
        float_val = float_val_;
    }

    void set_str(std::string str_val_) {
        type = TYPE_STRING;
        str_val = std::move(str_val_);
    }

    float get_float() {
        if (type == TYPE_INT) {
            return (float) int_val;
        }
        return float_val;
    }

    int get_int() {
        if (type == TYPE_FLOAT) {
            return (int) float_val;
        }
        return int_val;
    }

    size_t get_len() {
        if (type == TYPE_INT) {
            return sizeof(int);
        } else if (type == TYPE_FLOAT) {
            return sizeof(float);
        } else if (type == TYPE_STRING) {
            return str_val.size();
        }
        return 0;
    }

    char* get_data() {
        if (type == TYPE_INT) {
            return (char*)&int_val;
        } else if (type == TYPE_FLOAT) {
            return (char*)&float_val;
        } else if (type == TYPE_STRING) {
            return (char*)str_val.c_str();
        }
        return nullptr;
    }

    std::size_t hash() const {
        std::size_t seed = 0;
        switch (type) {
            case TYPE_INT:
                seed ^= std::hash<int>{}(int_val) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
                break;
            case TYPE_FLOAT:
                seed ^= std::hash<float>{}(float_val) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
                break;
            case TYPE_STRING:
                seed ^= std::hash<std::string>{}(str_val) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
                break;
            default:
                break;
        }
        return seed;
    }
    void initialize_record_pool() {
        for (int len = 1; len <= 128; ++len) {
            record_pool.emplace_back(std::make_shared<RmRecord>(len));
        }
    }
    std::shared_ptr<RmRecord> get_record_from_pool(int len) {
        if (len >= 1 && len <= 128) {
            return record_pool[len - 1];
        }
        return std::make_shared<RmRecord>(len);
    }

    void init_raw(int len) {
        assert(raw == nullptr);
        if (is_load) {
            if (!is_init) {
                initialize_record_pool();
                is_init = true;
                std::cout<<"Init record pool";
//                logger.log(INFO, );
            }
            raw = get_record_from_pool(len);
        } else {
            raw = std::make_shared<RmRecord>(len);
        }
        if (type == TYPE_INT) {
            assert(len == sizeof(int));
            *(int *)(raw->data) = int_val;
        } else if (type == TYPE_FLOAT) {
            assert(len == sizeof(float));
            *(float *)(raw->data) = float_val;
        } else if (type == TYPE_STRING) {
            if (len < (int)str_val.size()) {
                throw StringOverflowError();
            }
            memset(raw->data, 0, len);
            memcpy(raw->data, str_val.c_str(), str_val.size());
        }
    }

    bool operator==(const Value& other) const {
        if (type != other.type) {
            return false;
        }
        switch (type) {
            case TYPE_INT:
                return int_val == other.int_val;
            case TYPE_FLOAT:
                return float_val == other.float_val;
            case TYPE_STRING:
                return str_val == other.str_val;
            default:
                return false;
        }
    }

    bool operator<(const Value& other) const {
        if (type != other.type) {
            return type < other.type;
        }
        switch (type) {
            case TYPE_INT:
                return int_val < other.int_val;
            case TYPE_FLOAT:
                return float_val < other.float_val;
            case TYPE_STRING:
                return str_val < other.str_val;
            default:
                return false;
        }
    }
};

enum CompOp { OP_EQ, OP_NE, OP_LT, OP_GT, OP_LE, OP_GE };

struct Condition {
    TabCol lhs_col;   // left-hand side column
    CompOp op;        // comparison operator
    bool is_rhs_val;  // true if right-hand side is a value (not a column)
    TabCol rhs_col;   // right-hand side column
    Value rhs_val;    // right-hand side value
};

struct SetClause {
    TabCol lhs;
    Value rhs;

    //
    bool is_add;
    bool is_subtract;
    bool is_multiply;
    bool is_divide;
};