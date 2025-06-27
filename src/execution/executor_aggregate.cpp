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

void AggregateExecutor::GetCol(AggColMeta &aCol,ColMeta &col) const {
    // 设置列名 - 对于聚合列，使用聚合表达式名称或别名
    if (!aCol.alias.empty()) {
        col.name = aCol.alias;
    } else {
        // 构建聚合表达式名称
        if (aCol.ag_type == ast::AggFuncType::COUNT_ALL) {
            col.name = "COUNT(*)";
        } else {
            std::string agg_name;
            switch (aCol.ag_type) {
                case ast::AggFuncType::COUNT: agg_name = "COUNT"; break;
                case ast::AggFuncType::MAX: agg_name = "MAX"; break;
                case ast::AggFuncType::MIN: agg_name = "MIN"; break;
                case ast::AggFuncType::SUM: agg_name = "SUM"; break;
                case ast::AggFuncType::AVG: agg_name = "AVG"; break;
                default: agg_name = "UNKNOWN"; break;
            }
            col.name = agg_name + "(" + aCol.col.name + ")";
        }
    }
    col.tab_name = ""; // 聚合列没有表名
    
    switch(aCol.ag_type){
        case ast::AggFuncType::SUM:
            col.type = aCol.col.type;
            col.len = aCol.col.len;
            break;
        case ast::AggFuncType::COUNT:
            col.type = TYPE_INT;
            col.len = sizeof(int);
            break;
        case ast::AggFuncType::COUNT_ALL:
            col.type = TYPE_INT;
            col.len = sizeof(int);
            break;
        case ast::AggFuncType::AVG:
            col.type = TYPE_FLOAT;
            col.len = sizeof(float);
            break;
        case ast::AggFuncType::MIN:
            col.type = aCol.col.type;
            col.len = aCol.col.len;
            break;
        case ast::AggFuncType::MAX:
            col.type = aCol.col.type;
            col.len = aCol.col.len;
            break;
    }
}

size_t AggregateExecutor::GetTupleLen(std::vector<AggColMeta> &aggMetas, std::vector<AggColMeta> &groupByCols) {
    size_t len = 0;
    for (auto &col : groupByCols) {
        len += col.col.len;
    }
    for (auto &aCol : aggMetas) {
        switch (aCol.ag_type) {
            case ast::AggFuncType::SUM:
                len += aCol.col.len;
                break;
            case ast::AggFuncType::COUNT:
                len += sizeof(int);
                break;
            case ast::AggFuncType::COUNT_ALL:
                len += sizeof(int);
                break;
            case ast::AggFuncType::AVG:
                len += sizeof(float);
                break;
            case ast::AggFuncType::MIN:
                len += aCol.col.len;
                break;
            case ast::AggFuncType::MAX:
                len += aCol.col.len;
                break;
        }
    }
    return len;
}

void AggregateExecutor::ProcessTuple(std::unique_ptr<RmRecord> &tuple) {
    //读取record数据到map
    //组装group by的key
    std::vector<Value> key;
    //获取数据
    for(auto gCol : groupByCols){
        dataMap[gCol.col.name] = tuple->data + gCol.col.offset;
        //将一个tuple里的每条记录的每个字段数据取出来依次装到key里面
        //tuple的偏移量要重新拿，不是gCol的偏移量
        key.emplace_back(gCol.col.type,tuple->data + gCol.col.offset,gCol.col.len);
    }
    for(auto aCol : aggMetas){
        dataMap[aCol.col.name] = tuple->data + aCol.col.offset;
    }
    for(auto & havingCond : havingConds) {
        dataMap[havingCond.agg_col.col.name] = tuple->data + havingCond.agg_col.col.offset;
    }
    if (groupByResults.find(key) == groupByResults.end()) {//没找到聚合组
        groupByResults[key] = std::vector<AggValue>(aggMetas.size());
        resultKeys.push_back(key);
    }
    //初始化having
    if(!havingConds.empty()) {
        if(havingRes.find(key) == havingRes.end()) {
            havingRes[key] = std::vector<AggValue>(havingConds.size());
        }
    }

    std::vector<AggValue>& aggResult = groupByResults[key];
    // 对于每一个 aggMetas，计算其值，并将其添加到 aggResult 中
    for (size_t i = 0 ;i<aggMetas.size();i++) {
        // 计算 aggMeta 的值
        CalculateAggValue(aggMetas[i],aggResult[i]);
    }
    //对于having里的每一个聚集函数计算其值
    std::vector<AggValue>& havingResult = havingRes[key];
    for(size_t i=0;i<havingConds.size();i++) {
        auto &cond = havingConds[i];
        CalculateAggValue(cond.agg_col,havingResult[i]);
    }
}

