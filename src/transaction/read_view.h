#pragma once

#include <vector>
#include <memory>
#include <algorithm>
#include "../common/config.h"
#include "txn_defs.h"

/**
 * @brief 标准ReadView实现，符合MySQL InnoDB的MVCC可见性规则
 * 
 * ReadView用于实现事务的快照隔离，包含四个关键字段：
 * - creator_trx_id_: 创建视图的事务ID
 * - m_ids_: 活跃事务ID列表（快照时刻未提交的事务）
 * - min_trx_id_: 最小活跃事务ID
 * - max_trx_id_: 下一个将要分配的事务ID
 */
class ReadView {
public:
    /** 创建视图的事务ID */
    txn_id_t creator_trx_id_;
    
    /** 活跃事务ID列表（快照时刻未提交的事务） */
    std::vector<txn_id_t> m_ids_;
    
    /** 最小活跃事务ID */
    txn_id_t min_trx_id_;
    
    /** 下一个将要分配的事务ID */
    txn_id_t max_trx_id_;

public:
    /**
     * @brief 构造函数
     * @param creator_id 创建视图的事务ID
     * @param active_txns 活跃事务ID列表
     * @param next_txn_id 下一个事务ID
     */
    ReadView(txn_id_t creator_id, 
             const std::vector<txn_id_t>& active_txns,
             txn_id_t next_txn_id)
        : creator_trx_id_(creator_id), 
          m_ids_(active_txns), 
          max_trx_id_(next_txn_id) {
        
        // 计算最小活跃事务ID
        if (m_ids_.empty()) {
            min_trx_id_ = max_trx_id_;
        } else {
            // 对活跃事务列表排序，便于后续查找
            std::sort(m_ids_.begin(), m_ids_.end());
            min_trx_id_ = m_ids_.front();
        }
    }

    /**
     * @brief 标准MVCC可见性判断规则
     * @param trx_id 待检查的事务ID
     * @return bool 该事务的修改是否对当前ReadView可见
     * 
     * 可见性规则：
     * 1. 当前事务自己修改的数据，始终可见
     * 2. 在ReadView创建之前已提交的事务修改的数据，可见
     * 3. ReadView创建之后才开始的事务修改的数据，不可见
     * 4. 介于min_trx_id和max_trx_id之间的事务：
     *    - 在活跃列表中 → 不可见（未提交）
     *    - 不在活跃列表中 → 可见（已提交）
     */
    bool IsVisible(txn_id_t trx_id) const {
        // 规则1：当前事务自己修改的数据，始终可见
        if (trx_id == creator_trx_id_) {
            return true;
        }
        
        // 规则2：在ReadView创建之前已提交的事务
        if (trx_id < min_trx_id_) {
            return true;  // 可见
        }
        
        // 规则3：ReadView创建之后才开始的事务
        if (trx_id >= max_trx_id_) {
            return false;  // 不可见
        }
        
        // 规则4：介于min_trx_id和max_trx_id之间的事务
        // 使用二分查找检查是否在活跃事务列表中
        bool is_active = std::binary_search(m_ids_.begin(), m_ids_.end(), trx_id);
        
        if (is_active) {
            return false;  // 在活跃列表中，未提交，不可见
        } else {
            return true;   // 不在活跃列表中，已提交，可见
        }
    }

    /**
     * @brief 创建ReadView的工厂方法
     * @param creator_id 创建视图的事务ID
     * @param active_txns 活跃事务ID列表
     * @param next_txn_id 下一个事务ID
     * @return std::shared_ptr<ReadView> ReadView智能指针
     */
    static std::shared_ptr<ReadView> CreateReadView(
        txn_id_t creator_id, 
        const std::vector<txn_id_t>& active_txns,
        txn_id_t next_txn_id) {
        
        return std::make_shared<ReadView>(creator_id, active_txns, next_txn_id);
    }

    /**
     * @brief 获取活跃事务数量
     * @return size_t 活跃事务数量
     */
    size_t GetActiveTransactionCount() const {
        return m_ids_.size();
    }

    /**
     * @brief 检查是否有活跃事务
     * @return bool 是否存在活跃事务
     */
    bool HasActiveTransactions() const {
        return !m_ids_.empty();
    }

    /**
     * @brief 调试用：打印ReadView信息
     * @return std::string ReadView的字符串表示
     */
    std::string ToString() const {
        std::string result = "ReadView{creator=" + std::to_string(creator_trx_id_) +
                           ", min=" + std::to_string(min_trx_id_) +
                           ", max=" + std::to_string(max_trx_id_) +
                           ", active_txns=[";
        
        for (size_t i = 0; i < m_ids_.size(); ++i) {
            if (i > 0) result += ",";
            result += std::to_string(m_ids_[i]);
        }
        result += "]}";
        return result;
    }
};