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

class ProjectionExecutor : public AbstractExecutor {
   private:
    std::unique_ptr<AbstractExecutor> prev_;        // 投影节点的儿子节点
    std::vector<ColMeta> cols_;                     // 需要投影的字段
    size_t len_;                                    // 字段总长度
    std::vector<size_t> sel_idxs_;

    Rid rid_;

   public:
    ProjectionExecutor(std::unique_ptr<AbstractExecutor> prev, const std::vector<TabCol> &sel_cols) {
        prev_ = std::move(prev);

        size_t curr_offset = 0;
        auto &prev_cols = prev_->cols();
        for (auto &sel_col : sel_cols) {
            auto pos = get_col(prev_cols, sel_col);
            sel_idxs_.push_back(pos - prev_cols.begin());
            auto col = *pos;
            col.offset = curr_offset;
            curr_offset += col.len;
            cols_.push_back(col);
        }
        len_ = curr_offset;
    }

    std::string getPrevType() const {
        return prev_->getType();
    }

    size_t tupleLen() const override {
        return len_;
    }
    std::string getType() override {
        if (getPrevType() == "FullTableCountExecutor") {
            return getPrevType();
        }

        return "ProjectionExecutor";
    }

    const std::vector<ColMeta> &cols() const override {
        return cols_;
    }

    ColMeta get_col_offset(const TabCol &target) override {
        auto pos = get_col(cols(), target);
        return *pos;
    }

    void beginTuple() override {
        prev_->beginTuple();
        rid_ = prev_->rid();
    }

    void nextTuple() override {
        prev_->nextTuple();
        rid_ = prev_->rid();

    }
    [[nodiscard]] bool is_end() const override {
        return prev_->is_end();
    }
    std::unique_ptr<RmRecord> Next() override {
        if (is_end()) {
            return nullptr;
        }
        auto prev_rec = prev_->Next();
        if (prev_rec == nullptr) {
            printf("Prev_rec is nullptr");
            return nullptr;
        }
        auto &prev_cols = prev_->cols();
        RmRecord rec(static_cast<int>(len_));
        for (size_t i = 0; i < cols().size(); i++) {
            auto &col = cols().at(i);
            auto pos = prev_cols.begin() + static_cast<long>(sel_idxs_.at(i));
            memcpy(rec.data + col.offset, prev_rec->data + pos->offset,
                   col.len);
        }

        return std::make_unique<RmRecord>(rec);
    }

    Rid &rid() override { return _abstract_rid; }
};