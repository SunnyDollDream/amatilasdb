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

#include <atomic>
#include <deque>
#include <memory>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>
#include "read_view.h"
#include "../common/common.h"
// #include "transaction_manager.h"
#include "txn_defs.h"
#include "../record/rm_defs.h"

class TransactionManager;

/** 表示此tuple的前一个版本的链接 */
struct UndoLink {
  
  txn_id_t prev_txn_{INVALID_TXN_ID};// 当前版本的事务ID
  
  int prev_log_idx_{0};// 当前版本的日志索引

  friend auto operator==(const UndoLink &a, const UndoLink &b) {
    return a.prev_txn_ == b.prev_txn_ && a.prev_log_idx_ == b.prev_log_idx_;
  }

  friend auto operator!=(const UndoLink &a, const UndoLink &b) { return !(a == b); }

  /* Checks if the undo link points to something. */
  bool IsValid() const { return prev_txn_ != INVALID_TXN_ID; }
};

struct UndoLog {
  /* 此日志是否为删除标记 */
  bool is_deleted_;
  /* 此撤销日志修改的字段 */
  std::vector<bool> modified_fields_;
  /* 修改后的字段 */
  // std::vector<Value> tuple_;
  RmRecord* tuple_last_;
  /* 修改前的字段 */
  RmRecord* tuple_test_;
  /* 此撤销日志的时间戳 */
  timestamp_t ts_{INVALID_TS};
  /* 撤销日志的前一个版本 */
  UndoLink prev_version_{};
  
  void cleanup() {
    if(tuple_last_!= nullptr) {
      delete tuple_last_;
    }
    if(tuple_test_!= nullptr) {
      delete tuple_test_;
    }
    tuple_last_ = nullptr;
    tuple_test_ = nullptr;
  }
};


class Transaction {
   public:
    explicit Transaction(txn_id_t txn_id, IsolationLevel isolation_level = IsolationLevel::SERIALIZABLE)
        : state_(TransactionState::DEFAULT), isolation_level_(isolation_level), txn_id_(txn_id) {
        write_set_ = std::make_shared<std::deque<WriteRecord *>>();
        lock_set_ = std::make_shared<std::unordered_set<LockDataId>>();
        index_latch_page_set_ = std::make_shared<std::deque<Page *>>();
        index_deleted_page_set_ = std::make_shared<std::deque<Page*>>();
        prev_lsn_ = INVALID_LSN;
        thread_id_ = std::this_thread::get_id();
    }

    ~Transaction() {
        // 释放所有撤销日志中的tuple_test_
        for (auto& undo_log : undo_logs_) {
          undo_log.cleanup();
        }
        // undo_logs_.clear();
        for (auto& write_record : *write_set_) {
          delete write_record;  // 释放 WriteRecord 对象
        }
        // write_set_->clear();
        // index_deleted_page_set_->clear();
        // index_latch_page_set_->clear();
        
    }

    inline void RemoveUndoLog(size_t log_idx) {
        std::scoped_lock<std::mutex> lck(latch_);
        if (log_idx < undo_logs_.size()) {
            undo_logs_[log_idx].cleanup(); // 清理撤销日志中的tuple
            undo_logs_.erase(undo_logs_.begin() + log_idx);
        }
    }
    inline txn_id_t get_transaction_id() { return txn_id_; }

    inline std::thread::id get_thread_id() { return thread_id_; }

    inline void set_txn_mode(bool txn_mode) { txn_mode_ = txn_mode; }
    inline bool get_txn_mode() { return txn_mode_; }

    inline void set_start_ts(timestamp_t start_ts) { start_ts_ = start_ts; }
    inline timestamp_t get_start_ts() { return start_ts_; }

    inline IsolationLevel get_isolation_level() { return isolation_level_; }

    inline TransactionState get_state() { return state_; }
    inline void set_state(TransactionState state) { state_ = state; }

    inline lsn_t get_prev_lsn() { return prev_lsn_; }
    inline void set_prev_lsn(lsn_t prev_lsn) { prev_lsn_ = prev_lsn; }

    inline std::shared_ptr<std::deque<WriteRecord *>> get_write_set() { return write_set_; }  
    inline void append_write_record(WriteRecord* write_record) { write_set_->push_back(write_record); }

    inline std::shared_ptr<std::deque<Page*>> get_index_deleted_page_set() { return index_deleted_page_set_; }
    inline void append_index_deleted_page(Page* page) { index_deleted_page_set_->push_back(page); }

    inline std::shared_ptr<std::deque<Page*>> get_index_latch_page_set() { return index_latch_page_set_; }
    inline void append_index_latch_page_set(Page* page) { index_latch_page_set_->push_back(page); }

    inline std::shared_ptr<std::unordered_set<LockDataId>> get_lock_set() { return lock_set_; }

    inline timestamp_t get_read_ts() const { return read_ts_; }
    inline timestamp_t get_commit_ts() const { return commit_ts_; }
    inline void set_read_ts(timestamp_t read_ts) { read_ts_ = read_ts; }
    inline void set_commit_ts(timestamp_t commit_ts) { commit_ts_ = commit_ts; }
    /** 修改现有的撤销日志 */
    inline auto ModifyUndoLog(int log_idx, UndoLog new_log) {
        std::scoped_lock<std::mutex> lck(latch_);
        undo_logs_[log_idx] = std::move(new_log);
      }

