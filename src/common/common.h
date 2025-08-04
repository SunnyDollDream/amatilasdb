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
#include <unordered_map>
#include <unordered_set>
#include <mutex>
#include <atomic>
#include <optional>
#include "defs.h"
#include "record/rm_defs.h"
#include "transaction/txn_defs.h"
#include "system/sm_meta.h"

// 前向声明
class Transaction;

// 全局变量：控制输出文件开关
extern bool g_enable_output_file;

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

// 表达式操作类型
enum ExprOp
{
    EXPR_CONST,
    EXPR_COL,
    EXPR_ADD,
    EXPR_SUB,
    EXPR_MUL,
    EXPR_DIV
};

// 表达式节点
struct ExprNode
{
    ExprOp op_;
    Value val_;                       // 常量值
    TabCol col_;                      // 列引用
    std::shared_ptr<ExprNode> left_;  // 左子表达式
    std::shared_ptr<ExprNode> right_; // 右子表达式

    ExprNode(ExprOp op) : op_(op), left_(nullptr), right_(nullptr) {}

    // 创建常量表达式
    static std::shared_ptr<ExprNode> make_const(const Value &val)
    {
        auto node = std::make_shared<ExprNode>(EXPR_CONST);
        node->val_ = val;
        return node;
    }

    // 创建列引用表达式
    static std::shared_ptr<ExprNode> make_col(const TabCol &col)
    {
        auto node = std::make_shared<ExprNode>(EXPR_COL);
        node->col_ = col;
        return node;
    }

    // 创建二元运算表达式
    static std::shared_ptr<ExprNode> make_binary(ExprOp op,
                                                 std::shared_ptr<ExprNode> left,
                                                 std::shared_ptr<ExprNode> right)
    {
        auto node = std::make_shared<ExprNode>(op);
        node->left_ = left;
        node->right_ = right;
        return node;
    }
};

struct SetClause {
    TabCol lhs;
    Value rhs;                           // 简单赋值
    std::shared_ptr<ExprNode> rhs_expr_; // 表达式赋值
    bool is_expr_;                       // 是否为表达式
    bool is_add;                         // 兼容原有代码

    SetClause() : is_expr_(false), is_add(false) {}

    // 简单赋值构造函数
    SetClause(const TabCol &lhs_col, const Value &rhs_val)
        : lhs(lhs_col), rhs(rhs_val), is_expr_(false), is_add(false) {}

    // 表达式赋值构造函数
    SetClause(const TabCol &lhs_col, std::shared_ptr<ExprNode> expr)
        : lhs(lhs_col), rhs_expr_(expr), is_expr_(true), is_add(false) {}

    // 简单赋值构造函数（带is_add参数）
    SetClause(const TabCol &lhs_col, const Value &rhs_val, bool is_add_flag)
        : lhs(lhs_col), rhs(rhs_val), is_expr_(false), is_add(is_add_flag) {}
};

// MVCC相关数据结构

/* 版本记录，用于MVCC版本链 */
struct UndoLog
{
    WType type_;                                     // 操作类型：INSERT/DELETE/UPDATE
    timestamp_t ts_;                                 // 创建此版本的事务时间戳
    txn_id_t txn_id_;                               // 创建此版本的事务ID
    Rid rid_;                                       // 记录位置
    std::shared_ptr<RmRecord> value_;               // 版本值（使用智能指针管理内存）
    std::shared_ptr<UndoLog> prev_version_;         // 指向前一个版本的UndoLog

    UndoLog() = default;

    UndoLog(WType type, timestamp_t ts, txn_id_t txn_id, const Rid &rid, const RmRecord &val)
        : type_(type), ts_(ts), txn_id_(txn_id), rid_(rid), prev_version_(nullptr) 
    {
        // 安全地创建RmRecord的副本
        value_ = std::make_shared<RmRecord>(val);
    }
    
    // 提供访问器方法
    const RmRecord& get_value() const { return *value_; }
    RmRecord& get_value() { return *value_; }
};

/* 版本链管理器 */
class VersionChain
{
public:
    std::shared_ptr<UndoLog> head_; // 版本链头部（最新版本）
    std::mutex chain_latch_;        // 版本链锁

    VersionChain() : head_(nullptr) {}

    void insert_version(std::shared_ptr<UndoLog> new_version)
    {
        std::lock_guard<std::mutex> lock(chain_latch_);
        new_version->prev_version_ = head_;
        head_ = new_version;
    }

