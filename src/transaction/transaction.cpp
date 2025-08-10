#include "transaction.h"
#include "transaction_manager.h"  // 在.cpp文件中包含完整定义

std::shared_ptr<ReadView> Transaction::GetReadView(TransactionManager* txn_mgr) {
    std::lock_guard<std::mutex> lock(read_view_mutex_);
    
    // 如果已经创建了ReadView，直接返回（RR隔离级别）
    if (read_view_created_ && read_view_ != nullptr) {
        return read_view_;
    }
    // 如果没有ReadView且提供了txn_mgr，则创建一个
    if (txn_mgr != nullptr) {
        read_view_ = CreateReadView(txn_mgr);
        read_view_created_ = true;
        return read_view_;
    }
    
    return nullptr;
}

std::shared_ptr<ReadView> Transaction::CreateFreshReadView(TransactionManager* txn_mgr) {
    std::lock_guard<std::mutex> lock(read_view_mutex_);
    
    // 强制创建新的ReadView
    read_view_ = CreateReadView(txn_mgr);
    read_view_created_ = true;
    
    return read_view_;
}

std::shared_ptr<ReadView> Transaction::CreateReadView(TransactionManager* txn_mgr) {
    std::lock_guard<std::mutex> lock(read_view_mutex_);
    // 获取当前活跃事务列表
    std::vector<txn_id_t> active_txns = txn_mgr->GetActiveTransactionIds();
    
    // 获取下一个事务ID
    txn_id_t next_txn_id = txn_mgr->GetNextTransactionId();
    
    // 创建ReadView
    return ReadView::CreateReadView(txn_id_, active_txns, next_txn_id);
}