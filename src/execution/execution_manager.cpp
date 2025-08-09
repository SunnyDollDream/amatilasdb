/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "execution_manager.h"

#include "executor_delete.h"
#include "executor_index_scan.h"
#include "executor_insert.h"
#include "executor_load.h"
#include "executor_nestedloop_join.h"
#include "executor_projection.h"
#include "executor_seq_scan.h"
#include "executor_update.h"
#include "index/ix.h"
#include "record_printer.h"
#include "recovery/log_manager.h"

const char *help_info = "Supported SQL syntax:\n"
                   "  command ;\n"
                   "command:\n"
                   "  CREATE TABLE table_name (column_name type [, column_name type ...])\n"
                   "  DROP TABLE table_name\n"
                   "  CREATE INDEX table_name (column_name)\n"
                   "  DROP INDEX table_name (column_name)\n"
                   "  INSERT INTO table_name VALUES (value [, value ...])\n"
                   "  DELETE FROM table_name [WHERE where_clause]\n"
                   "  UPDATE table_name SET column_name = value [, column_name = value ...] [WHERE where_clause]\n"
                   "  SELECT selector FROM table_name [WHERE where_clause]\n"
                   "type:\n"
                   "  {INT | FLOAT | CHAR(n)}\n"
                   "where_clause:\n"
                   "  condition [AND condition ...]\n"
                   "condition:\n"
                   "  column op {column | value}\n"
                   "column:\n"
                   "  [table_name.]column_name\n"
                   "op:\n"
                   "  {= | <> | < | > | <= | >=}\n"
                   "selector:\n"
                   "  {* | column [, column ...]}\n";

// 主要负责执行DDL语句
void QlManager::run_mutli_query(std::shared_ptr<Plan> plan, Context *context){
    if (auto x = std::dynamic_pointer_cast<DDLPlan>(plan)) {
        switch(x->tag) {
            case T_CreateTable:
            {
                sm_manager_->create_table(x->tab_name_, x->cols_, context);
                break;
            }
            case T_DropTable:
            {
                sm_manager_->drop_table(x->tab_name_, context);
                break;
            }
            case T_CreateIndex:
            {
                sm_manager_->create_index(x->tab_name_, x->tab_col_names_, context);
                break;
            }
            case T_DropIndex:
            {
                sm_manager_->drop_index(x->tab_name_, x->tab_col_names_, context);
                break;
            }
            default:
                throw InternalError("Unexpected field type");
                break;  
        }
    } else if (auto load_plan = std::dynamic_pointer_cast<LoadPlan>(plan)) {
        // 处理LOAD语句
        auto load_executor = std::make_unique<LoadExecutor>(sm_manager_, load_plan->tab_name_, load_plan->file_name_, context);
        run_dml(std::move(load_executor));
    } else {
        throw InternalError("Unsupported plan type");
    }
}

