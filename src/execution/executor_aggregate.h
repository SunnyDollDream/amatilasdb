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
#include "execution_common.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include "parser/ast.h"

class AggregateExecutor : public AbstractExecutor {
private:
    std::unique_ptr<AbstractExecutor> prev_;
    std::vector<ColMeta> cols_;
    std::vector<std::shared_ptr<ast::Col>> agg_exprs_;
    std::vector<std::shared_ptr<ast::Col>> group_by_cols_;
    std::vector<std::shared_ptr<ast::BinaryExpr>> having_conds_;
    bool has_group_by_;
    bool has_having_;
    
    // For aggregation results
    std::vector<RmRecord> result_records_;
    size_t current_index_;
    bool computed_;
    
    // Helper functions
    void computeAggregates();
    bool evaluateHaving(const std::map<std::string, Value>& group_values);
    std::string getGroupKey(const RmRecord& record);
    
public:
    AggregateExecutor(std::unique_ptr<AbstractExecutor> prev,
                     std::vector<std::shared_ptr<ast::Col>> agg_exprs,
                     std::vector<std::shared_ptr<ast::Col>> group_by_cols,
                     std::vector<std::shared_ptr<ast::BinaryExpr>> having_conds,
                     bool has_group_by,
                     bool has_having) {
        prev_ = std::move(prev);
        agg_exprs_ = std::move(agg_exprs);
        group_by_cols_ = std::move(group_by_cols);
        having_conds_ = std::move(having_conds);
        has_group_by_ = has_group_by;
        has_having_ = has_having;
        current_index_ = 0;
        computed_ = false;
        
        // Build output columns metadata
        size_t offset = 0;
        if (has_group_by_) {
            for (auto& col : group_by_cols_) {
                // Add group by columns to output
                ColMeta meta;
                meta.name = col->col_name;
                meta.tab_name = col->tab_name;
                meta.type = ColType::TYPE_INT; // Simplified
                meta.len = sizeof(int);
                meta.offset = offset;
                offset += meta.len;
                cols_.push_back(meta);
            }
        }
        
        for (auto& agg_expr : agg_exprs_) {
            ColMeta meta;
            
            // 如果有别名，使用别名作为列名
            if (!agg_expr->alias.empty()) {
                meta.name = agg_expr->alias;
            } else {
                // 否则使用聚合表达式作为列名
                if (agg_expr->aggType == ast::AggFuncType::COUNT_ALL) {
                    meta.name = "COUNT(*)";
                } else {
                    std::string agg_name;
                    switch (agg_expr->aggType) {
                        case ast::AggFuncType::COUNT_ALL:
                        case ast::AggFuncType::COUNT: agg_name = "COUNT"; break;
                        case ast::AggFuncType::MAX: agg_name = "MAX"; break;
                        case ast::AggFuncType::MIN: agg_name = "MIN"; break;
                        case ast::AggFuncType::SUM: agg_name = "SUM"; break;
                        case ast::AggFuncType::AVG: agg_name = "AVG"; break;
                    }
                    meta.name = agg_name + "(" + agg_expr->col_name + ")";
                }
            }
            meta.tab_name = ""; // 聚合结果没有表名
            
            // 根据聚合函数类型和目标列类型设置结果类型
            if (agg_expr->aggType == ast::AggFuncType::COUNT || agg_expr->aggType == ast::AggFuncType::COUNT_ALL) {
                meta.type = ColType::TYPE_INT;
                meta.len = sizeof(int);
            } else if (!agg_expr->col_name.empty() && agg_expr->col_name != "*") {
                // 对于其他聚合函数，需要根据目标列的类型确定结果类型
                TabCol target_col = {agg_expr->tab_name, agg_expr->col_name};
                ColMeta col_meta = prev_->get_col_offset(target_col);
                if (col_meta.type == TYPE_FLOAT) {
                    meta.type = ColType::TYPE_FLOAT;
                    meta.len = sizeof(float);
                } else {
                    meta.type = ColType::TYPE_INT;
                    meta.len = sizeof(int);
                }
            } else {
                meta.type = ColType::TYPE_INT;
                meta.len = sizeof(int);
            }
            
            meta.offset = offset;
            offset += meta.len;
            cols_.push_back(meta);
        }
    }
    
    void beginTuple() override {
        if (!computed_) {
            computeAggregates();
            computed_ = true;
        }
        current_index_ = 0;
    }
    
    void nextTuple() override {
        current_index_++;
    }
    
    bool is_end() const override {
        return current_index_ >= result_records_.size();
    }
    
    std::unique_ptr<RmRecord> Next() override {
        if (is_end()) {
            return nullptr;
        }
        return std::make_unique<RmRecord>(result_records_[current_index_]);
    }
    
    Rid& rid() override {
        static Rid dummy_rid;
        return dummy_rid;
    }
    
    const std::vector<ColMeta>& cols() const override {
        return cols_;
    }
};