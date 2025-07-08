/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#pragma once

#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "../index/ix.h"
#include "../system/sm.h"
#include <unordered_set>

class SemiJoinExecutor : public AbstractExecutor
{
private:
    std::unique_ptr<AbstractExecutor> left_;  // 左表（主表）
    std::unique_ptr<AbstractExecutor> right_; // 右表（用于匹配的表）
    size_t len_;                              // 结果记录的长度（只包含左表）
    std::vector<ColMeta> cols_;               // 结果记录的字段（只包含左表）

    std::vector<Condition> fed_conds_; // join条件
    bool left_end_;
    
public:
    SemiJoinExecutor(std::unique_ptr<AbstractExecutor> left, std::unique_ptr<AbstractExecutor> right,
                     std::vector<Condition> conds)
    {
        left_ = std::move(left);
        right_ = std::move(right);
        
        // 检查左右表tupleLen是否为0
        if (left_->tupleLen() == 0 || right_->tupleLen() == 0)
        {
            throw InternalError("SemiJoinExecutor::Constructor Error: left tupleLen=" + std::to_string(left_->tupleLen()) + ", right tupleLen=" + std::to_string(right_->tupleLen()));
        }
        
        // Semi Join只返回左表的列
        len_ = left_->tupleLen();
        cols_ = left_->cols();
        
        left_end_ = false;
        fed_conds_ = std::move(conds);
    }

    void beginTuple() override;
    void nextTuple() override;
    std::unique_ptr<RmRecord> Next() override;
    
    bool findMatchForCurrentLeft();
    bool check_conds(RmRecord *left_rec, RmRecord *right_rec);
    bool check_cond(RmRecord *left_rec, RmRecord *right_rec, const Condition &cond);
    bool evaluate_compare(char *left_data, char *right_data, ColType left_type, ColType right_type, int left_len, int right_len, CompOp op);
    ColMeta *get_col(const std::vector<ColMeta> &rec_cols, const TabCol &target);
    
    size_t tupleLen() const override;
    const std::vector<ColMeta> &cols() const override;
    std::string getType() override;
    bool is_end() const override;
    Rid &rid() override;
};