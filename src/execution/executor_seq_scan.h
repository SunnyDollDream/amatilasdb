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

// 声明全局变量
extern std::unique_ptr<TransactionManager> txn_manager;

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
    std::unique_ptr<RmRecord> record_;           // 当前记录

    SmManager *sm_manager_;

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
        for (const auto &cond : conds)
        {
            if (!check_con(cond, record, cols_meta))
                return false;
        }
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
            rid_ = scan_->rid();
            auto rec = getVisibleRecord(rid_);
            
            if (rec != nullptr && check_cons(fed_conds_, rec.get(), cols_))
            {
                rid_ = scan_->rid();
                record_ = std::move(rec);  // 保存当前记录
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
            rid_ = scan_->rid();
            auto rec = getVisibleRecord(rid_);
        
            if (rec != nullptr && check_cons(fed_conds_, rec.get(), cols_))
            {
                record_ = std::move(rec);  // 保存当前记录
                rid_ = scan_->rid();
                break;
            }
            scan_->next();
        }
    }

    std::unique_ptr<RmRecord> Next() override
    {
        if (scan_->is_end() || !record_) {
            return nullptr;
        }
        
        // 返回当前位置的可见记录
        return std::make_unique<RmRecord>(*record_);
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

        std::unique_ptr<RmRecord> getVisibleRecord(const Rid& rid) {
        // if (context_->txn_->get_txn_mode() && txn_manager != nullptr) {
        // 使用ReadView接口进行可见性检查
        auto read_view = context_->txn_->GetReadView(txn_manager.get());
        auto version_link = txn_manager->GetVersionLink(rid);
        if(!version_link ){// 没有版本链，可能是从磁盘中加载来的，返回基础记录
            return fh_->get_record(rid, context_);  
        }
        if (read_view->IsVisible(version_link->last_txn_id_)) {
            // 记录可见，返回当前版本
            return version_link->last_is_deleted_? nullptr : fh_->get_record(rid, context_);
        }

        auto visibility_result = txn_manager->GetTupleVisibility(rid, context_->txn_);
        
        if (!visibility_result.is_visible) {
            return nullptr;  // 记录不可见
        }
        
        if (visibility_result.is_current_txn_version) {
            // 当前事务的修改，读取当前版本
            return fh_->get_record(rid, context_);
        }
        
        if (visibility_result.visible_record.has_value()) {
            // 返回历史可见版本
            return std::make_unique<RmRecord>(*visibility_result.visible_record);
        }
        
        // 基础版本
        return fh_->get_record(rid, context_);
        // } else {
        //     // 非事务模式，直接读取
        //     return fh_->get_record(rid, context_);
        // }
    }
};