    std::vector<UndoLog> get_undo_logs_until_timestamp(timestamp_t read_ts, txn_id_t reader_txn_id)
    {
        std::lock_guard<std::mutex> lock(chain_latch_);
        std::vector<UndoLog> result;
        auto current = head_;

        bool return_all = (read_ts == UINT64_MAX);
        while (current != nullptr) {
            if (return_all) {
                // 写操作冲突检测需要看到所有版本
                result.push_back(*current);
            } else {
                // READER 视图：只返回自己的版本，其他版本的可见性在get_record中判断
                if (current->txn_id_ == reader_txn_id) {
                    result.push_back(*current);
                } else {
                    // 对于其他事务的版本，也需要返回以便在get_record中进行可见性判断
                    result.push_back(*current);
                }
            }
            current = current->prev_version_;
        }

        return result;
    }

    // 新增：根据读时间戳和活跃事务集返回可见版本
    std::optional<UndoLog> get_visible_version(timestamp_t read_ts, txn_id_t reader_txn_id, const std::unordered_set<txn_id_t> &active_txns)
    {
        std::lock_guard<std::mutex> lock(chain_latch_);
        auto current = head_;
        while (current != nullptr)
        {
            // 1. 版本由已提交事务产生，且ts <= read_ts，且创建该版本的事务不再活跃
            // 2. 或者是本事务自己未提交的版本
            if ((current->ts_ <= read_ts && !active_txns.count(current->txn_id_)) ||
                (current->txn_id_ == reader_txn_id))
            {
                return *current;
            }
            current = current->prev_version_;
        }
        return std::nullopt;
    }
};

/* MVCC管理器 */
class MVCCManager
{
private:
    std::unordered_map<int64_t, std::shared_ptr<VersionChain>> version_chains_; // rid -> 版本链
    std::mutex manager_latch_;
    std::atomic<timestamp_t> last_committed_ts_{0}; // 最后提交的时间戳
    std::atomic<timestamp_t> next_ts_{1};           // 全局时间戳计数器
    std::unordered_set<txn_id_t> active_txns_;      // 活跃事务集合

public:
    static MVCCManager &get_instance()
    {
        static MVCCManager instance;
        return instance;
    }

    void add_version(const Rid &rid, int fd, std::shared_ptr<UndoLog> undo_log);
    std::vector<UndoLog> get_undo_logs(const Rid &rid, int fd, timestamp_t read_ts, txn_id_t reader_txn_id);
    void update_last_committed_ts(timestamp_t ts);
    timestamp_t get_last_committed_ts();
    timestamp_t get_next_timestamp();
    void assign_commit_timestamp(txn_id_t txn_id, timestamp_t commit_ts);
    void add_active_txn(txn_id_t txn_id);
    void remove_active_txn(txn_id_t txn_id);
    bool is_txn_active(txn_id_t txn_id);
    std::unordered_set<txn_id_t> get_active_txns(); // 获取活跃事务集合的副本
    std::shared_ptr<VersionChain> get_version_chain(const Rid &rid, int fd); // 获取版本链
    void rollback_transaction(txn_id_t txn_id);                          // 回滚指定事务的所有版本
    std::vector<std::pair<Rid, int>> get_inserted_rids(txn_id_t txn_id); // 获取事务插入的所有RID
    void cleanup_version_chains(timestamp_t current_ts);                 // 清理版本链中的旧版本

private:
    int64_t rid_to_key(const Rid &rid, int fd)
    {
        // 使用fd、page_no和slot_no组合生成唯一key
        // 高16位：fd，中间32位：page_no，低16位：slot_no
        return (static_cast<int64_t>(fd) << 48) |
               (static_cast<int64_t>(rid.page_no) << 16) |
               static_cast<int64_t>(rid.slot_no);
    }
};

// MVCC相关函数声明
auto ReconstructTuple(const TabMeta *schema, const RmRecord &base_tuple, const TupleMeta &base_meta,
                      const std::vector<UndoLog> &undo_logs) -> std::optional<RmRecord>;

auto IsWriteWriteConflict(timestamp_t tuple_ts, Transaction *txn) -> bool;

// 值表达式计算
Value evaluate_expr(const ExprNode *expr, const RmRecord *record, const std::vector<ColMeta> &cols);