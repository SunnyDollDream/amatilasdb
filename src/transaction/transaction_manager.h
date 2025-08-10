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

#include <atomic>
#include <cstddef>
#include <unordered_map>
#include <optional>
#include <functional>
#include <shared_mutex>
#include <set>

// #include "transaction.h"

#include "record/rm_defs.h"
#include "watermark.h"
#include "../recovery/log_manager.h"
#include "concurrency/lock_manager.h"
#include "../system/sm_manager.h"
#include "../common/exception.h"
#include "../execution/execution_common.h"
#include "txn_defs.h" 

class Transaction;
class ReadView;

/* 系统采用的并发控制算法，当前题目中要求两阶段封锁并发控制算法 */
enum class ConcurrencyMode { TWO_PHASE_LOCKING = 0, BASIC_TO, MVCC };

/// 版本链中的第一个撤销链接，将表堆元组链接到撤销日志。
struct VersionUndoLink {
    /** 版本链中的（最新版本）下一个版本。 */
    UndoLink prev_;
    bool in_progress_{false};
    txn_id_t last_txn_id_{INVALID_TXN_ID};  // 最后一个修改此记录的事务ID（最新版本）
    bool last_is_deleted_{false};  // 最后一个修改是否为删除操作（最新版本）
    friend auto operator==(const VersionUndoLink &a, const VersionUndoLink &b) {
        return a.prev_ == b.prev_ && a.in_progress_ == b.in_progress_;
    }

    friend auto operator!=(const VersionUndoLink &a, const VersionUndoLink &b) { return !(a == b); }

    // 添加缺失的方法
    static VersionUndoLink FromUndoLink(const UndoLink& undo_link) {
        VersionUndoLink result;
        result.prev_ = undo_link;
        result.in_progress_ = false;
        result.last_txn_id_ = undo_link.prev_txn_;
        result.last_is_deleted_ = false;
        return result;
    }
    
    // 修复现有方法
    inline static std::optional<VersionUndoLink> FromOptionalUndoLink(std::optional<UndoLink> undo_link) {
        if (undo_link.has_value()) {
            return FromUndoLink(*undo_link);
        }
        return std::nullopt;
    }
};

class TransactionManager{
public:
    explicit TransactionManager(LockManager *lock_manager, SmManager *sm_manager,
                             ConcurrencyMode concurrency_mode = ConcurrencyMode::TWO_PHASE_LOCKING) {
        sm_manager_ = sm_manager;
        lock_manager_ = lock_manager;
        concurrency_mode_ = concurrency_mode;
    }
    
    ~TransactionManager() = default;

    Transaction* begin(Transaction* txn, LogManager* log_manager);

    void commit(Transaction* txn, LogManager* log_manager);

    void abort(Transaction* txn, LogManager* log_manager);

    ConcurrencyMode get_concurrency_mode() { return concurrency_mode_; }

    void set_concurrency_mode(ConcurrencyMode concurrency_mode) { concurrency_mode_ = concurrency_mode; }

    LockManager* get_lock_manager() { return lock_manager_; }

    /**
     * @description: 获取事务ID为txn_id的事务对象
     * @return {Transaction*} 事务对象的指针
     * @param {txn_id_t} txn_id 事务ID
     */    
    Transaction* get_transaction(txn_id_t txn_id) {
        if(txn_id == INVALID_TXN_ID) return nullptr;
        
        std::unique_lock<std::mutex> lock(latch_);
        auto it = TransactionManager::txn_map.find(txn_id);
        if (it == TransactionManager::txn_map.end()) {
            lock.unlock();
            return nullptr;  // 事务不存在，返回nullptr
        }
        auto *res = TransactionManager::txn_map[txn_id];
        lock.unlock();
        assert(res != nullptr);
        // assert(res->get_thread_id() == std::this_thread::get_id());

        return res;
    }

