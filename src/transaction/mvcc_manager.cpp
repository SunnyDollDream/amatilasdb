#include "common/common.h"
#include "system/sm_meta.h"
#include "transaction/transaction.h"
#include <algorithm>
#include <stdexcept>
#include <unordered_map>

// MVCC管理器实现
void MVCCManager::add_version(const Rid &rid, int fd,
                              std::shared_ptr<UndoLog> undo_log) {
    std::lock_guard<std::mutex> lock(manager_latch_);
    int64_t key = rid_to_key(rid, fd);

    if (version_chains_.find(key) == version_chains_.end()) {
        version_chains_[key] = std::make_shared<VersionChain>();
    }

    version_chains_[key]->insert_version(undo_log);
}

std::vector<UndoLog> MVCCManager::get_undo_logs(const Rid &rid, int fd,
                                                timestamp_t read_ts,
                                                txn_id_t reader_txn_id) {
    std::lock_guard<std::mutex> lock(manager_latch_);
    int64_t key = rid_to_key(rid, fd);

    if (version_chains_.find(key) == version_chains_.end()) {
        return {};
    }

    return version_chains_[key]->get_undo_logs_until_timestamp(read_ts,
                                                               reader_txn_id);
}

void MVCCManager::update_last_committed_ts(timestamp_t ts) {
    last_committed_ts_.store(ts);
}

timestamp_t MVCCManager::get_last_committed_ts() {
    return last_committed_ts_.load();
}

timestamp_t MVCCManager::get_next_timestamp() { return next_ts_.fetch_add(1); }

void MVCCManager::assign_commit_timestamp(txn_id_t txn_id,
                                          timestamp_t commit_ts) {
    std::lock_guard<std::mutex> lock(manager_latch_);

    // 更新所有属于该事务的版本的时间戳
    for (auto &[key, chain]: version_chains_) {
        std::lock_guard<std::mutex> chain_lock(chain->chain_latch_);
        auto current = chain->head_;
        while (current != nullptr) {
            if (current->txn_id_ == txn_id && current->ts_ == 0) {
                current->ts_ = commit_ts;
            }
            current = current->prev_version_;
        }
    }
}

void MVCCManager::add_active_txn(txn_id_t txn_id) {
    std::lock_guard<std::mutex> lock(manager_latch_);
    active_txns_.insert(txn_id);
}

void MVCCManager::remove_active_txn(txn_id_t txn_id) {
    std::lock_guard<std::mutex> lock(manager_latch_);
    active_txns_.erase(txn_id);
}

bool MVCCManager::is_txn_active(txn_id_t txn_id) {
    std::lock_guard<std::mutex> lock(manager_latch_);
    return active_txns_.count(txn_id) > 0;
}

std::unordered_set<txn_id_t> MVCCManager::get_active_txns() {
    std::lock_guard<std::mutex> lock(manager_latch_);
    return active_txns_;
}

std::shared_ptr<VersionChain> MVCCManager::get_version_chain(const Rid &rid,
                                                             int fd) {
    std::lock_guard<std::mutex> lock(manager_latch_);
    int64_t key = rid_to_key(rid, fd);

    if (version_chains_.find(key) == version_chains_.end()) {
        version_chains_[key] = std::make_shared<VersionChain>();
    }

    return version_chains_[key];
}

std::vector<std::pair<Rid, int>>
MVCCManager::get_inserted_rids(txn_id_t txn_id) {
    std::lock_guard<std::mutex> lock(manager_latch_);
    std::vector<std::pair<Rid, int>> result;

    for (auto &[key, chain]: version_chains_) {
        std::lock_guard<std::mutex> chain_lock(chain->chain_latch_);
        auto current = chain->head_;
        while (current != nullptr) {
            if (current->txn_id_ == txn_id && current->type_ == WType::INSERT_TUPLE) {
                // 从key中解析出fd和rid
                int fd = static_cast<int>(key >> 48);
                int page_no = static_cast<int>((key >> 16) & 0xFFFFFFFF);
                int slot_no = static_cast<int>(key & 0xFFFF);
                Rid rid{page_no, slot_no};
                result.emplace_back(rid, fd);
                break; // 每个key只需要添加一次
            }
            current = current->prev_version_;
        }
    }

    return result;
}

void MVCCManager::rollback_transaction(txn_id_t txn_id) {
    std::lock_guard<std::mutex> lock(manager_latch_);

    // 移除所有属于该事务的版本
    for (auto &[key, chain]: version_chains_) {
        std::lock_guard<std::mutex> chain_lock(chain->chain_latch_);

        // 处理头节点
        while (chain->head_ != nullptr && chain->head_->txn_id_ == txn_id) {
            chain->head_ = chain->head_->prev_version_;
        }

        // 处理中间节点
        if (chain->head_ != nullptr) {
            auto current = chain->head_;
            while (current->prev_version_ != nullptr) {
                if (current->prev_version_->txn_id_ == txn_id) {
                    current->prev_version_ = current->prev_version_->prev_version_;
                } else {
                    current = current->prev_version_;
                }
            }
        }
    }
}