    /** @return 此事务中撤销日志的索引 */
    inline auto AppendUndoLog(UndoLog log) -> UndoLink {
        std::scoped_lock<std::mutex> lck(latch_);
        undo_logs_.emplace_back(std::move(log));
        return {txn_id_, static_cast<int>(undo_logs_.size() - 1)};
      }
    inline auto GetUndoLog(size_t log_id) -> UndoLog {
        std::scoped_lock<std::mutex> lck(latch_);
        return undo_logs_[log_id];
      }

    /** @return 撤销日志的数量 */
    inline auto GetUndoLogNum() -> size_t {
        std::scoped_lock<std::mutex> lck(latch_);
        return undo_logs_.size();
      }

    template<typename Modifier>
    inline void ModifyUndoLog(size_t log_idx, Modifier&& modifier) {
        std::scoped_lock<std::mutex> lck(latch_);
        if (log_idx < undo_logs_.size()) {
            modifier(undo_logs_[log_idx]);
        }
    }
    
    /**
     * @brief 设置指定撤销日志的时间戳
     * @param log_idx 撤销日志索引  
     * @param timestamp 新的时间戳
     */
    inline void SetUndoLogTimestamp(size_t log_idx, timestamp_t timestamp) {
        std::scoped_lock<std::mutex> lck(latch_);
        if (log_idx < undo_logs_.size()) {
            undo_logs_[log_idx].ts_ = timestamp;
        }
    }
        /**
     * @brief 获取或创建事务的ReadView
     * @param txn_mgr TransactionManager指针，用于获取活跃事务信息
     * @return std::shared_ptr<ReadView> 事务的ReadView
     */
    std::shared_ptr<ReadView> GetReadView(TransactionManager* txn_mgr);

    /**
     * @brief 强制创建新的ReadView（用于RC隔离级别）
     * @param txn_mgr TransactionManager指针
     * @return std::shared_ptr<ReadView> 新创建的ReadView
     */
    std::shared_ptr<ReadView> CreateFreshReadView(TransactionManager* txn_mgr);


    /**
     * @brief 设置ReadView（用于测试或特殊场景）
     * @param read_view 要设置的ReadView
     */
    void SetReadView(std::shared_ptr<ReadView> read_view) {
        std::lock_guard<std::mutex> lock(read_view_mutex_);
        read_view_ = read_view;
        read_view_created_ = true;
    }

    /**
     * @brief 检查是否已创建ReadView
     * @return bool 是否已创建ReadView
     */
    bool HasReadView() const {
        std::lock_guard<std::mutex> lock(read_view_mutex_);
        return read_view_created_ && read_view_ != nullptr;
    }

    /**
     * @brief 清除ReadView（用于事务结束时清理）
     */
    void ClearReadView() {
        std::lock_guard<std::mutex> lock(read_view_mutex_);
        read_view_.reset();
        read_view_created_ = false;
    }

    /**
     * @brief 获取当前ReadView（不创建新的）
     * @return std::shared_ptr<ReadView> 当前ReadView，可能为nullptr
     */
    std::shared_ptr<ReadView> GetCurrentReadView() const {
        std::lock_guard<std::mutex> lock(read_view_mutex_);
        return read_view_;
    }
    size_t get_new_delete_count() const {
        return new_delete_count_;
    }

    void add_new_delete_count(size_t count) {
        new_delete_count_ += count;
    }

    void clean_new_delete_count() {
        new_delete_count_ = 0;
    }
  private:
    std::shared_ptr<ReadView> CreateReadView(TransactionManager* txn_mgr);
    bool txn_mode_;                   // 用于标识当前事务为显式事务还是单条SQL语句的隐式事务
    TransactionState state_;          // 事务状态
    IsolationLevel isolation_level_;  // 事务的隔离级别，默认隔离级别为可串行化
    std::thread::id thread_id_;       // 当前事务对应的线程id
    lsn_t prev_lsn_;                  // 当前事务执行的最后一条操作对应的lsn，用于系统故障恢复
    txn_id_t txn_id_;                 // 事务的ID，唯一标识符
    timestamp_t start_ts_;            // 事务的开始时间戳

    std::shared_ptr<std::deque<WriteRecord *>> write_set_;  // 事务包含的所有写操作
    std::shared_ptr<std::unordered_set<LockDataId>> lock_set_;  // 事务申请的所有锁
    std::shared_ptr<std::deque<Page*>> index_latch_page_set_;          // 维护事务执行过程中加锁的索引页面
    std::shared_ptr<std::deque<Page*>> index_deleted_page_set_;    // 维护事务执行过程中删除的索引页面

  std::atomic<timestamp_t> read_ts_{0};
  /** 提交时间戳 */
  std::atomic<timestamp_t> commit_ts_{INVALID_TS};
  /**
  * @brief 存储撤销日志。
  * 其他撤销日志/表堆将存储 (txn_id, index) 对，因此只能向此vector中追加内容或就地更新内容，而不能删除任何内容。
  */
  std::vector<UndoLog> undo_logs_;
  /** 用于访问事务级撤销日志的锁。 */
  std::mutex latch_;
    /** ReadView相关成员 */
  std::shared_ptr<ReadView> read_view_;     // 事务的ReadView
  bool read_view_created_{false};           // 是否已创建ReadView
  mutable std::mutex read_view_mutex_;      // 保护ReadView创建的互斥锁

  size_t new_delete_count_ = 0;  // 记录新删除的数量，用于事务提交时的清理

};
