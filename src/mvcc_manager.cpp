#include "common/common.h"
#include "transaction/transaction_manager.h"
#include "record/rm_file_handle.h"
#include "system/sm_meta.h"
#include <algorithm>

void MVCCManager::add_version(const Rid &rid, int fd, std::shared_ptr<MVCCVersionLog> undo_log)
{
    std::lock_guard<std::mutex> lock(manager_latch_);
    int64_t key = rid_to_key(rid, fd);
    
    if (version_chains_.find(key) == version_chains_.end()) {
        version_chains_[key] = std::make_shared<VersionChain>();
    }
    
    version_chains_[key]->insert_version(undo_log);
}

std::vector<MVCCVersionLog> MVCCManager::get_undo_logs(const Rid &rid, int fd, timestamp_t read_ts, txn_id_t reader_txn_id)
{
    std::lock_guard<std::mutex> lock(manager_latch_);
    int64_t key = rid_to_key(rid, fd);
    
    if (version_chains_.find(key) == version_chains_.end()) {
        return {};
    }
    
    return version_chains_[key]->get_undo_logs_until_timestamp(read_ts, reader_txn_id);
}

void MVCCManager::update_last_committed_ts(timestamp_t ts)
{
    timestamp_t expected = last_committed_ts_.load();
    while (ts > expected && !last_committed_ts_.compare_exchange_weak(expected, ts)) {
        // 继续尝试更新
    }
}

timestamp_t MVCCManager::get_last_committed_ts()
{
    return last_committed_ts_.load();
}

timestamp_t MVCCManager::get_next_timestamp()
{
    return next_ts_.fetch_add(1);
}

void MVCCManager::assign_commit_timestamp(txn_id_t txn_id, timestamp_t commit_ts)
{
    std::lock_guard<std::mutex> lock(manager_latch_);
    
    // 更新所有属于该事务的版本的时间戳
    for (auto &[key, chain] : version_chains_) {
        std::lock_guard<std::mutex> chain_lock(chain->chain_latch_);
        auto current = chain->head_;
        while (current != nullptr) {
            if (current->txn_id_ == txn_id && current->ts_ == 0) {
                current->ts_ = commit_ts;
            }
            current = current->prev_version_;
        }
    }
    
    // 更新最后提交时间戳
    update_last_committed_ts(commit_ts);
}

void MVCCManager::add_active_txn(txn_id_t txn_id)
{
    std::lock_guard<std::mutex> lock(manager_latch_);
    active_txns_.insert(txn_id);
}

void MVCCManager::remove_active_txn(txn_id_t txn_id)
{
    std::lock_guard<std::mutex> lock(manager_latch_);
    active_txns_.erase(txn_id);
}

bool MVCCManager::is_txn_active(txn_id_t txn_id)
{
    std::lock_guard<std::mutex> lock(manager_latch_);
    return active_txns_.count(txn_id) > 0;
}

std::unordered_set<txn_id_t> MVCCManager::get_active_txns()
{
    std::lock_guard<std::mutex> lock(manager_latch_);
    return active_txns_; // 返回副本
}

std::shared_ptr<VersionChain> MVCCManager::get_version_chain(const Rid &rid, int fd)
{
    std::lock_guard<std::mutex> lock(manager_latch_);
    int64_t key = rid_to_key(rid, fd);
    
    if (version_chains_.find(key) == version_chains_.end()) {
        version_chains_[key] = std::make_shared<VersionChain>();
    }
    
    return version_chains_[key];
}

