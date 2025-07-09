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

#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include "transaction/transaction_manager.h"

class SeqScanExecutor : public AbstractExecutor
{
private:
    std::string tab_name_;             // 表的名称
    std::vector<Condition> conds_;     // scan的条件
    RmFileHandle *fh_;                 // 表的数据文件句柄
    std::vector<ColMeta> cols_;        // scan后生成的记录的字段
    size_t len_;                       // scan后生成的每条记录的长度
    std::vector<Condition> fed_conds_; // 同conds_，两个字段相同

    Rid rid_;

    std::unique_ptr<RecScan> scan_; // table_iterator

    SmManager *sm_manager_;

    // MVCC: 获取对当前事务可见的记录版本
    std::unique_ptr<RmRecord> GetVisibleRecord(const Rid& rid) {
        // 如果不是MVCC模式，直接返回当前记录
        if (context_->txn_mgr_->get_concurrency_mode() != ConcurrencyMode::MVCC) {
            return fh_->get_record(rid, context_);
        }
        
        auto txn = context_->txn_;
        auto txn_mgr = context_->txn_mgr_;
        
        // 获取当前记录
        auto current_record = fh_->get_record(rid, context_);
        
        // 获取版本链信息
        auto version_link = txn_mgr->GetVersionLink(rid, tab_name_);
        if (!version_link.has_value()) {
            // 没有版本链，直接返回当前记录
            printf("[DEBUG] No version link for rid (%d,%d), returning current record\n", rid.page_no, rid.slot_no);
            return current_record;
        }
        
        printf("[DEBUG] GetVisibleRecord: txn_id=%ld, read_ts=%ld, rid=(%d,%d), in_progress=%s\n", 
               txn->get_transaction_id(), txn->get_read_ts(), rid.page_no, rid.slot_no, 
               version_link->in_progress_ ? "true" : "false");
        // 检查当前记录是否可见
        if (version_link->in_progress_) {
            // 记录正在被修改中，检查是否是当前事务修改的
            auto undo_link = version_link->prev_;
            if (undo_link.IsValid()) {
                printf("[DEBUG] Record in progress by txn_id=%ld, current txn_id=%ld\n", 
                       undo_link.prev_txn_, txn->get_transaction_id());
                if (undo_link.prev_txn_ == txn->get_transaction_id()) {
                    // 是当前事务修改的，返回当前记录
                    printf("[DEBUG] Same transaction, returning current record\n");
                    return current_record;
                } else {
                    // 是其他事务修改的，需要找到可见版本
                    printf("[DEBUG] Different transaction, finding visible version from undo chain\n");
                    return GetVisibleVersionFromUndoChain(rid, undo_link, current_record.get());
                }
            }
        }
        
        // 记录已提交，检查提交时间戳
        auto undo_link = version_link->prev_;
        if (undo_link.IsValid()) {
            auto undo_log = txn_mgr->GetUndoLogOptional(undo_link);
            if (undo_log.has_value()) {
                printf("[DEBUG] Committed record, checking timestamp. Undo log ts=%ld, read_ts=%ld, txn_id=%ld\n", 
                       undo_log->ts_, txn->get_read_ts(), txn->get_transaction_id());
                if (undo_log->ts_ > txn->get_read_ts()) {
                    // 提交时间戳大于读时间戳，需要找到可见版本
                    printf("[DEBUG] Timestamp too new for txn %ld, finding visible version from undo chain\n", txn->get_transaction_id());
                    return GetVisibleVersionFromUndoChain(rid, undo_link, current_record.get());
                } else {
                    printf("[DEBUG] Timestamp OK for txn %ld, returning current record\n", txn->get_transaction_id());
                }
            }
        }
        
        printf("[DEBUG] Returning current record\n");
        return current_record;
    }
    
