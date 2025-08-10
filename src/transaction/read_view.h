#pragma once

#include <vector>
#include <memory>
#include <algorithm>
#include "../common/config.h"
#include "txn_defs.h"

/**
 * @brief Standard ReadView implementation following MySQL InnoDB MVCC visibility rules
 * 
 * ReadView is used to implement snapshot isolation for transactions, containing four key fields:
 * - creator_trx_id_: Transaction ID that created this view
 * - m_ids_: Active transaction ID list (uncommitted transactions at snapshot time)
 * - min_trx_id_: Minimum active transaction ID
 * - max_trx_id_: Next transaction ID to be allocated
 */
class ReadView {
public:
    /** Transaction ID that created this view */
    txn_id_t creator_trx_id_;
    
    /** Active transaction ID list (uncommitted transactions at snapshot time) */
    std::vector<txn_id_t> m_ids_;
    
    /** Minimum active transaction ID */
    txn_id_t min_trx_id_;
    
    /** Next transaction ID to be allocated */
    txn_id_t max_trx_id_;

public:
    /**
     * @brief Constructor
     * @param creator_id Transaction ID that created this view
     * @param active_txns Active transaction ID list
     * @param next_txn_id Next transaction ID
     */
    ReadView(txn_id_t creator_id, 
             const std::vector<txn_id_t>& active_txns,
             txn_id_t next_txn_id)
        : creator_trx_id_(creator_id), 
          m_ids_(active_txns), 
          max_trx_id_(next_txn_id) {
        
        // Calculate minimum active transaction ID
        if (m_ids_.empty()) {
            min_trx_id_ = max_trx_id_;
        } else {
            // Sort active transaction list for efficient lookup
            std::sort(m_ids_.begin(), m_ids_.end());
            min_trx_id_ = m_ids_.front();
        }
    }

    /**
     * @brief Check if a transaction ID is visible to this ReadView
     * @param trx_id Transaction ID to check
     * @return true if visible, false otherwise
     * 
     * Visibility rules:
     * 1. If trx_id < min_trx_id, it's committed before snapshot, visible
     * 2. If trx_id >= max_trx_id, it's started after snapshot, invisible
     * 3. If trx_id == creator_trx_id_, it's the same transaction, visible
     * 4. If trx_id in m_ids_, it's active at snapshot time, invisible
     * 5. Otherwise, it's committed before snapshot, visible
     */
    bool IsVisible(txn_id_t trx_id) const {
        // Rule 1: Transaction committed before snapshot
        if (trx_id < min_trx_id_) {
            return true;
        }
        
        // Rule 2: Transaction started after snapshot
        if (trx_id >= max_trx_id_) {
            return false;
        }
        
        // Rule 3: Same transaction
        if (trx_id == creator_trx_id_) {
            return true;
        }
        
        // Rule 4: Check if transaction was active at snapshot time
        // Since m_ids_ is sorted, use binary search for efficiency
        bool is_active = std::binary_search(m_ids_.begin(), m_ids_.end(), trx_id);
        if (is_active) {
            return false;
        }
        
        // Rule 5: Transaction committed before snapshot
        return true;
    }

    /**
     * @brief Factory method to create ReadView
     */
    static std::shared_ptr<ReadView> CreateReadView(
        txn_id_t creator_id, 
        const std::vector<txn_id_t>& active_txns,
        txn_id_t next_txn_id) {
        return std::make_shared<ReadView>(creator_id, active_txns, next_txn_id);
    }

    /**
     * @brief Get number of active transactions
     */
    size_t GetActiveTransactionCount() const {
        return m_ids_.size();
    }

    /**
     * @brief Check if there are any active transactions
     */
    bool HasActiveTransactions() const {
        return !m_ids_.empty();
    }

    /**
     * @brief Convert ReadView to string for debugging
     */
    std::string ToString() const {
        std::string result = "ReadView{creator=" + std::to_string(creator_trx_id_) +
                           ", min=" + std::to_string(min_trx_id_) +
                           ", max=" + std::to_string(max_trx_id_) +
                           ", active=[";
        for (size_t i = 0; i < m_ids_.size(); ++i) {
            if (i > 0) result += ",";
            result += std::to_string(m_ids_[i]);
        }
        result += "]}";
        return result;
    }
};