void MVCCManager::cleanup_version_chains(timestamp_t current_ts) {
    std::lock_guard<std::mutex> lock(manager_latch_);

    // 清理超过一定时间的旧版本
    timestamp_t cleanup_threshold = current_ts > 1000 ? current_ts - 1000 : 0;

    for (auto &[key, chain]: version_chains_) {
        std::lock_guard<std::mutex> chain_lock(chain->chain_latch_);

        if (chain->head_ == nullptr)
            continue;

        // 保留头节点和一些最近的版本，清理过旧的版本
        auto current = chain->head_;
        int keep_count = 0;
        const int max_keep = 10; // 最多保留10个版本

        while (current != nullptr && keep_count < max_keep) {
            if (current->ts_ > cleanup_threshold) {
                current = current->prev_version_;
                keep_count++;
            } else {
                break;
            }
        }

        // 清理剩余的旧版本
        if (current != nullptr && current->prev_version_ != nullptr) {
            current->prev_version_ = nullptr;
        }
    }
}

// MVCC相关函数实现

auto ReconstructTuple(const TabMeta *schema, const RmRecord &base_tuple,
                      const TupleMeta &base_meta,
                      const std::vector<UndoLog> &undo_logs)
-> std::optional<RmRecord> {
    // 如果没有undo日志，直接返回基础记录
    if (undo_logs.empty()) {
        return base_tuple;
    }

    // 从最新的undo日志开始重构
    RmRecord result = base_tuple;

    for (const auto &log: undo_logs) {
        if (log.type_ == WType::DELETE_TUPLE) {
            // 如果是删除操作，记录不可见
            return std::nullopt;
        } else if (log.type_ == WType::UPDATE_TUPLE) {
            // 如果是更新操作，使用undo日志中的旧值
            result = log.get_value();
            break; // 找到第一个可见版本即可
        } else if (log.type_ == WType::INSERT_TUPLE) {
            // 如果是插入操作，使用插入的值
            result = log.get_value();
            break;
        }
    }

    return result;
}

auto IsWriteWriteConflict(timestamp_t tuple_ts, Transaction *txn) -> bool {
    if (txn == nullptr) {
        return false;
    }

    // 如果记录的时间戳大于事务的读时间戳，说明有写写冲突
    return tuple_ts > txn->get_start_ts();
}

// 表达式计算实现
Value evaluate_expr(const ExprNode *expr, const RmRecord *record,
                    const std::vector<ColMeta> &cols) {
    if (expr == nullptr) {
        throw std::runtime_error("Expression is null");
    }

    switch (expr->op_) {
        case EXPR_CONST:
            return expr->val_;

        case EXPR_COL: {
            // 查找列
            for (size_t i = 0; i < cols.size(); ++i) {
                if (cols[i].name == expr->col_.col_name) {
                    // 从记录中提取值
                    char *data = record->data + cols[i].offset;
                    Value val;

                    switch (cols[i].type) {
                        case TYPE_INT:
                            val.set_int(*(int *) data);
                            break;
                        case TYPE_FLOAT:
                            val.set_float(*(float *) data);
                            break;
                        case TYPE_STRING:
                            val.set_str(std::string(data, cols[i].len));
                            // 移除尾部的空字符
                            val.str_val.erase(val.str_val.find('\0'));
                            break;
                        default:
                            throw std::runtime_error("Unsupported column type");
                    }
                    return val;
                }
            }
            throw std::runtime_error("Column not found: " + expr->col_.col_name);
        }

        case EXPR_ADD:
        case EXPR_SUB:
        case EXPR_MUL:
        case EXPR_DIV: {
            Value left = evaluate_expr(expr->left_.get(), record, cols);
            Value right = evaluate_expr(expr->right_.get(), record, cols);

            // 类型转换和计算
            if (left.type == TYPE_INT && right.type == TYPE_INT) {
                int result;
                switch (expr->op_) {
                    case EXPR_ADD:
                        result = left.int_val + right.int_val;
                        break;
                    case EXPR_SUB:
                        result = left.int_val - right.int_val;
                        break;
                    case EXPR_MUL:
                        result = left.int_val * right.int_val;
                        break;
                    case EXPR_DIV:
                        if (right.int_val == 0)
                            throw std::runtime_error("Division by zero");
                        result = left.int_val / right.int_val;
                        break;
                    default:
                        throw std::runtime_error("Unknown operator");
                }
                Value val;
                val.set_int(result);
                return val;
            } else {
                // 转换为浮点数计算
                float left_f = (left.type == TYPE_INT) ? static_cast<float>(left.int_val)
                                                       : left.float_val;
                float right_f = (right.type == TYPE_INT)
                                ? static_cast<float>(right.int_val)
                                : right.float_val;

                float result;
                switch (expr->op_) {
                    case EXPR_ADD:
                        result = left_f + right_f;
                        break;
                    case EXPR_SUB:
                        result = left_f - right_f;
                        break;
                    case EXPR_MUL:
                        result = left_f * right_f;
                        break;
                    case EXPR_DIV:
                        if (right_f == 0.0f)
                            throw std::runtime_error("Division by zero");
                        result = left_f / right_f;
                        break;
                    default:
                        throw std::runtime_error("Unknown operator");
                }
                Value val;
                val.set_float(result);
                return val;
            }
        }

        default:
            throw std::runtime_error("Unknown expression type");
    }
}