    // MVCC: 从undo链中获取可见版本
    std::unique_ptr<RmRecord> GetVisibleVersionFromUndoChain(const Rid& rid, UndoLink undo_link, RmRecord* current_record) {
        auto txn = context_->txn_;
        auto txn_mgr = context_->txn_mgr_;
        
        // 创建当前记录的副本用于回放
        auto visible_record = std::make_unique<RmRecord>(len_);
        memcpy(visible_record->data, current_record->data, len_);
        
        // 沿着undo链回放，直到找到可见版本
        while (undo_link.IsValid()) {
            auto undo_log_opt = txn_mgr->GetUndoLogOptional(undo_link);
            if (!undo_log_opt.has_value()) {
                break;
            }
            
            auto& undo_log = undo_log_opt.value();
            
            printf("[DEBUG] In Undo Chain: undo_log.ts_=%ld, txn->read_ts_=%ld\n", undo_log.ts_, txn->get_read_ts());
            // 检查这个版本是否可见
            if (undo_log.ts_ <= txn->get_read_ts()) {
                // 这个版本可见，停止回放
                printf("[DEBUG] Found visible version in undo chain, breaking.\n");
                break;
            }
            
            // 回放这个undo log
            if (undo_log.is_deleted_) {
                // 这是一个删除操作的undo，表示原来记录存在
                // 继续向前查找
            } else {
                // 这是一个更新操作的undo，恢复字段值
                for (size_t i = 0; i < undo_log.modified_fields_.size() && i < cols_.size(); ++i) {
                    if (undo_log.modified_fields_[i] && i < undo_log.tuple_.size()) {
                        auto& col = cols_[i];
                        memcpy(visible_record->data + col.offset, 
                               undo_log.tuple_[i].raw->data, 
                               col.len);
                    }
                }
            }
            
            // 移动到下一个undo log
            undo_link = undo_log.prev_version_;
        }
        
        return visible_record;
    }

public:
    SeqScanExecutor(SmManager *sm_manager, std::string tab_name, std::vector<Condition> conds, Context *context)
    {
        sm_manager_ = sm_manager;
        tab_name_ = std::move(tab_name);
        conds_ = std::move(conds);
        TabMeta &tab = sm_manager_->db_.get_table(tab_name_);
        fh_ = sm_manager_->fhs_.at(tab_name_).get();
        cols_ = tab.cols;
        len_ = cols_.back().offset + cols_.back().len;

        context_ = context;

        fed_conds_ = conds_;
    }


    //2t
    // 检查所有条件是否满足
    bool check_cons(const std::vector<Condition> &conds, const RmRecord *record, const std::vector<ColMeta> &cols_meta)
    {
        printf("[DEBUG] check_cons is called\n");
        for (const auto &cond : conds)
        {
            if (!check_con(cond, record, cols_meta)) {
                printf("[DEBUG] check_cons returns false\n");
                return false;
            }
        }
        printf("[DEBUG] check_cons returns true\n");
        return true;
    }

    // 检查单个条件是否满足
    bool check_con(const Condition &cond, const RmRecord *record, const std::vector<ColMeta> &cols_meta)
    {
        auto left_col = get_col(cols_meta, cond.lhs_col);
        char *left_data = record->data + left_col->offset;
        char *right_data;
        ColType data_type;

        if (cond.is_rhs_val)
        {
            right_data = cond.rhs_val.raw->data;
            data_type = cond.rhs_val.type;
        }
        else
        {
            auto right_col = get_col(cols_meta, cond.rhs_col);
            right_data = record->data + right_col->offset;
            data_type = right_col->type;
        }

        char left_copy[left_col->len];
        char right_copy[left_col->len];
        memcpy(left_copy, left_data, left_col->len);
        memcpy(right_copy, right_data, left_col->len);

        if (left_col->type != data_type)
        {
            throw IncompatibleTypeError(coltype2str(left_col->type), coltype2str(data_type));
        }

        int cmp = ix_compare(left_copy, right_copy, data_type, left_col->len);
        switch (cond.op)
        {
        case OP_EQ:
            return cmp == 0;
        case OP_NE:
            return cmp != 0;
        case OP_LT:
            return cmp < 0;
        case OP_GT:
            return cmp > 0;
        case OP_LE:
            return cmp <= 0;
        case OP_GE:
            return cmp >= 0;
        default:
            throw InternalError("未知操作符");
        }
    }

    void beginTuple() override
    {
        scan_ = std::make_unique<RmScan>(fh_);
        while (!scan_->is_end())
        {
            auto rec = GetVisibleRecord(scan_->rid());
            if (rec != nullptr && check_cons(fed_conds_, rec.get(), cols_))
            {
                rid_ = scan_->rid();
                break;
            }
            scan_->next();
        }
    }

    void nextTuple() override
    {
        scan_->next();
        while (!scan_->is_end())
        {
            auto rec = GetVisibleRecord(scan_->rid());
            if (rec != nullptr && check_cons(fed_conds_, rec.get(), cols_))
            {
                rid_ = scan_->rid();
                break;
            }
            scan_->next();
        }
    }

    std::unique_ptr<RmRecord> Next() override
    {
        return GetVisibleRecord(rid_);
    }

    size_t tupleLen() const override
    {
        return len_;
    }

    const std::vector<ColMeta> &cols() const override { return cols_; }

    std::string getType() override
    {
        return "SeqScanExecutor";
    }

    bool is_end() const override
    {
        return scan_->is_end();
    }

    ColMeta get_col_offset(const TabCol &target) override
    {
        auto pos = get_col(cols(), target);
        return *pos;
    }

    Rid &rid() override { return rid_; }
};