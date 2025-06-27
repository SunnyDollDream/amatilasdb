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

#include <utility>
#include <unordered_map>
#include <map>
#include "execution_defs.h"
#include "execution_common.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include "parser/ast.h"

// 扩展Value类用于聚合计算
struct AggValue : public Value {
    bool minFlag = false;
    bool maxFlag = false;
    std::string colName;

    AggValue(const ColType& t, const char* val, int len) : Value() {
        type = t;
        switch (type) {
        case TYPE_INT:
            assert(len == sizeof(int));
            int_val = *(int*)(val);
            break;
        case TYPE_FLOAT:
            assert(len == sizeof(float));
            float_val = *(float*)(val);
            break;
        case TYPE_STRING:
            str_val = std::string(val, len);
            break;
        default:
            break;
        }
    }

    AggValue() {
        type = TYPE_INT;
        int_val = 0;
        float_val = 0;
        str_val = "";
    }

    size_t get_len() const {
        if (type == TYPE_INT) {
            return sizeof(int);
        } else if (type == TYPE_FLOAT) {
            return sizeof(float);
        } else if (type == TYPE_STRING) {
            return str_val.size();
        } else {
            return 0;
        }
    }

    char* get_data() {
        if (type == TYPE_INT) {
            return (char*)&int_val;
        } else if (type == TYPE_FLOAT) {
            return (char*)&float_val;
        } else if (type == TYPE_STRING) {
            return (char*)str_val.c_str();
        } else {
            return nullptr;
        }
    }
};

// 聚合列元数据
struct AggCol {
    ast::AggFuncType AggType;
    TabCol col;
    std::string alias;
};

struct AggColMeta {
    ast::AggFuncType ag_type;
    ColMeta col;
    std::string alias;
};

// Having条件
struct HavingCondition {
    TabCol lhs_col;
    CompOp op;
    bool is_rhs_val = false;
    TabCol rhs_col;
    Value rhs_val;
    bool is_agg = false;
    ast::AggFuncType ag_type;
    AggColMeta agg_col;
};

// Vector Value哈希器
struct VectorValueHasher {
    std::size_t operator()(const std::vector<Value>& vec) const {
        std::size_t seed = vec.size();
        for(const auto& val : vec) {
            switch(val.type) {
            case TYPE_INT:
                seed ^= std::hash<int>{}(val.int_val) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
                break;
            case TYPE_FLOAT:
                seed ^= std::hash<float>{}(val.float_val) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
                break;
            case TYPE_STRING:
                seed ^= std::hash<std::string>{}(val.str_val) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
                break;
            default:
                break;
            }
        }
        return seed;
    }
};

class AggregateExecutor : public AbstractExecutor {
private:
    std::unique_ptr<AbstractExecutor> prev_;  // 上游执行器
    std::vector<AggColMeta> aggMetas;
    std::vector<AggColMeta> groupByCols;
    std::vector<HavingCondition> havingConds;
    std::unordered_map<std::vector<Value>, std::vector<AggValue>, VectorValueHasher> havingRes;
    std::vector<ColMeta> colMetas;
    std::unordered_map<std::string, char*> dataMap;
    std::unordered_map<std::vector<Value>, std::vector<AggValue>, VectorValueHasher> groupByResults;
    size_t tupleLength;
    std::vector<std::vector<Value>> resultKeys;
    size_t resultIndex;
    Context* context;
    int count0;
    SmManager* sm_manager_;
    bool has_group_by_;
    bool has_having_;
    
