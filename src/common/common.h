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

    // 默认构造函数
    Value() : type(TYPE_INT), int_val(0) {}

    // 带参数的构造函数
    Value(ColType t, char* data, size_t len) : type(t) {
        switch (t) {
            case TYPE_INT:
                int_val = *(int*)data;
                break;
            case TYPE_FLOAT:
                float_val = *(float*)data;
                break;
            case TYPE_STRING:
                str_val = std::string(data, len);
                break;
        }
    }

    //2t 拿到的是一个Value对象，调用此函数获取float部分
    float get_float() const {
        if (type != TYPE_FLOAT) {
            throw InternalError("Value type is not FLOAT");
        }
        return float_val;
    }
    //2t 拿到的是一个Value对象，调用此函数获取float部分
    float get_int() const {
        if (type != TYPE_INT) {
            throw InternalError("Value type is not INT");
        }
        return int_val;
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

    size_t get_len() const {
        switch (type) {
            case TYPE_INT:
                return sizeof(int);
            case TYPE_FLOAT:
                return sizeof(float);
            case TYPE_STRING:
                return str_val.length();
            default:
                return 0;
        }
    }

    void init_raw(int len) {
        assert(raw == nullptr);
        raw = std::make_shared<RmRecord>(len);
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

    //2t
    bool is_add;
};