// 执行help; show tables; desc table; begin; commit; abort;语句
void QlManager::run_cmd_utility(std::shared_ptr<Plan> plan, txn_id_t *txn_id, Context *context) {
    if (auto x = std::dynamic_pointer_cast<OtherPlan>(plan)) {
        switch(x->tag) {
            case T_Help:
            {
                memcpy(context->data_send_ + *(context->offset_), help_info, strlen(help_info));
                *(context->offset_) = strlen(help_info);
                break;
            }
            case T_ShowTable:
            {
                sm_manager_->show_tables(context);
                break;
            }
            case T_ShowIndex:
            {
                sm_manager_->show_indexes(x->tab_name_,context);
                break;
            }
            case T_DescTable:
            {
                sm_manager_->desc_table(x->tab_name_, context);
                break;
            }
            case T_Transaction_begin:
            {
                // 显示开启一个事务
                context->txn_->set_txn_mode(true);
                // 设置事务状态为GROWING
                context->txn_->set_state(TransactionState::GROWING);
                // 清空write_set，开始新的事务
                context->txn_->get_write_set()->clear();
                context->txn_->get_lock_set()->clear();
                
                // 记录BEGIN日志
                if (context->log_mgr_ != nullptr) {
                    BeginLogRecord begin_log(context->txn_->get_transaction_id());
                    lsn_t lsn = context->log_mgr_->add_log_to_buffer(&begin_log);
                    context->txn_->set_prev_lsn(lsn);
                }
                break;
            }  
            case T_Transaction_commit:
            {
                context->txn_ = txn_mgr_->get_transaction(*txn_id);
                txn_mgr_->commit(context->txn_, context->log_mgr_);
                break;
            }    
            case T_Transaction_rollback:
            {
                context->txn_ = txn_mgr_->get_transaction(*txn_id);
                txn_mgr_->abort(context->txn_, context->log_mgr_);
                break;
            }    
            case T_Transaction_abort:
            {
                context->txn_ = txn_mgr_->get_transaction(*txn_id);
                txn_mgr_->abort(context->txn_, context->log_mgr_);
                break;
            }
            case T_CreateCheckpoint:
            {
                // 创建静态检查点
                // 1. 停止接收新事务（通过提交当前事务实现）
                if (context->txn_->get_state() == TransactionState::GROWING) {
                    txn_mgr_->commit(context->txn_, context->log_mgr_);
                }
                
                // 2. 将日志缓冲区内容写到日志文件中
                context->log_mgr_->flush_log_to_disk();
                
                // 3. 创建检查点记录
                lsn_t checkpoint_lsn = context->log_mgr_->create_checkpoint();
                
                // 4. 将数据库缓冲区中的所有脏页刷新到磁盘
                if (buffer_pool_manager_) {
                    buffer_pool_manager_->flush_all_dirty_pages();
                }
                
                // 向客户端发送成功响应
                std::string success_msg = "Static checkpoint created successfully.\n";
                memcpy(context->data_send_ + *(context->offset_), success_msg.c_str(), success_msg.length());
                *(context->offset_) += success_msg.length();
                break;
            }
            default:
                throw InternalError("Unexpected field type");
                break;                        
        }

    } else if (auto x = std::dynamic_pointer_cast<ExplainPlan>(plan)) {
        std::string explain_output = format_explain_plan(x->subplan_, 0, x->table_aliases_);

        memcpy(context->data_send_ + *(context->offset_), explain_output.c_str(), explain_output.length());
        *(context->offset_) += explain_output.length();

        if (g_enable_output_file) {
            std::fstream outfile;
            outfile.open("output.txt", std::ios::out | std::ios::app);
            outfile << explain_output;
            outfile.close();
        }
        
    } else if(auto x = std::dynamic_pointer_cast<SetKnobPlan>(plan)) {
        switch (x->set_knob_type_)
        {
        case ast::SetKnobType::EnableNestLoop: {
            planner_->set_enable_nestedloop_join(x->bool_value_);
            break;
        }
        case ast::SetKnobType::EnableSortMerge: {
            planner_->set_enable_sortmerge_join(x->bool_value_);
            break;
        }

        //
        case ast::SetKnobType::OutputFile: {
            std::cout << "DEBUG: Setting output_file to " << (x->bool_value_ ? "true" : "false") << std::endl;
            g_enable_output_file = x->bool_value_;
            std::cout << "DEBUG: g_enable_output_file" << g_enable_output_file <<std::endl;
            break;
        }
        //

        default: {
            throw RMDBError("Not implemented!\n");
            break;
        }
        }
    }
}