    // Helper functions
    void GetCol(AggColMeta &aCol,ColMeta &col) const;
    size_t GetTupleLen(std::vector<AggColMeta> &aggMetas, std::vector<AggColMeta> &groupByCols);
    void ProcessTuple(std::unique_ptr<RmRecord> &tuple);
    void CalculateAggValue(const AggColMeta &aggMeta,AggValue& res);
    void MergeKeyAndResult(std::vector<Value> &key, std::vector<AggValue> &result, std::unique_ptr<RmRecord> &res);
    bool Check_Having_Conditions(const std::vector<Value>& key);
    
public:
    AggregateExecutor(std::unique_ptr<AbstractExecutor> prev,
                     std::vector<std::shared_ptr<ast::Col>> agg_exprs,
                     std::vector<std::shared_ptr<ast::Col>> group_by_cols,
                     std::vector<std::shared_ptr<ast::BinaryExpr>> having_conds,
                     std::vector<std::shared_ptr<ast::Col>> select_cols,
                     bool has_group_by,
                     bool has_having)
        : prev_(std::move(prev)), has_group_by_(has_group_by), has_having_(has_having) {
        
        // 处理group by列
        for (auto& gCol : group_by_cols) {
            AggColMeta aggColMeta;
            TabCol tabCol = {gCol->tab_name, gCol->col_name};
            std::cout << "DEBUG GROUP BY: tab_name='" << tabCol.tab_name << "', col_name='" << tabCol.col_name << "'" << std::endl;
            aggColMeta.col = this->prev_->get_col_offset(tabCol);
            aggColMeta.ag_type = ast::AggFuncType::COUNT; // 占位符
            groupByCols.push_back(aggColMeta);
        }
        
        // 处理聚合列
        for (auto& aggExpr : agg_exprs) {
            AggColMeta aggColMeta;
            aggColMeta.ag_type = aggExpr->aggType;
            aggColMeta.alias = aggExpr->alias;
            
            // 对于COUNT(*)，不需要具体的列信息
            if (aggColMeta.ag_type == ast::AggFuncType::COUNT_ALL) {
                // 为COUNT(*)创建一个虚拟的列元数据
                aggColMeta.col.name = "*";
                aggColMeta.col.tab_name = "";
                aggColMeta.col.type = TYPE_INT;
                aggColMeta.col.len = sizeof(int);
                aggColMeta.col.offset = 0;
            } else {
                // 对于其他聚合函数，需要查找实际的列
                // 但是要处理列名可能包含聚合函数名的情况
                std::string actual_col_name = aggExpr->col_name;
                
                std::cout << "DEBUG AGG EXECUTOR: Original col_name='" << actual_col_name << "'" << std::endl;
                
                // 如果列名包含聚合函数格式（如"MAX(score)"），提取实际列名
                if (actual_col_name.find('(') != std::string::npos && actual_col_name.find(')') != std::string::npos) {
                    size_t start = actual_col_name.find('(') + 1;
                    size_t end = actual_col_name.find(')');
                    actual_col_name = actual_col_name.substr(start, end - start);
                    std::cout << "DEBUG AGG EXECUTOR: Extracted col_name='" << actual_col_name << "'" << std::endl;
                }
                
                TabCol tabCol = {aggExpr->tab_name, actual_col_name};
                std::cout << "DEBUG AGG EXECUTOR: Looking for tab_name='" << tabCol.tab_name << "', col_name='" << tabCol.col_name << "'" << std::endl;
                aggColMeta.col = this->prev_->get_col_offset(tabCol);
                // 聚合列的表名应该为空
                aggColMeta.col.tab_name = "";
                
                // 检查字符串类型的聚合函数
                if (aggColMeta.col.type == TYPE_STRING && 
                    (aggColMeta.ag_type == ast::AggFuncType::SUM || aggColMeta.ag_type == ast::AggFuncType::AVG)) {
                    throw IncompatibleTypeError(coltype2str(aggColMeta.col.type), "numeric aggregate function");
                }
            }
            
            aggMetas.push_back(aggColMeta);
        }
        
        // 处理having条件
        for (auto& hCond : having_conds) {
            HavingCondition havingCondition;
            // 简化处理，假设having条件的操作符和右值已知
            havingCondition.op = OP_EQ; // 占位符
            havingCondition.rhs_val.set_int(0); // 占位符
            // 这里需要根据实际的BinaryExpr结构来解析
            havingConds.push_back(havingCondition);
        }
        
        // 计算tuple长度
        tupleLength = GetTupleLen(aggMetas, groupByCols);
        
        // 按照SELECT语句的原始顺序初始化列元数据
        for (const auto& select_col : select_cols) {
            std::cout << "DEBUG SELECT: Processing select_col->col_name='" << select_col->col_name << "', isAgg=" << select_col->isAgg << ", aggType=" << (int)select_col->aggType << std::endl;
            bool found = false;
            
            // 如果是聚合列，直接跳过GROUP BY检查
            if (!select_col->isAgg) {
                // 首先检查是否是GROUP BY列
                for (auto& gCol : groupByCols) {
                    std::cout << "DEBUG MATCH: SELECT col_name='" << select_col->col_name << "', tab_name='" << select_col->tab_name << "'" << std::endl;
                    std::cout << "DEBUG MATCH: GROUP BY col.name='" << gCol.col.name << "', col.tab_name='" << gCol.col.tab_name << "'" << std::endl;
                    // 如果SELECT列的表名为空，只比较列名；否则同时比较表名和列名
                    bool match = (select_col->tab_name.empty() && gCol.col.name == select_col->col_name) ||
                                (gCol.col.name == select_col->col_name && gCol.col.tab_name == select_col->tab_name);
                    std::cout << "DEBUG MATCH: match=" << match << std::endl;
                    if (match) {
                        // 对于GROUP BY列，直接使用原始列信息，不调用GetCol
                        ColMeta colMeta = gCol.col;
                        colMetas.push_back(colMeta);
                        found = true;
                        break;
                    }
                }
            }
            
            // 如果不是GROUP BY列，检查是否是聚合列
            if (!found && select_col->isAgg) {
                std::cout << "DEBUG AGG MATCH: Looking for agg col_name='" << select_col->col_name << "', aggType=" << (int)select_col->aggType << std::endl;
                for (auto& aggCol : aggMetas) {
                    std::cout << "DEBUG AGG MATCH: Comparing with aggCol col_name='" << aggCol.col.name << "', aggType=" << (int)aggCol.ag_type << std::endl;
                    // 比较聚合类型和原始列名
                    bool agg_match = (select_col->aggType == aggCol.ag_type);
                    bool col_match = (select_col->col_name == aggCol.col.name || 
                                     (select_col->aggType == ast::AggFuncType::COUNT_ALL && select_col->col_name == "*"));
                    std::cout << "DEBUG AGG MATCH: agg_match=" << agg_match << ", col_match=" << col_match << std::endl;
                    
                    if (agg_match && col_match) {
                        ColMeta tempCol;
                        GetCol(aggCol, tempCol);
                        colMetas.push_back(tempCol);
                        found = true;
                        break;
                    }
                }
            }
            
            if (!found) {
                std::cerr << "Warning: Could not find column " << select_col->col_name << " in aggregate or group by columns" << std::endl;
            }
        }
        
        resultIndex = 0;
    }
    
