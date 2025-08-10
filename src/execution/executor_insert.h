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
#include "recovery/log_manager.h"
#include <iostream>
// 声明全局变量
extern std::unique_ptr<TransactionManager> txn_manager;

class InsertExecutor : public AbstractExecutor {
   private:
    TabMeta tab_;                   // 表的元数据
    std::vector<Value> values_;     // 需要插入的数据
    RmFileHandle *fh_;              // 表的数据文件句柄
    std::string tab_name_;          // 表名称
    Rid rid_;                       // 插入的位置，由于系统默认插入时不指定位置，因此当前rid_在插入后才赋值
    SmManager *sm_manager_;

   public:
    InsertExecutor(SmManager *sm_manager, const std::string &tab_name, std::vector<Value> values, Context *context) {
        sm_manager_ = sm_manager;
        tab_ = sm_manager_->db_.get_table(tab_name);
        values_ = values;
        tab_name_ = tab_name;
        if (values.size() != tab_.cols.size()) {
            throw InvalidValueCountError();
        }
        fh_ = sm_manager_->fhs_.at(tab_name).get();
        context_ = context;
    };

    std::unique_ptr<RmRecord> Next() override {
        // Make record buffer
        RmRecord record(fh_->get_file_hdr().record_size);
        for (size_t i = 0; i < values_.size(); i++) {
            auto &col = tab_.cols[i];
            auto &val = values_[i];
            if (col.type != val.type) {
                // if (col.type == TYPE_FLOAT && val.type == TYPE_INT) {
                //     val.f_ = (float)val.i_;
                //     val.type = TYPE_FLOAT;
                // } else {
                //     throw IncompatibleTypeError(coltype2str(col.type), coltype2str(val.type));
                // }
            }
            val.init_raw(col.len);
            memcpy(record.data + col.offset, val.raw->data, col.len);
        }

        // 检查唯一性约束
        std::vector<std::vector<char>> key_v;
        bool Find_DeleteWriteConfig = true;
        for(size_t i = 0; i < tab_.indexes.size(); ++i) {
            auto& index = tab_.indexes[i];
            auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
            std::vector<char> key(index.col_tot_len);
            int offset = 0;
            for(int j = 0; j < index.col_num; ++j) {
                memcpy(key.data() + offset, record.data + index.cols[j].offset, index.cols[j].len);
                offset += index.cols[j].len;
            }
            Rid *rid = new Rid();
            if(!ih->unique_check(key.data(), context_->txn_, rid)) {
            
                throw RMDBError("insert error");
            }
            key_v.push_back(std::move(key));
            delete rid;
        }

        if(Find_DeleteWriteConfig){// 不是冲突记录并且可见，需要增加新纪录
            rid_ = fh_->insert_record(record.data, context_);
            for(size_t i =0;i<key_v.size();i++){
                auto& index = tab_.indexes[i];
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
                ih->insert_entry(key_v[i].data(), rid_, context_->txn_);
                // f = (ih->insert_entry(key, rid_, context_->txn_) != -1) &f;
            }
        }

        // 记录INSERT日志
        InsertLogRecord log_record(context_->txn_->get_transaction_id(), record, rid_, tab_name_);
        log_record.prev_lsn_ = context_->txn_->get_prev_lsn();
        lsn_t lsn = context_->log_mgr_->add_log_to_buffer(&log_record);
        context_->txn_->set_prev_lsn(lsn);

              // 添加事务记录
        // 创建WriteRecord（主要的回滚机制）
        WriteRecord* write_record = new WriteRecord(WType::INSERT_TUPLE, tab_name_, rid_);
        context_->txn_->append_write_record(write_record);
        
        // 创建撤销日志（用于MVCC版本管理）
        UndoLog undo_log;
        undo_log.is_deleted_ = false;  // INSERT操作不是删除
        
        // 设置修改的字段（所有字段都被"修改"了）
        undo_log.modified_fields_.resize(tab_.cols.size(), true);


          // INSERT操作通常没有前一个版本（除非是对已删除记录的插入）
        undo_log.prev_version_ = UndoLink{};
        undo_log.tuple_test_ = nullptr;  // 保存完整记录
        undo_log.tuple_last_ = new RmRecord(record);  // 保存插入后的记录
        undo_log.ts_ = INVALID_TS;  // 初始时间戳为无效值，表示尚未提交
        
        // 添加撤销日志到事务
        UndoLink undo_link = context_->txn_->AppendUndoLog(std::move(undo_log));
        // 更新版本链头部
        VersionUndoLink version_link{undo_link, true,  context_->txn_->get_transaction_id(),false};  // in_progress = true
        txn_manager->UpdateVersionLink(rid_, version_link);

        return nullptr;
    }

    
    Rid &rid() override { return rid_; }

      bool check_DeleteVision(Rid *rid,const RmRecord &record) {//检查是否是删除写入冲突
        bool ret = false;
        auto read_view = context_->txn_->GetReadView(txn_manager.get());
        auto version_link = txn_manager->GetVersionLink(*rid);
        auto config_record = fh_->get_record(*rid, context_); // 获取冲突的记录
        // 没有版本链，可能是从磁盘中加载来的，没有被删除 || 版本链的最后一个记录类型不是删除 || 不是冲突记录
        if(!version_link || !version_link->last_is_deleted_ || strncmp(config_record->data, record.data, config_record->size) != 0){
            return ret;
        }
        //如果确实是冲突删除的记录，检查是否可见
        ret = true;
        if (!read_view->IsVisible(version_link->last_txn_id_)) { // 如果不可见，直接throw异常
            throw TransactionAbortException(context_->txn_->get_transaction_id(), 
                                                    AbortReason::DEADLOCK_PREVENTION);
        }
        // 如果可见，没有必要增加新纪录
        return ret;
    }


};