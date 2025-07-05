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

class UpdateExecutor : public AbstractExecutor {
private:
    TabMeta tab_;
    std::vector<Condition> conds_;
    RmFileHandle *fh_;
    std::vector<Rid> rids_;
    std::string tab_name_;
    std::vector<SetClause> set_clauses_;
    SmManager *sm_manager_;

public:
    UpdateExecutor(SmManager *sm_manager, const std::string &tab_name, std::vector<SetClause> set_clauses,
                   std::vector<Condition> conds, std::vector<Rid> rids, Context *context) {
        sm_manager_ = sm_manager;
        tab_name_ = tab_name;
        set_clauses_ = set_clauses;
        tab_ = sm_manager_->db_.get_table(tab_name);
        fh_ = sm_manager_->fhs_.at(tab_name).get();
        conds_ = conds;
        rids_ = rids;
        context_ = context;
    }

    //2t
    std::unique_ptr<RmRecord> Next() override {


        // 类型检查与转换（保留基础类型校验）
        for (auto &set_clause: set_clauses_) {
            auto lhs_col = tab_.get_col(set_clause.lhs.col_name);
            if (lhs_col->type == TYPE_FLOAT && set_clause.rhs.type == TYPE_INT) {
                set_clause.rhs.type = TYPE_FLOAT;
                set_clause.rhs.float_val = (float) set_clause.rhs.int_val;
            } else if (lhs_col->type != set_clause.rhs.type) {
                throw IncompatibleTypeError(coltype2str(lhs_col->type), coltype2str(set_clause.rhs.type));
            }
            if (!set_clause.is_add) {
                set_clause.rhs.init_raw(lhs_col->len);
            }
        }

        for (auto &rid: rids_) {
            // 先获取原始记录用于事务回滚
            auto original_rec = fh_->get_record(rid, context_);
            
            // 如果有事务，将原始记录保存到write_set中
            if (context_->txn_ != nullptr) {
                WriteRecord* write_record = new WriteRecord(WType::UPDATE_TUPLE, tab_name_, rid, *original_rec);
                context_->txn_->append_write_record(write_record);
            }
            
            auto rec = fh_->get_record(rid, context_);

            for (auto index : tab_.indexes){
                auto ix_handler = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
                char key[index.col_tot_len];
                int offset = 0;
                for (int i =0;i < index.col_num;i++ ){
                    memcpy(key + offset,rec->data + index.cols[i].offset, index.cols[i].len);
                    offset = offset + index.cols[i].len;
                }
                ix_handler->delete_entry(key,context_->txn_);
            }

            // 生成新记录（保留字段更新逻辑）
            for (auto &set: set_clauses_) {
                auto col = tab_.get_col(set.lhs.col_name);
                if (!set.is_add) {
                    memcpy(rec->data + col->offset, set.rhs.raw->data, col->len);
                } else {
                    std::shared_ptr<RmRecord> raw = std::make_shared<RmRecord>(col->len);
                    if (set.rhs.type == TYPE_INT) {
                        *(int *) (raw->data) = *reinterpret_cast<int *>(rec->data + col->offset) + set.rhs.int_val;
                    } else if (set.rhs.type == TYPE_FLOAT) {
                        *(float *) (raw->data) =
                                *reinterpret_cast<float *>(rec->data + col->offset) + set.rhs.float_val;
                    }
                    memcpy(rec->data + col->offset, raw->data, col->len);
                }
            }

            //先构建索引,防止唯一键冲突
            for (auto index : tab_.indexes){
                auto ix_handler = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
                char key[index.col_tot_len];
                int offset = 0;
                for (int i =0;i < index.col_num;i++ ){
                    memcpy(key + offset,rec->data + index.cols[i].offset, index.cols[i].len);
                    offset = offset + index.cols[i].len;
                }
                ix_handler->insert_entry(key,rid,context_->txn_);
            }

            // 更新记录（仅保留基础数据写入）
            fh_->update_record(rid, rec->data, context_);



        }

        return nullptr;
    }



    Rid &rid() override { return _abstract_rid; }
};