void AggregateExecutor::CalculateAggValue(const AggColMeta &aggMeta,AggValue& res) {
    // 从 dataMap 中取出数据
    char *data = dataMap[aggMeta.col.name];
    // 计算 aggMeta 的值
    if (aggMeta.ag_type == ast::AggFuncType::COUNT || aggMeta.ag_type == ast::AggFuncType::COUNT_ALL) {
        res.type = TYPE_INT;
        //题目要求空字符串也计数，count *和count(字段) 应该没有区别
        res.int_val++;
    } else if (aggMeta.ag_type == ast::AggFuncType::SUM) {
        if (aggMeta.col.type == TYPE_INT) {
            res.type = TYPE_INT;
            res.int_val += *(int *)data;
        } else if (aggMeta.col.type == TYPE_FLOAT) {
            res.type = TYPE_FLOAT;
            res.float_val += *(float *)data;
        }
    }else if(aggMeta.ag_type == ast::AggFuncType::MAX){
        if(aggMeta.col.type == TYPE_INT){
            if(!res.maxFlag){
                res.int_val = *(int *)data;
                res.maxFlag = true;
            }
            res.type = TYPE_INT;
            res.int_val = std::max(res.int_val,*(int *)data);
        }else if(aggMeta.col.type == TYPE_FLOAT){
            if(!res.maxFlag){
                res.float_val = *(float *)data;
                res.maxFlag = true;
            }
            res.type = TYPE_FLOAT;
            res.float_val = std::max(res.float_val,*(float *)data);
        }else if (aggMeta.col.type == TYPE_STRING) {
            if(!res.maxFlag) {
                res.str_val = std::string(data,aggMeta.col.len);
                res.maxFlag = true;
            }
            res.type = TYPE_STRING;
            res.str_val = std::max(res.str_val,std::string(data,aggMeta.col.len));
        }
    }else if(aggMeta.ag_type == ast::AggFuncType::MIN){
        if(aggMeta.col.type == TYPE_INT){
            if(!res.minFlag){
                res.int_val = *(int *)data;
                res.minFlag = true;
            }
            res.type = TYPE_INT;
            res.int_val = std::min(res.int_val,*(int *)data);
        }else if(aggMeta.col.type == TYPE_FLOAT){
            if(!res.minFlag){
                res.float_val = *(float *)data;
                res.minFlag = true;
            }
            res.type = TYPE_FLOAT;
            res.float_val = std::min(res.float_val,*(float *)data);
        }else if(aggMeta.col.type == TYPE_STRING) {
            if(!res.minFlag) {
                res.str_val = std::string(data,aggMeta.col.len);
                res.minFlag = true;
            }
            res.type = TYPE_STRING;
            res.str_val = std::min(res.str_val,std::string(data,aggMeta.col.len));
        }
    }else{
        throw std::runtime_error("Unknown AggFuncType");
    }
}

void AggregateExecutor::MergeKeyAndResult(std::vector<Value> &key, std::vector<AggValue> &result, std::unique_ptr<RmRecord> &res) {
    size_t offset = 0;
    for (auto &val : key) {
        size_t len = val.get_len();
        if (val.type == TYPE_INT) {
            memcpy(res->data + offset, &val.int_val, len);
        } else if (val.type == TYPE_FLOAT) {
            memcpy(res->data + offset, &val.float_val, len);
        } else if (val.type == TYPE_STRING) {
            memcpy(res->data + offset, val.str_val.c_str(), len);
        }
        offset += len;
    }
    for (auto &val : result) {
        size_t len = val.get_len();
        if (val.type == TYPE_INT) {
            memcpy(res->data + offset, &val.int_val, len);
        } else if (val.type == TYPE_FLOAT) {
            memcpy(res->data + offset, &val.float_val, len);
        } else if (val.type == TYPE_STRING) {
            memcpy(res->data + offset, val.str_val.c_str(), len);
        }
        offset += len;
    }
}

bool AggregateExecutor::Check_Having_Conditions(const std::vector<Value>& key) {
    //对每个cond验证
    for(int i=0;i<havingConds.size();i++) {
        auto hRes = havingRes[key];
        //hres里有值，cond里有条件，直接验证，只考虑右边为常量
        ColType left_t = hRes[i].type;
        char *left = hRes[i].get_data();
        ColType right_t = havingConds[i].rhs_val.type;
        char *right;
        if (havingConds[i].rhs_val.type == TYPE_INT) {
            right = (char*)&havingConds[i].rhs_val.int_val;
        } else if (havingConds[i].rhs_val.type == TYPE_FLOAT) {
            right = (char*)&havingConds[i].rhs_val.float_val;
        } else {
            right = (char*)havingConds[i].rhs_val.str_val.c_str();
        }
        
        int cmp = 0;
        if(left_t == TYPE_INT && right_t == TYPE_FLOAT) {
            char* left_float = new char[4];
            *(float*)left_float = *(int*)left;
            cmp = memcmp(left_float, right, sizeof(float));
            delete[] left_float;
        }else if(left_t == TYPE_FLOAT && right_t == TYPE_INT) {
            char* right_float = new char[4];
            *(float*)right_float = *(int*)right;
            cmp = memcmp(left, right_float, sizeof(float));
            delete[] right_float;
        }else {
            if (left_t == TYPE_INT) {
                cmp = memcmp(left, right, sizeof(int));
            } else if (left_t == TYPE_FLOAT) {
                cmp = memcmp(left, right, sizeof(float));
            } else {
                cmp = strcmp((char*)left, (char*)right);
            }
        }
        
        if (havingConds[i].op == OP_EQ) {
            if(cmp != 0) return false;
        } else if (havingConds[i].op == OP_NE) {
            if(cmp == 0) return false;
        } else if (havingConds[i].op == OP_LT) {
            if(cmp >= 0) return false;
        } else if (havingConds[i].op == OP_GT) {
            if(cmp <= 0) return false;
        } else if (havingConds[i].op == OP_LE) {
            if(cmp > 0) return false;
        } else if (havingConds[i].op == OP_GE) {
            if(cmp < 0) return false;
        } else {
            throw std::runtime_error("Unexpected op type");
        }
    }
    return true;
}