    bool is_end() const override {
        return resultIndex >= resultKeys.size();
    }

    const std::vector<ColMeta> &cols() const override {
        return this->colMetas;
    }

    ColMeta get_col_offset(const TabCol &target) override {
        std::cout << "DEBUG AGG GET_COL: Searching for target tab_name='" << target.tab_name << "', col_name='" << target.col_name << "'" << std::endl;
        std::cout << "DEBUG AGG GET_COL: Available columns in colMetas:" << std::endl;
        for (const auto& col : colMetas) {
            std::cout << "  - tab_name='" << col.tab_name << "', col_name='" << col.name << "'" << std::endl;
        }
        
        for (const auto& col : colMetas) {
            bool is_empty = target.tab_name.empty();
            bool names_match = (col.tab_name == target.tab_name);
            bool tab_match = (is_empty || names_match);
            bool col_match = (col.name == target.col_name);
            std::cout << "DEBUG AGG GET_COL: target.tab_name.empty()=" << is_empty << ", names_match=" << names_match << std::endl;
            std::cout << "DEBUG AGG GET_COL: Comparing with col tab_name='" << col.tab_name << "', col_name='" << col.name << "' -> tab_match=" << tab_match << ", col_match=" << col_match << std::endl;
            if (tab_match && col_match) {
                std::cout << "DEBUG AGG GET_COL: Found match!" << std::endl;
                return col;
            }
        }
        
        std::cout << "DEBUG AGG GET_COL: No match found, delegating to prev_" << std::endl;
        return prev_->get_col_offset(target);
    }

    void beginTuple() override {
        groupByResults.clear();
        dataMap.clear();
        resultKeys.clear();
        havingRes.clear();
        count0 = false;
        resultIndex = 0;
        prev_->beginTuple();
        //如果没有group by
        if(groupByCols.empty()){
            std::vector<Value> key;
            groupByResults[key] = std::vector<AggValue>(aggMetas.size());
            resultKeys.push_back(key);
        }

        if(prev_->is_end()){
            //如果是count0的情况
            bool all_cnt = true;
            for(auto agg : aggMetas){
                if(agg.ag_type != ast::AggFuncType::COUNT && agg.ag_type != ast::AggFuncType::COUNT_ALL){
                    all_cnt = false;
                    break;
                }
            }
            if(all_cnt){
                count0 = true;
            }else{
                resultIndex++;
            }
            return;
        }
        //一次性取出全部数据
        while (!prev_->is_end()) {
            auto tuple = prev_->Next();
            ProcessTuple(tuple);
            dataMap.clear();
            prev_->nextTuple();
        }
        //找到第一个满足条件的turple
        while (resultIndex < resultKeys.size() && !havingConds.empty() && !Check_Having_Conditions(resultKeys[resultIndex])){
            ++resultIndex;
        }
    }

    void nextTuple() override {
        do {
            resultIndex++;
        }while(resultIndex < resultKeys.size() && !havingConds.empty() && !Check_Having_Conditions(resultKeys[resultIndex]));
    }

    std::unique_ptr<RmRecord> Next() override {
        if (is_end()) {
            return nullptr;
        }
        if(count0){
            auto res = std::make_unique<RmRecord>(sizeof(int));
            *(int *)res->data = 0;
            return res;
        }
        auto &key = resultKeys[resultIndex];
        auto &result = groupByResults[key];
        auto res = std::make_unique<RmRecord>(tupleLength);
        // 将键和聚合结果合并到 res
        MergeKeyAndResult(key, result, res);
        return res;
    }

    size_t tupleLen() const override {
        return tupleLength;
    }

    Rid &rid() override {
        return prev_->rid();
    }
};