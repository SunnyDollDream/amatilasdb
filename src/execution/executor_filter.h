#pragma once

#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"

class FilterExecutor : public AbstractExecutor {
private:
    std::unique_ptr<AbstractExecutor> prev_;        // 子执行器
    std::vector<Condition> conds_;                  // 过滤条件
    Rid rid_;

public:
    FilterExecutor(std::unique_ptr<AbstractExecutor> prev, std::vector<Condition> conds) {
        prev_ = std::move(prev);
        conds_ = std::move(conds);
    }

    void beginTuple() override {
        prev_->beginTuple();
        rid_ = prev_->rid();
    }

    void nextTuple() override {
        prev_->nextTuple();
        rid_ = prev_->rid();
    }

    std::unique_ptr<RmRecord> Next() override {
        while (!prev_->is_end()) {
            auto record = prev_->Next();
            if (!record) {
                return nullptr;
            }

            if (evaluate_record_conditions(record.get())) {
                return record;
            }

            prev_->nextTuple();
        }
        return nullptr;
    }

    size_t tupleLen() const override {
        return prev_->tupleLen();
    }

    std::string getType() override {
        return "FilterExecutor";
    }

    const std::vector<ColMeta> &cols() const override {
        return prev_->cols();
    }

    bool is_end() const override {
        return prev_->is_end();
    }

    ColMeta get_col_offset(const TabCol &target) override {
        return prev_->get_col_offset(target);
    }

    Rid &rid() override { return _abstract_rid; }

private:
    bool evaluate_record_conditions(RmRecord* record) {
        for (const auto& cond : conds_) {
            if (!evaluate_condition(cond, record)) {
                return false;
            }
        }
        return true;
    }

    bool evaluate_condition(const Condition& cond, RmRecord* record) {
        Value lhs_val = get_col_value(cond.lhs_col, record);
        
        Value rhs_val;
        if (cond.is_rhs_val) {
            rhs_val = cond.rhs_val;
        } else {
            rhs_val = get_col_value(cond.rhs_col, record);
        }

        return compare_values(lhs_val, rhs_val, cond.op);
    }

    Value get_col_value(const TabCol& col, RmRecord* record) {
        auto col_meta = prev_->get_col_offset(col);
        char* data_ptr = record->data + col_meta.offset;
        
        Value val;
        val.type = col_meta.type;
        
        switch (col_meta.type) {
            case TYPE_INT:
                val.int_val = *(int*)data_ptr;
                break;
            case TYPE_FLOAT:
                val.float_val = *(float*)data_ptr;
                break;
            case TYPE_STRING:
                val.str_val = std::string(data_ptr, col_meta.len);
                val.str_val.resize(strlen(val.str_val.c_str()));
                break;
        }
        
        return val;
    }

    bool compare_values(const Value& lhs, const Value& rhs, CompOp op) {
        if (lhs.type != rhs.type) {
            return false;
        }
        
        int cmp_result = 0;
        
        switch (lhs.type) {
            case TYPE_INT:
                if (lhs.int_val < rhs.int_val) cmp_result = -1;
                else if (lhs.int_val > rhs.int_val) cmp_result = 1;
                else cmp_result = 0;
                break;
            case TYPE_FLOAT:
                if (lhs.float_val < rhs.float_val) cmp_result = -1;
                else if (lhs.float_val > rhs.float_val) cmp_result = 1;
                else cmp_result = 0;
                break;
            case TYPE_STRING:
                cmp_result = lhs.str_val.compare(rhs.str_val);
                break;
        }
        
        switch (op) {
            case OP_EQ: return cmp_result == 0;
            case OP_NE: return cmp_result != 0;
            case OP_LT: return cmp_result < 0;
            case OP_GT: return cmp_result > 0;
            case OP_LE: return cmp_result <= 0;
            case OP_GE: return cmp_result >= 0;
            default: return false;
        }
    }
};