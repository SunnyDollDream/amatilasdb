/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "executor_aggregate.h"
#include <map>
#include <sstream>
#include <climits>
#include <algorithm>
#include <limits>

void AggregateExecutor::computeAggregates() {
    std::map<std::string, std::map<std::string, Value>> groups;
    std::map<std::string, std::vector<Value>> group_agg_values;
    std::map<std::string, std::vector<int>> group_counts;
    
    prev_->beginTuple();
    
    // Collect all records and group them
    while (!prev_->is_end()) {
        auto record = prev_->Next();
        if (!record) break;
        
        std::string group_key;
        if (has_group_by_) {
            group_key = getGroupKey(*record);
        } else {
            group_key = "__all__"; // Single group for non-GROUP BY queries
        }
        
        // Initialize group if not exists
        if (groups.find(group_key) == groups.end()) {
            groups[group_key] = std::map<std::string, Value>();
            group_agg_values[group_key] = std::vector<Value>(agg_exprs_.size());
            group_counts[group_key] = std::vector<int>(agg_exprs_.size(), 0);
            
            // Initialize aggregate values
            for (size_t i = 0; i < agg_exprs_.size(); i++) {
                auto& agg_expr = agg_exprs_[i];
                switch (agg_expr->aggType) {
                    case ast::AggFuncType::COUNT_ALL:
                    case ast::AggFuncType::COUNT:
                        group_agg_values[group_key][i].set_int(0);
                        break;
                    case ast::AggFuncType::SUM:
                    case ast::AggFuncType::AVG:
                        // 根据目标列的类型初始化
                        if (!agg_expr->col_name.empty() && agg_expr->col_name != "*") {
                            TabCol target_col = {agg_expr->tab_name, agg_expr->col_name};
                            ColMeta col_meta = prev_->get_col_offset(target_col);
                            if (col_meta.type == TYPE_FLOAT) {
                                group_agg_values[group_key][i].set_float(0.0f);
                            } else {
                                group_agg_values[group_key][i].set_int(0);
                            }
                        } else {
                            group_agg_values[group_key][i].set_int(0);
                        }
                        break;
                    case ast::AggFuncType::MAX:
                        if (!agg_expr->col_name.empty() && agg_expr->col_name != "*") {
                            TabCol target_col = {agg_expr->tab_name, agg_expr->col_name};
                            ColMeta col_meta = prev_->get_col_offset(target_col);
                            if (col_meta.type == TYPE_FLOAT) {
                                group_agg_values[group_key][i].set_float(-std::numeric_limits<float>::infinity());
                            } else {
                                group_agg_values[group_key][i].set_int(INT_MIN);
                            }
                        } else {
                            group_agg_values[group_key][i].set_int(INT_MIN);
                        }
                        break;
                    case ast::AggFuncType::MIN:
                        if (!agg_expr->col_name.empty() && agg_expr->col_name != "*") {
                            TabCol target_col = {agg_expr->tab_name, agg_expr->col_name};
                            ColMeta col_meta = prev_->get_col_offset(target_col);
                            if (col_meta.type == TYPE_FLOAT) {
                                group_agg_values[group_key][i].set_float(std::numeric_limits<float>::infinity());
                            } else {
                                group_agg_values[group_key][i].set_int(INT_MAX);
                            }
                        } else {
                            group_agg_values[group_key][i].set_int(INT_MAX);
                        }
                        break;
                }
            }
        }
        
        // Process each aggregate expression
        for (size_t i = 0; i < agg_exprs_.size(); i++) {
            auto& agg_expr = agg_exprs_[i];
            
            if (agg_expr->aggType == ast::AggFuncType::COUNT || agg_expr->aggType == ast::AggFuncType::COUNT_ALL) {
                if (agg_expr->aggType == ast::AggFuncType::COUNT_ALL) {
                    // COUNT(*)
                    int current_count = group_agg_values[group_key][i].int_val;
                    group_agg_values[group_key][i].set_int(current_count + 1);
                } else {
                    // COUNT(column) - count non-null values
                    // For simplicity, assume all values are non-null
                    int current_count = group_agg_values[group_key][i].int_val;
                    group_agg_values[group_key][i].set_int(current_count + 1);
                }
            } else {
                // Get column value for other aggregates
                if (agg_expr->col_name.empty() || agg_expr->col_name == "*") continue;
                
                // Find column in record and extract actual value
                TabCol target_col = {agg_expr->tab_name, agg_expr->col_name};
                ColMeta col_meta = prev_->get_col_offset(target_col);
                Value col_value;
                
                // Extract value from record based on column type and offset
                char* data_ptr = record->data + col_meta.offset;
                switch (col_meta.type) {
                    case TYPE_INT:
                        col_value.set_int(*(int*)data_ptr);
                        break;
                    case TYPE_FLOAT:
                        col_value.set_float(*(float*)data_ptr);
                        break;
                    case TYPE_STRING:
                        col_value.set_str(std::string(data_ptr, col_meta.len));
                        break;
                    default:
                        col_value.set_int(0);
                        break;
                }
                
                switch (agg_expr->aggType) {
                    case ast::AggFuncType::SUM:
                    case ast::AggFuncType::AVG: {
                        if (col_meta.type == TYPE_FLOAT) {
                            float current_sum = group_agg_values[group_key][i].float_val;
                            group_agg_values[group_key][i].set_float(current_sum + col_value.float_val);
                        } else {
                            int current_sum = group_agg_values[group_key][i].int_val;
                            group_agg_values[group_key][i].set_int(current_sum + col_value.int_val);
                        }
                        group_counts[group_key][i]++;
                        break;
                    }
                    case ast::AggFuncType::MAX: {
                        if (col_meta.type == TYPE_FLOAT) {
                            float current_max = group_agg_values[group_key][i].float_val;
                            if (col_value.float_val > current_max) {
                                group_agg_values[group_key][i] = col_value;
                            }
                        } else {
                            int current_max = group_agg_values[group_key][i].int_val;
                            if (col_value.int_val > current_max) {
                                group_agg_values[group_key][i] = col_value;
                            }
                        }
                        break;
                    }
                    case ast::AggFuncType::MIN: {
                        if (col_meta.type == TYPE_FLOAT) {
                            float current_min = group_agg_values[group_key][i].float_val;
                            if (col_value.float_val < current_min) {
                                group_agg_values[group_key][i] = col_value;
                            }
                        } else {
                            int current_min = group_agg_values[group_key][i].int_val;
                            if (col_value.int_val < current_min) {
                                group_agg_values[group_key][i] = col_value;
                            }
                        }
                        break;
                    }
                    default:
                        break;
                }
            }
        }
        
        prev_->nextTuple();
    }
    
    // Convert aggregated results to records
    for (auto& group_pair : groups) {
        const std::string& group_key = group_pair.first;
        
        // Check HAVING condition if exists
        if (has_having_ && !evaluateHaving(group_pair.second)) {
            continue;
        }
        
        // Create result record - 需要根据实际列类型计算大小
        size_t record_size = 0;
        if (has_group_by_) {
            for (size_t i = 0; i < group_by_cols_.size(); i++) {
                record_size += sizeof(int); // 简化处理，假设group by列都是int
            }
        }
        for (size_t i = 0; i < agg_exprs_.size(); i++) {
            auto& agg_expr = agg_exprs_[i];
            if (agg_expr->aggType == ast::AggFuncType::COUNT || agg_expr->aggType == ast::AggFuncType::COUNT_ALL) {
                record_size += sizeof(int);
            } else if (!agg_expr->col_name.empty() && agg_expr->col_name != "*") {
                TabCol target_col = {agg_expr->tab_name, agg_expr->col_name};
                ColMeta col_meta = prev_->get_col_offset(target_col);
                if (col_meta.type == TYPE_FLOAT) {
                    record_size += sizeof(float);
                } else {
                    record_size += sizeof(int);
                }
            } else {
                record_size += sizeof(int);
            }
        }
        
        RmRecord result_record(record_size);
        char* data = result_record.data;
        size_t offset = 0;
        
        // Add group by columns first
        if (has_group_by_) {
            for (size_t i = 0; i < group_by_cols_.size(); i++) {
                // Simplified - write integer value
                int value = 1; // Placeholder
                memcpy(data + offset, &value, sizeof(int));
                offset += sizeof(int);
            }
        }
        
        // Add aggregate results
        for (size_t i = 0; i < agg_exprs_.size(); i++) {
            auto& agg_expr = agg_exprs_[i];
            
            if (agg_expr->aggType == ast::AggFuncType::AVG) {
                // Calculate average
                int count = group_counts[group_key][i];
                if (count > 0) {
                    if (group_agg_values[group_key][i].type == TYPE_FLOAT) {
                        float sum = group_agg_values[group_key][i].float_val;
                        float avg = sum / count;
                        memcpy(data + offset, &avg, sizeof(float));
                        offset += sizeof(float);
                    } else {
                        int sum = group_agg_values[group_key][i].int_val;
                        int avg = sum / count;
                        memcpy(data + offset, &avg, sizeof(int));
                        offset += sizeof(int);
                    }
                } else {
                    if (group_agg_values[group_key][i].type == TYPE_FLOAT) {
                        float zero = 0.0f;
                        memcpy(data + offset, &zero, sizeof(float));
                        offset += sizeof(float);
                    } else {
                        int zero = 0;
                        memcpy(data + offset, &zero, sizeof(int));
                        offset += sizeof(int);
                    }
                }
            } else {
                // 其他聚合函数直接写入结果
                if (group_agg_values[group_key][i].type == TYPE_FLOAT) {
                    float result_value = group_agg_values[group_key][i].float_val;
                    memcpy(data + offset, &result_value, sizeof(float));
                    offset += sizeof(float);
                } else {
                    int result_value = group_agg_values[group_key][i].int_val;
                    memcpy(data + offset, &result_value, sizeof(int));
                    offset += sizeof(int);
                }
            }
        }
        
        result_records_.push_back(result_record);
    }
}

std::string AggregateExecutor::getGroupKey(const RmRecord& record) {
    if (!has_group_by_) {
        return "__all__";
    }
    
    std::stringstream ss;
    for (size_t i = 0; i < group_by_cols_.size(); i++) {
        if (i > 0) ss << "|";
        
        // Extract actual column value for grouping
        auto& group_col = group_by_cols_[i];
        TabCol target_col = {group_col->tab_name, group_col->col_name};
        ColMeta col_meta = prev_->get_col_offset(target_col);
        
        char* data_ptr = record.data + col_meta.offset;
        switch (col_meta.type) {
            case TYPE_INT:
                ss << *(int*)data_ptr;
                break;
            case TYPE_FLOAT:
                ss << *(float*)data_ptr;
                break;
            case TYPE_STRING:
                ss << std::string(data_ptr, col_meta.len);
                break;
            default:
                ss << "0";
                break;
        }
    }
    return ss.str();
}

bool AggregateExecutor::evaluateHaving(const std::map<std::string, Value>& group_values) {
    // Simplified HAVING evaluation
    // Should evaluate having_conds_ against group_values
    return true;
}