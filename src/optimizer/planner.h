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

#include <cassert>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "execution/execution_defs.h"
#include "execution/execution_manager.h"
#include "record/rm.h"
#include "system/sm.h"
#include "common/context.h"
#include "plan.h"
#include "parser/parser.h"
#include "common/common.h"
#include "analyze/analyze.h"

// 查询优化器类，负责将解析后的查询转换为可执行的查询计划
class Planner {
   private:
    SmManager *sm_manager_;  // 系统管理器指针

    bool enable_nestedloop_join = true;   // 是否启用嵌套循环连接
    bool enable_sortmerge_join = false;   // 是否启用排序归并连接

   public:
    Planner(SmManager *sm_manager) : sm_manager_(sm_manager) {}  // 构造函数


    std::shared_ptr<Plan> do_planner(std::shared_ptr<Query> query, Context *context);  // 主要的查询规划入口函数

    void set_enable_nestedloop_join(bool set_val) { enable_nestedloop_join = set_val; }  // 设置是否启用嵌套循环连接
    
    void set_enable_sortmerge_join(bool set_val) { enable_sortmerge_join = set_val; }  // 设置是否启用排序归并连接
    
   private:
    std::shared_ptr<Query> logical_optimization(std::shared_ptr<Query> query, Context *context);  // 逻辑优化阶段
    std::shared_ptr<Plan> physical_optimization(std::shared_ptr<Query> query, Context *context);  // 物理优化阶段

    std::shared_ptr<Plan> make_one_rel(std::shared_ptr<Query> query);  // 为单表查询生成执行计划

    std::shared_ptr<Plan> generate_select_plan(std::shared_ptr<Query> query, Context *context);  // 生成SELECT查询的执行计划

    // 逻辑优化函数
    std::shared_ptr<Query> optimize_predicate_pushdown(std::shared_ptr<Query> query, Context *context);  // 谓词下推优化
    std::shared_ptr<Query> optimize_constant_folding(std::shared_ptr<Query> query, Context *context);  // 常量折叠优化
    std::shared_ptr<Query> optimize_redundant_conditions(std::shared_ptr<Query> query, Context *context);  // 冗余条件消除
    std::shared_ptr<Query> optimize_projection_pushdown(std::shared_ptr<Query> query, Context *context);  // 投影下推优化
    std::shared_ptr<Query> optimize_join_reordering(std::shared_ptr<Query> query, Context *context);  // 连接重排序优化

    // int get_indexNo(std::string tab_name, std::vector<Condition> curr_conds);
    bool get_index_cols(std::string tab_name, std::vector<Condition> curr_conds, std::vector<std::string>& index_col_names);  // 获取可用的索引列

    ColType interp_sv_type(ast::SvType sv_type) {  // 解释SQL值类型到内部类型
        std::map<ast::SvType, ColType> m = {
            {ast::SV_TYPE_INT, TYPE_INT}, {ast::SV_TYPE_FLOAT, TYPE_FLOAT}, {ast::SV_TYPE_STRING, TYPE_STRING}};
        return m.at(sv_type);
    }
};