// 执行select语句，select语句的输出除了需要返回客户端外，还需要写入output.txt文件中
void QlManager::select_from(std::unique_ptr<AbstractExecutor> executorTreeRoot, std::vector<TabCol> sel_cols, 
                            Context *context) {
    std::vector<std::string> captions;
    captions.reserve(sel_cols.size());
    for (auto &sel_col : sel_cols) {
        captions.push_back(sel_col.col_name);
    }

    // Print header into buffer
    RecordPrinter rec_printer(sel_cols.size());
    rec_printer.print_separator(context);
    rec_printer.print_record(captions, context);
    rec_printer.print_separator(context);
    // print header into file
    std::fstream outfile;
    if (g_enable_output_file) {
        outfile.open("output.txt", std::ios::out | std::ios::app);
        outfile << "|";
        for(size_t i = 0; i < captions.size(); ++i) {
            outfile << " " << captions[i] << " |";
        }
        outfile << "\n";
    }

    // Print records
    size_t num_rec = 0;
    // 执行query_plan
    for (executorTreeRoot->beginTuple(); !executorTreeRoot->is_end(); executorTreeRoot->nextTuple()) {
        auto Tuple = executorTreeRoot->Next();
        // 添加空指针检查
        if (!Tuple) {
            continue;
        }
        std::vector<std::string> columns;
        for (auto &col : executorTreeRoot->cols()) {
            std::string col_str;
            char *rec_buf = Tuple->data + col.offset;
            if (col.type == TYPE_INT) {
                col_str = std::to_string(*(int *)rec_buf);
            } else if (col.type == TYPE_FLOAT) {
                col_str = std::to_string(*(float *)rec_buf);
            } else if (col.type == TYPE_STRING) {
                col_str = std::string((char *)rec_buf, col.len);
                col_str.resize(strlen(col_str.c_str()));
            }
            columns.push_back(col_str);
        }
        // print record into buffer
        rec_printer.print_record(columns, context);
        // print record into file
        if (g_enable_output_file) {
            outfile << "|";
            for(size_t i = 0; i < columns.size(); ++i) {
                outfile << " " << columns[i] << " |";
            }
            outfile << "\n";
        }
        num_rec++;
    }
    if (g_enable_output_file) {
        outfile.close();
    }
    // Print footer into buffer
    rec_printer.print_separator(context);
    // Print record count into buffer
    RecordPrinter::print_record_count(num_rec, context);
}

// 执行DML语句
void QlManager::run_dml(std::unique_ptr<AbstractExecutor> exec){
    // 检查是否是LoadExecutor
    if (auto load_exec = dynamic_cast<LoadExecutor*>(exec.get())) {
        // LoadExecutor需要特殊处理：先初始化，然后循环插入所有数据
        load_exec->beginTuple();
        while (!load_exec->is_end()) {
            load_exec->nextTuple();
        }
    } else {
        // 其他executor只需要调用Next()
        exec->Next();
    }
}