void MVCCManager::rollback_transaction(txn_id_t txn_id)
{
    std::lock_guard<std::mutex> lock(manager_latch_);
    
    // 遍历所有版本链，移除指定事务的版本
    for (auto &[key, chain] : version_chains_) {
        std::lock_guard<std::mutex> chain_lock(chain->chain_latch_);
        
        // 如果头部版本是要回滚的事务创建的，移除它
        while (chain->head_ && chain->head_->txn_id_ == txn_id) {
            chain->head_ = chain->head_->prev_version_;
        }
        
        // 遍历版本链，移除中间的版本
        auto current = chain->head_;
        while (current && current->prev_version_) {
            if (current->prev_version_->txn_id_ == txn_id) {
                // 保存要移除版本的下一个版本
                auto version_to_remove = current->prev_version_;
                current->prev_version_ = version_to_remove->prev_version_;
                // 不需要手动删除，shared_ptr会自动管理内存
            } else {
                current = current->prev_version_;
            }
        }
    }
    
    // 注意：不在这里移除活跃事务，由transaction_manager统一管理
    // active_txns_.erase(txn_id); // 移除这行，避免重复清理
}

std::vector<std::pair<Rid, int>> MVCCManager::get_inserted_rids(txn_id_t txn_id)
{
    std::lock_guard<std::mutex> lock(manager_latch_);
    std::vector<std::pair<Rid, int>> result;
    
    for (const auto &[key, chain] : version_chains_) {
        std::lock_guard<std::mutex> chain_lock(chain->chain_latch_);
        auto current = chain->head_;
        
        while (current) {
            if (current->txn_id_ == txn_id && current->type_ == WType::INSERT_TUPLE) {
                // 从key解码出rid和fd
                int fd = static_cast<int>((key >> 48) & 0xFFFF);
                int page_no = static_cast<int>((key >> 16) & 0xFFFFFFFF);
                int slot_no = static_cast<int>(key & 0xFFFF);
                result.emplace_back(Rid{page_no, slot_no}, fd);
                break; // 每个RID只需要找到一次
            }
            current = current->prev_version_;
        }
    }
    
    return result;
}

void MVCCManager::cleanup_version_chains(timestamp_t current_ts)
{
    std::lock_guard<std::mutex> lock(manager_latch_);
    
    for (auto &[key, chain] : version_chains_) {
        std::lock_guard<std::mutex> chain_lock(chain->chain_latch_);
        
        // 找到第一个可见的版本，清理它之后的所有版本
        auto current = chain->head_;
        std::shared_ptr<MVCCVersionLog> prev = nullptr;
        
        while (current) {
            // 如果当前版本的时间戳小于当前时间戳且事务不再活跃，可以考虑清理更老的版本
            if (current->ts_ < current_ts && !active_txns_.count(current->txn_id_)) {
                // 保留这个版本，但可以清理更老的版本
                if (current->prev_version_) {
                    // 检查下一个版本是否也可以清理
                    auto next = current->prev_version_;
                    if (next->ts_ < current_ts && !active_txns_.count(next->txn_id_)) {
                        // 可以清理next及其之后的版本
                        current->prev_version_ = nullptr;
                    }
                }
                break;
            }
            prev = current;
            current = current->prev_version_;
        }
    }
}

// MVCC相关函数实现
auto ReconstructTuple(const TabMeta *schema, const RmRecord &base_tuple, const TupleMeta &base_meta,
                      const std::vector<MVCCVersionLog> &undo_logs) -> std::optional<RmRecord>
{
    // 从base_tuple开始，应用undo_logs中的变更
    RmRecord result = base_tuple;
    
    // 按时间戳倒序应用变更（从最新到最旧）
    for (const auto &undo_log : undo_logs) {
        if (undo_log.type_ == WType::UPDATE_TUPLE) {
            // 应用更新操作的逆操作
            result = undo_log.get_value();
        } else if (undo_log.type_ == WType::DELETE_TUPLE) {
            // 如果是删除操作，恢复删除前的值
            result = undo_log.get_value();
        }
        // INSERT操作在重构时通常不需要特殊处理
    }
    
    return result;
}

auto IsWriteWriteConflict(timestamp_t tuple_ts, Transaction *txn) -> bool
{
    // 检查是否存在写写冲突
    // 如果tuple的时间戳大于事务的开始时间戳，说明有其他事务在此事务开始后修改了该tuple
    return tuple_ts > txn->get_start_ts();
}