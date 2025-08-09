#pragma once

#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include <fstream>
#include <sstream>

class LoadExecutor : public AbstractExecutor {
private:
    TabMeta tab_;                   // 表的元数据
    std::string tab_name_;          // 表名称
    std::string file_name_;         // 数据文件名
    RmFileHandle *fh_;              // 表的数据文件句柄
    SmManager *sm_manager_;
    DiskManager *disk_manager_;
    std::vector<std::vector<Value>> data_rows_;  // 从文件读取的数据行
    size_t current_row_;            // 当前处理的行索引
    Rid rid_;                       // 插入的位置

public:
    LoadExecutor(SmManager *sm_manager, DiskManager *disk_manager,const std::string &tab_name, const std::string &file_name, Context *context) {
        sm_manager_ = sm_manager;
        disk_manager_ = disk_manager;
        tab_name_ = tab_name;
        file_name_ = file_name;
        tab_ = sm_manager_->db_.get_table(tab_name);
        fh_ = sm_manager_->fhs_.at(tab_name).get();
        context_ = context;
        current_row_ = 0;
        
        // 读取CSV文件数据
//        load_data_from_file();
    }

    void load_data_from_file();
    Value parse_value(const std::string &str, ColType type);
    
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

    void load_record(RmFileHandle *file_handle, Page *page, int slot_no, char *record);

    void load_records(const std::string &path, const std::string &table_name);
};