// 格式化EXPLAIN输出
std::string QlManager::format_explain_plan(std::shared_ptr<Plan> plan, int depth, const std::map<std::string, std::string>& table_aliases) {
    std::string indent(depth, '\t');
    std::string result;
    
    if (!plan) {
        return "";
    }
    
    switch (plan->tag) {
        case T_SeqScan:
        case T_IndexScan: {
            auto scan_plan = std::dynamic_pointer_cast<ScanPlan>(plan);
            result += indent + "Scan(table=" + scan_plan->tab_name_ + ")\n";
            break;
        }
        case T_NestLoop:
        case T_SortMerge: {
            auto join_plan = std::dynamic_pointer_cast<JoinPlan>(plan);

            std::set<std::string> table_set;
            collect_table_names(join_plan, table_set);
            
            std::vector<std::string> tables(table_set.begin(), table_set.end());
            std::sort(tables.begin(), tables.end());
            
            result += indent + "Join(tables=[";            for (size_t i = 0; i < tables.size(); ++i) {
                if (i > 0) result += ",";
                result += tables[i];
            }
            result += "],condition=[";

            std::vector<std::string> conditions;
            collect_join_conditions(join_plan, conditions, table_aliases, true);
            std::sort(conditions.begin(), conditions.end());
            
            for (size_t i = 0; i < conditions.size(); ++i) {
                if (i > 0) result += ",";
                result += conditions[i];
            }
            result += "])\n";
            
            result += format_explain_plan(join_plan->left_, depth + 1, table_aliases);
            result += format_explain_plan(join_plan->right_, depth + 1, table_aliases);
            break;
        }
        case T_Filter: {
            auto filter_plan = std::dynamic_pointer_cast<FilterPlan>(plan);
            result += indent + "Filter(condition=[";
            
            std::vector<std::string> condition_strs;
            for (const auto& cond : filter_plan->conds_) {
                std::string condition_str;
                if (!cond.lhs_col.tab_name.empty()) {
                    std::string lhs_table = cond.lhs_col.tab_name;
                    for (const auto& alias_pair : table_aliases) {
                        if (alias_pair.second == lhs_table) {
                            lhs_table = alias_pair.first;
                            break;
                        }
                    }
                    condition_str += lhs_table + ".";
                }
                condition_str += cond.lhs_col.col_name;
                
                condition_str += (cond.op == OP_EQ ? "=" :
                                 cond.op == OP_NE ? "<>" :
                                 cond.op == OP_LT ? "<" :
                                 cond.op == OP_GT ? ">" :
                                 cond.op == OP_LE ? "<=" : ">=");
                
                if (cond.is_rhs_val) {
                    if (cond.rhs_val.type == TYPE_INT) {
                        condition_str += std::to_string(cond.rhs_val.int_val);
                    } else if (cond.rhs_val.type == TYPE_FLOAT) {
                        condition_str += std::to_string(cond.rhs_val.float_val);
                    } else if (cond.rhs_val.type == TYPE_STRING) {
                        condition_str += "'" + cond.rhs_val.str_val + "'";
                    }
                } else {
                    if (!cond.rhs_col.tab_name.empty()) {
                        std::string rhs_table = cond.rhs_col.tab_name;
                        for (const auto& alias_pair : table_aliases) {
                            if (alias_pair.second == rhs_table) {
                                rhs_table = alias_pair.first;
                                break;
                            }
                        }
                        condition_str += rhs_table + ".";
                    }
                    condition_str += cond.rhs_col.col_name;
                }
                condition_strs.push_back(condition_str);
            }
            
            std::sort(condition_strs.begin(), condition_strs.end());
            for (size_t i = 0; i < condition_strs.size(); ++i) {
                if (i > 0) result += ",";
                result += condition_strs[i];
            }
            result += "])\n";
            
            result += format_explain_plan(filter_plan->subplan_, depth + 1, table_aliases);
            break;
        }
        case T_Projection: {
            auto proj_plan = std::dynamic_pointer_cast<ProjectionPlan>(plan);
            result += indent + "Project(columns=[";
            
            if (proj_plan->is_select_star_) {
                result += "*";
            } else {
                // 收集下层filter节点中使用的列
                std::set<std::string> filter_cols;
                collect_filter_columns(proj_plan->subplan_, filter_cols, table_aliases);
                
                std::vector<std::string> col_names;
                for (const auto& col : proj_plan->sel_cols_) {
                    std::string full_name;
                    if (col.tab_name.empty()) {
                        full_name = col.col_name;
                    } else {
                        std::string display_table = col.tab_name;
                        for (const auto& alias_pair : table_aliases) {
                            if (alias_pair.second == col.tab_name) {
                                display_table = alias_pair.first;
                                break;
                            }
                        }
                        full_name = display_table + "." + col.col_name;
                    }
                    
                    // 只添加不在filter中使用的列
                    if (filter_cols.find(full_name) == filter_cols.end()) {
                        col_names.push_back(full_name);
                    }
                }
                std::sort(col_names.begin(), col_names.end());
                
                for (size_t i = 0; i < col_names.size(); ++i) {
                    if (i > 0) result += ",";
                    result += col_names[i];
                }
            }
            result += "])\n";
            
            result += format_explain_plan(proj_plan->subplan_, depth + 1, table_aliases);
            break;
        }
        default:
            break;
    }
    
    return result;
}

void QlManager::collect_table_names(std::shared_ptr<Plan> plan, std::set<std::string>& table_set) {
    if (!plan) return;
    
    if (auto scan_plan = std::dynamic_pointer_cast<ScanPlan>(plan)) {
        table_set.insert(scan_plan->tab_name_);
    } else if (auto join_plan = std::dynamic_pointer_cast<JoinPlan>(plan)) {
        collect_table_names(join_plan->left_, table_set);
        collect_table_names(join_plan->right_, table_set);
    } else if (auto proj_plan = std::dynamic_pointer_cast<ProjectionPlan>(plan)) {
        collect_table_names(proj_plan->subplan_, table_set);
    } else if (auto filter_plan = std::dynamic_pointer_cast<FilterPlan>(plan)) {
        collect_table_names(filter_plan->subplan_, table_set);
    }
}