    static std::unordered_map<txn_id_t, Transaction *> txn_map;     // 全局事务表，存放事务ID与事务对象的映射关系
    std::shared_mutex txn_map_mutex_;
    /** ------------------------以下函数仅可能在MVCC当中使用------------------------------------------*/

    /**
    * @brief 更新一个撤销链接，该链接将表堆元组与第一个撤销日志连接起来。
    * 在更新之前，将调用 `check` 函数以确保有效性。
    */
    bool UpdateUndoLink(Rid rid, std::optional<UndoLink> prev_link,
                        std::function<bool(std::optional<UndoLink>)> &&check = nullptr);

    /**
     * @brief 更新一个撤销链接，该链接将表堆元组与第一个撤销日志连接起来。
     * 在更新之前，将调用 `check` 函数以确保有效性。
     */
    bool UpdateVersionLink(Rid rid, std::optional<VersionUndoLink> prev_version,
                           std::function<bool(std::optional<VersionUndoLink>)> &&check = nullptr);

    /** @brief 获取表堆元组的第一个撤销日志。 */
    std::optional<UndoLink> GetUndoLink(Rid rid);

    /** @brief 获取表堆元组的第一个撤销日志。*/
    std::optional<VersionUndoLink> GetVersionLink(Rid rid);

    /** @brief 访问事务撤销日志缓冲区并获取撤销日志。如果事务不存在，返回 nullopt。
     * 如果索引超出范围仍然会抛出异常。 */
    std::optional<UndoLog> GetUndoLogOptional(UndoLink link);

    /** @brief 访问事务撤销日志缓冲区并获取撤销日志。除非访问当前事务缓冲区，
     * 否则应该始终调用此函数以获取撤销日志，而不是手动检索事务 shared_ptr 并访问缓冲区。 */
    UndoLog GetUndoLog(UndoLink link);

        /**
     * @description: 为事务分配读时间戳
     * @param {Transaction*} txn 事务指针
     * @return {timestamp_t} 分配的读时间戳
     */
    timestamp_t assign_read_timestamp(Transaction* txn);

    /**
     * @description: 为事务分配提交时间戳
     * @param {Transaction*} txn 事务指针  
     * @return {timestamp_t} 分配的提交时间戳
     */
    timestamp_t assign_commit_timestamp(Transaction* txn);

    /** @brief 获取系统中的最低读时间戳。 */
    timestamp_t GetWatermark();

    void MarkVersionCommitted(Rid rid, txn_id_t txn_id);

    void CleanupAbortedVersion(Rid rid, txn_id_t txn_id);

    bool IsVersionVisible(const UndoLink& undo_link, const UndoLog& undo_log, std::shared_ptr<ReadView> read_view, Transaction* current_txn);

    /**
     * @brief 检查写写冲突 - First-Committer-Wins规则
     * @param rid 记录标识符
     * @param txn 当前事务
     * @return bool 是否存在写写冲突
     */
    bool CheckWriteWriteConflict(Rid rid, Transaction* txn);

    /**
     * @brief 验证事务的写操作是否可以提交
     * @param txn 待提交的事务
     * @return bool 是否可以提交
     */
    bool ValidateTransaction(Transaction* txn);

    auto IsWriteWriteConflict(timestamp_t tuple_ts, Transaction *txn) -> bool;

    /**
     * @brief 获取当前活跃事务ID列表
     * @return std::vector<txn_id_t> 活跃事务ID列表
     */
    std::vector<txn_id_t> GetActiveTransactionIds() {
        std::lock_guard<std::mutex> lock(active_txns_mutex_);
        return std::vector<txn_id_t>(active_transaction_ids_.begin(), 
                                    active_transaction_ids_.end());
    }

    /**
     * @brief 获取下一个事务ID（不分配）
     * @return txn_id_t 下一个将要分配的事务ID
     */
    txn_id_t GetNextTransactionId() const {
        return next_txn_id_.load();
    }

    txn_id_t SetNextTransactionId(txn_id_t next_txn_id) {
        return next_txn_id_.exchange(next_txn_id);
    }

