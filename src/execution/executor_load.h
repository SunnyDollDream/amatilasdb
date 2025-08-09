#pragma once

#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include <fstream>
#include <sstream>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>

class LoadExecutor : public AbstractExecutor {
private:
    TabMeta tab_;
    std::string tab_name_;
    std::string file_name_;
    RmFileHandle *fh_;
    SmManager *sm_manager_;
    std::vector<std::vector<Value>> data_rows_;
    size_t current_row_;
    Rid rid_;
    
    // 多线程读取相关成员
    static const int DEFAULT_THREAD_COUNT = 8;
    int thread_count_;
    
public:
    LoadExecutor(SmManager *sm_manager, const std::string &tab_name, const std::string &file_name, Context *context, int thread_count = DEFAULT_THREAD_COUNT) {
        sm_manager_ = sm_manager;
        tab_name_ = tab_name;
        file_name_ = file_name;
        tab_ = sm_manager_->db_.get_table(tab_name);
        fh_ = sm_manager_->fhs_.at(tab_name).get();
        context_ = context;
        current_row_ = 0;
        thread_count_ = thread_count;
        
        // 多线程读取CSV文件数据
        load_data_from_file_multithread();
    }

    void load_data_from_file_multithread();
    void load_data_from_file();  // 保留原有单线程方法作为备选
    Value parse_value(const std::string &str, ColType type);
    std::vector<Value> parse_line(const std::string &line);
    
    void beginTuple() override;
    void nextTuple() override;
    std::unique_ptr<RmRecord> Next() override;
    bool is_end() const override;
    Rid &rid() override;
    const std::vector<ColMeta> &cols() const override;
    size_t tupleLen() const override;
    std::string getType() override { return "LoadExecutor"; }
    
    ColMeta get_col_offset(const TabCol &target) override {
        auto pos = get_col(cols(), target);
        return *pos;
    }
};