void QlManager::collect_join_conditions(std::shared_ptr<Plan> plan, std::vector<std::string>& conditions, const std::map<std::string, std::string>& table_aliases, bool only_current_level) {
    if (!plan) return;
    
    if (auto join_plan = std::dynamic_pointer_cast<JoinPlan>(plan)) {
        for (const auto& cond : join_plan->conds_) {
            std::string lhs_table = cond.lhs_col.tab_name;
            std::string rhs_table = cond.rhs_col.tab_name;

            for (const auto& alias_pair : table_aliases) {
                if (alias_pair.second == lhs_table) {
                    lhs_table = alias_pair.first;
                    break;
                }
            }
            for (const auto& alias_pair : table_aliases) {
                if (alias_pair.second == rhs_table) {
                    rhs_table = alias_pair.first;
                    break;
                }
            }
            
            std::string condition_str = lhs_table + "." + cond.lhs_col.col_name;
            condition_str += (cond.op == OP_EQ ? "=" :
                             cond.op == OP_NE ? "<>" :
                             cond.op == OP_LT ? "<" :
                             cond.op == OP_GT ? ">" :
                             cond.op == OP_LE ? "<=" : ">=");
            condition_str += rhs_table + "." + cond.rhs_col.col_name;
            conditions.push_back(condition_str);
        }

        if (!only_current_level) {
            collect_join_conditions(join_plan->left_, conditions, table_aliases, false);
            collect_join_conditions(join_plan->right_, conditions, table_aliases, false);
        }
    } else if (auto proj_plan = std::dynamic_pointer_cast<ProjectionPlan>(plan)) {
        if (!only_current_level) {
            collect_join_conditions(proj_plan->subplan_, conditions, table_aliases, false);
        }
    } else if (auto filter_plan = std::dynamic_pointer_cast<FilterPlan>(plan)) {
        if (!only_current_level) {
            collect_join_conditions(filter_plan->subplan_, conditions, table_aliases, false);
        }
    }
}

// 添加新的辅助函数
void QlManager::collect_filter_columns(std::shared_ptr<Plan> plan, std::set<std::string>& filter_cols, const std::map<std::string, std::string>& table_aliases) {
    if (!plan) return;
    
    if (auto filter_plan = std::dynamic_pointer_cast<FilterPlan>(plan)) {
        for (const auto& cond : filter_plan->conds_) {
            // 添加左侧列
            if (!cond.lhs_col.tab_name.empty()) {
                std::string lhs_table = cond.lhs_col.tab_name;
                for (const auto& alias_pair : table_aliases) {
                    if (alias_pair.second == lhs_table) {
                        lhs_table = alias_pair.first;
                        break;
                    }
                }
                filter_cols.insert(lhs_table + "." + cond.lhs_col.col_name);
            } else {
                filter_cols.insert(cond.lhs_col.col_name);
            }
            
            // 添加右侧列（如果不是值）
            if (!cond.is_rhs_val && !cond.rhs_col.tab_name.empty()) {
                std::string rhs_table = cond.rhs_col.tab_name;
                for (const auto& alias_pair : table_aliases) {
                    if (alias_pair.second == rhs_table) {
                        rhs_table = alias_pair.first;
                        break;
                    }
                }
                filter_cols.insert(rhs_table + "." + cond.rhs_col.col_name);
            } else if (!cond.is_rhs_val) {
                filter_cols.insert(cond.rhs_col.col_name);
            }
        }
        
        // 递归处理子计划
        collect_filter_columns(filter_plan->subplan_, filter_cols, table_aliases);
    } else if (auto join_plan = std::dynamic_pointer_cast<JoinPlan>(plan)) {
        collect_filter_columns(join_plan->left_, filter_cols, table_aliases);
        collect_filter_columns(join_plan->right_, filter_cols, table_aliases);
    } else if (auto proj_plan = std::dynamic_pointer_cast<ProjectionPlan>(plan)) {
        collect_filter_columns(proj_plan->subplan_, filter_cols, table_aliases);
    }
}