    /**
     * @brief 为事务创建ReadView
     * @param txn 事务指针
     * @return std::shared_ptr<ReadView> 创建的ReadView
     */
    std::shared_ptr<ReadView> CreateReadViewForTransaction(Transaction* txn) {
        std::vector<txn_id_t> active_txns = GetActiveTransactionIds();
        txn_id_t next_txn_id = GetNextTransactionId();
        
        return ReadView::CreateReadView(txn->get_transaction_id(), active_txns, next_txn_id);
    }

    /**
     * @brief 注册活跃事务
     * @param txn_id 事务ID
     */
    void RegisterActiveTransaction(txn_id_t txn_id) {
        std::lock_guard<std::mutex> lock(active_txns_mutex_);
        active_transaction_ids_.insert(txn_id);
    }

    /**
     * @brief 注销活跃事务
     * @param txn_id 事务ID
     */
    void UnregisterActiveTransaction(txn_id_t txn_id) {
        std::lock_guard<std::mutex> lock(active_txns_mutex_);
        active_transaction_ids_.erase(txn_id);
    }

    /**
     * @brief 检查事务是否活跃
     * @param txn_id 事务ID
     * @return bool 是否活跃
     */
    bool IsTransactionActive(txn_id_t txn_id) {
        std::lock_guard<std::mutex> lock(active_txns_mutex_);
        return active_transaction_ids_.find(txn_id) != active_transaction_ids_.end();
    }

    /**
     * @brief 获取活跃事务数量
     * @return size_t 活跃事务数量
     */
    size_t GetActiveTransactionCount() {
        std::lock_guard<std::mutex> lock(active_txns_mutex_);
        return active_transaction_ids_.size();
    }

    struct TupleVisibilityResult {
        bool is_visible;
        std::optional<RmRecord> visible_record;
        bool is_current_txn_version;
    };

    TransactionManager::TupleVisibilityResult GetTupleVisibility(Rid rid, Transaction* current_txn);


    void cleanup_transaction_on_commit(Transaction* txn);

    void mark_transaction_for_immediate_cleanup(txn_id_t txn_id);
    void mark_transaction_for_delayed_cleanup(txn_id_t txn_id);

    void start_purge_thread();
    void stop_purge_thread();
    void purge_worker();
    void perform_purge_operations();
    size_t get_logical_delete_records() const {
        return logical_delete_records;
    }
    // void add_logical_delete_record(int num) {
    //     logical_delete_records+=num;
    // }
    std::shared_ptr<std::unordered_map<RmRecord, txn_id_t>> get_delete_write_conflicts() const {
        // std::lock_guard<std::mutex> lock(cleanup_mutex_);
        return std::make_shared<decltype(delete_write_conflicts_)>(delete_write_conflicts_);
    }
    void add_delete_write_conflict(const RmRecord& record, txn_id_t txn_id) {
        std::lock_guard<std::mutex> lock(cleanup_mutex_);
        delete_write_conflicts_[record] = txn_id;
    }
private:
/**
 * @brief 统一的事务完整清理方法
 * @param txn_id 事务ID
 * @param watermark 水位线时间戳
 * @param is_immediate 是否为立即清理事务
 * @return bool 是否成功清理
 */
bool cleanup_transaction_completely(txn_id_t txn_id, timestamp_t watermark, bool is_immediate);

/**
 * @brief 清理事务的版本链引用
 * @param txn_id 事务ID
 * @param watermark 水位线时间戳
 */
void cleanup_transaction_version_references(txn_id_t txn_id, timestamp_t watermark, bool is_immediate);

/**
 * @brief 清理事务的undo logs内存
 * @param txn 事务指针
 * @param watermark 水位线时间戳
 * @param is_immediate 是否为立即清理
 */
void cleanup_transaction_memory(Transaction* txn, timestamp_t watermark, bool is_immediate);

/**
 * @brief 执行事务相关的物理删除操作
 * @param txn 事务指针
 * @param watermark 水位线时间戳
 */
void perform_transaction_physical_deletes(Transaction* txn, timestamp_t watermark);

/**
 * @brief 清理事务对象和管理数据结构
 * @param txn_id 事务ID
 * @param txn 事务指针
 */
void cleanup_transaction_object(txn_id_t txn_id, Transaction* txn);
    
/**
 * @brief 为单个记录执行物理删除
 * @param write_record 删除操作的写记录
 */
void perform_physical_delete_for_record(WriteRecord* write_record);

/**
 * @brief 为单个表执行批量物理删除
 * @param table_name 表名
 * @param delete_records 要删除的记录列表
 * @return std::pair<size_t, size_t> 成功删除数量和失败数量
 */
std::pair<size_t, size_t> perform_batch_physical_deletes(
    const std::string& table_name, 
    const std::vector<WriteRecord*>& delete_records);

bool cleanup_version_chain_for_transaction(
    VersionUndoLink& version_link, txn_id_t target_txn_id, 
    timestamp_t watermark, bool is_immediate);


    /**
     * @brief 获取事务ID
     * @return txn_id_t 事务ID
     */
    txn_id_t GetNextTransactionIdForDistribution() {
        return next_txn_id_.fetch_add(1);
    }

    /**
     * @brief 获取下一个时间戳
     * @return timestamp_t 下一个时间戳
     */
    timestamp_t GetNextTimestampForDistribution() {
        return next_timestamp_.fetch_add(1);
    }
private:
    struct PageVersionInfo {
        std::shared_mutex mutex_;
        /** 存储所有槽的先前版本信息。注意：不要使用 `[x]` 来访问它，因为
         * 即使不存在也会创建新元素。请使用 `find` 来代替。
         */
        std::unordered_map<slot_offset_t, VersionUndoLink> prev_version_;
    };

    /** 保护版本信息 */
    std::shared_mutex version_info_mutex_;
    /** 存储表堆中每个元组的先前版本。 */
    std::unordered_map<page_id_t, std::shared_ptr<PageVersionInfo>> version_info_;
    size_t committed_txn_count_ = 0;  // 已提交事务数量
    size_t logical_delete_records = 0;  // 逻辑删除记录数量
    static constexpr size_t GC_THRESHOLD = 1; // 每100个提交事务触发一次GC

    ConcurrencyMode concurrency_mode_;      // 事务使用的并发控制算法，目前只需要考虑2PL
    std::atomic<txn_id_t> next_txn_id_{0};  // 用于分发事务ID
    std::atomic<timestamp_t> next_timestamp_{0};    // 用于分发事务时间戳
    std::mutex latch_;  // 用于txn_map的并发
    SmManager *sm_manager_;
    LockManager *lock_manager_;

    std::mutex latch_commit_ts_;
    std::atomic<timestamp_t> last_commit_ts_{0};    // 最后提交的时间戳,仅用于MVCC
    Watermark running_txns_{0};             // 存储所有正在运行事务的读取时间戳，以便于垃圾回收，仅用于MVCC

    /** 活跃事务管理 */
    std::mutex active_txns_mutex_;              // 保护活跃事务集合的互斥锁
    std::set<txn_id_t> active_transaction_ids_; // 活跃事务ID集合

    // Purge线程相关
    std::thread purge_thread_;
    std::atomic<bool> purge_running_{false};
    std::mutex purge_mutex_;
    std::condition_variable purge_cv_;
    
    // 清理相关
    std::mutex cleanup_mutex_;
    std::set<txn_id_t> immediate_cleanup_txns_;    // 可立即清理的事务（纯INSERT）
    std::set<txn_id_t> delayed_cleanup_txns_;      // 需延迟清理的事务（UPDATE/DELETE）
    std::unordered_map<RmRecord, txn_id_t> delete_write_conflicts_; // 记录删除写入冲突

    static constexpr int PURGE_INTERVAL_SECONDS = 10;  // purge间隔

};