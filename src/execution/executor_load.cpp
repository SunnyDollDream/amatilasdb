#include "executor_load.h"
#include "recovery/log_manager.h"

void LoadExecutor::load_data_from_file() {
    std::ifstream file(file_name_);
    if (!file.is_open()) {
        throw RMDBError("Cannot open file: " + file_name_);
    }
    
    std::string line;
    bool is_first_line = true;  // 添加标志跟踪是否是第一行
    
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        
        // 跳过第一行（列名行）
        if (is_first_line) {
            is_first_line = false;
            continue;
        }
        
        std::vector<Value> row;
        std::stringstream ss(line);
        std::string cell;
        size_t col_idx = 0;
        
        while (std::getline(ss, cell, ',') && col_idx < tab_.cols.size()) {
            // 去除前后空格
            cell.erase(0, cell.find_first_not_of(" \t"));
            cell.erase(cell.find_last_not_of(" \t") + 1);
            
            Value val = parse_value(cell, tab_.cols[col_idx].type);
            row.push_back(val);
            col_idx++;
        }
        
        if (row.size() != tab_.cols.size()) {
            throw RMDBError("Column count mismatch in file: " + file_name_);
        }
        
        data_rows_.push_back(row);
    }
    
    file.close();
}

Value LoadExecutor::parse_value(const std::string &str, ColType type) {
    Value val;
    val.type = type;
    
    try {
        switch (type) {
            case TYPE_INT:
                val.set_int(std::stoi(str));
                break;
            case TYPE_FLOAT:
                val.set_float(std::stof(str));
                break;
            case TYPE_STRING:
                val.set_str(str);
                break;
            default:
                throw RMDBError("Unsupported column type");
        }
    } catch (const std::exception &e) {
        throw RMDBError("Failed to parse value: " + str + " as type " + std::to_string(type));
    }
    
    return val;
}

void LoadExecutor::load_record(RmFileHandle *file_handle,Page *page,int slot_no,char *record) {
    char *bitmap = page->get_data() + page->OFFSET_PAGE_HDR + sizeof(RmPageHdr);
    char *slots = bitmap + file_handle->get_file_hdr().bitmap_size;
    char *rec = slots + slot_no * file_handle->get_file_hdr().record_size;
    memcpy(rec, record, file_handle->get_file_hdr().record_size);
    Bitmap::set(bitmap, slot_no);
}

void LoadExecutor::load_records(const std::string &path, const std::string &table_name) {
    std::ifstream infile(path);
    TabMeta &tab_meta = sm_manager_->db_.get_table(table_name);
    RmFileHandle *file_handle = sm_manager_->fhs_.at(table_name).get();
    Page *page = new Page();
    RmPageHdr *page_hdr = reinterpret_cast<RmPageHdr *> (page->get_data()
                                                         + page->OFFSET_PAGE_HDR);
    char *bitmap = page->get_data() + page->OFFSET_PAGE_HDR + sizeof(RmPageHdr);
    page_hdr->next_free_page_no = INVALID_PAGE_ID;
    page_hdr->num_records = 0;
    Bitmap::init(bitmap, file_handle->get_file_hdr().bitmap_size);
    int page_no = 1;

    // 决赛只有一个主键索引
//    IxIndexHandle *index_handle = nullptr;
//    if (tab_meta.indexes.size() > 0) {
//        index_handle =
//                sm_manager->ihs_.at(sm_manager->get_ix_manager()->get_index_name(
//                        table_name,
//                        tab_meta.indexes[0].cols)).get();
//    }

    char rec_data[file_handle->get_file_hdr().record_size];
    std::string tumple;
    std::getline(infile, tumple);// 第一行是列名，跳过
    while (std::getline(infile, tumple)) {// 逐行读取文件,一条记录一行
        std::istringstream iss(tumple);
        std::string value;
        int i = 0;
        while (std::getline(iss, value, ',')) {
            ColMeta &col_meta = tab_meta.cols[i++];
            char data[col_meta.len];
            switch (col_meta.type) {
                case TYPE_INT: {
                    int data_int = std::stoi(value);
                    *(int *) (data) = data_int;
                    break;
                }
                case TYPE_FLOAT: {
                    float data_float = std::stof(value);
                    *(float *) (data) = data_float;
                    break;
                }
                case TYPE_STRING:
                case TYPE_DATETIME: {
                    memset(data, 0, col_meta.len);
                    memcpy(data, value.c_str(), value.length());
                    break;
                }
            }
            memcpy(rec_data + col_meta.offset, data, col_meta.len);
        }
        // 将记录插入到页中
        load_record(file_handle, page, page_hdr->num_records, rec_data);
        page_hdr->num_records++;
        // 插入索引
//        if (index_handle != nullptr) {
//            char key[tab_meta.indexes[0].col_tot_len];
//            tab_meta.indexes[0].get_key(rec_data, key);
//            index_handle->insert_clustered_index_entry(key,
//                                                       {page_no,
//                                                        page_hdr->num_records},
//                                                       nullptr);
//        }
        if (page_hdr->num_records
            == file_handle->get_file_hdr().num_records_per_page) {
            // 页满，写入磁盘
            disk_manager_->write_page(file_handle->GetFd(),
                                     page_no,
                                     page->get_data(),
                                     PAGE_SIZE);
            page_no++;
            memset(page->get_data(), 0, PAGE_SIZE);
            page_hdr->next_free_page_no =
                    file_handle->get_file_hdr().first_free_page_no;
            page_hdr->num_records = 0;
            Bitmap::init(bitmap, file_handle->get_file_hdr().bitmap_size);
        }
    }
    // 处理最后可能未满的页
    if (page_hdr->num_records
        == file_handle->get_file_hdr().num_records_per_page) {
        file_handle->set_file_hdr(page_no, -1);
    } else {
        disk_manager_->write_page(file_handle->GetFd(),
                                 page_no,
                                 page->get_data(),
                                 PAGE_SIZE);
        file_handle->set_file_hdr(page_no + 1, page_no);
    }
    disk_manager_->set_fd2pageno(file_handle->GetFd(), page_no + 1);
    delete page;
}

void LoadExecutor::beginTuple() {
    current_row_ = 0;
}

void LoadExecutor::nextTuple() {
//    if (current_row_ < data_rows_.size()) {
//        // 插入当前行数据
//        std::vector<Value> &values = data_rows_[current_row_];
//
//        // 创建记录
//        RmRecord rec(fh_->get_file_hdr().record_size);
//        for (size_t i = 0; i < values.size(); i++) {
//            auto &col = tab_.cols[i];
//            auto &val = values[i];
//
//            // 类型转换
//            if (col.type == TYPE_FLOAT && val.type == TYPE_INT) {
//                val.set_float(static_cast<float>(val.get_int()));
//                val.type = TYPE_FLOAT;
//            }
//
//            if (col.type != val.type) {
//                throw IncompatibleTypeError(coltype2str(col.type), coltype2str(val.type));
//            }
//
//            val.init_raw(col.len);
//            memcpy(rec.data + col.offset, val.raw->data, col.len);
//        }
//
//        // 插入记录
//        rid_ = fh_->insert_record(rec.data, context_);
//
//        // 记录日志
//        if (context_->log_mgr_ != nullptr) {
//            InsertLogRecord insert_log(context_->txn_->get_transaction_id(), rec, rid_, tab_name_, context_->txn_->get_prev_lsn());
//            lsn_t lsn = context_->log_mgr_->add_log_to_buffer(&insert_log);
//            context_->txn_->set_prev_lsn(lsn);
//        }
//
//        // 更新索引
//        for (auto &index : tab_.indexes) {
//            auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
//            char *key = new char[index.col_tot_len];
//            int offset = 0;
//            for (size_t j = 0; j < index.col_num; ++j) {
//                memcpy(key + offset, rec.data + index.cols[j].offset, index.cols[j].len);
//                offset += index.cols[j].len;
//            }
//
//            // 检查是否有重复键（假设所有索引都是唯一的）
//            std::vector<Rid> rids;
//            if (ih->get_value(key, &rids, context_->txn_)) {
//                delete[] key;
//                throw InternalError("Duplicate key violation on index");
//            }
//
//            ih->insert_entry(key, rid_, context_->txn_);
//            delete[] key;
//        }
//
//        current_row_++;
//    }

//    std::string str(data_recv);
//    int path_end = str.find(" into ");
//    //提取表名和文件路径
//    std::string path = str.substr(5, path_end - 5);
//    int table_name_start = path_end + 6;
//    int table_name_end = str.find(";");
//    std::string table_name = str.substr(table_name_start, table_name_end - table_name_start);

    // load_threads_pool_mutex.lock();
    // load_threads_pool.push_back(std::thread(load_records,
    //                                         path,
    //                                         table_name));
    // load_threads_pool_mutex.unlock();

    // // 添加成功响应消息
    // std::string success_msg = "Load command executed successfully\n";
    // memcpy(data_send, success_msg.c_str(), success_msg.length());
    // data_send[success_msg.length()] = '\0';
    // offset = success_msg.length();
//    try {
        load_records(file_name_, tab_name_);
        // 执行成功后发送响应
//        std::string success_msg = "Load command executed successfully\n";
//        memcpy(data_send, success_msg.c_str(), success_msg.length());
//        data_send[success_msg.length()] = '\0';
//        offset = success_msg.length();
//    } catch (const std::exception& e) {
        // 处理异常情况
//        std::string error_msg = "Load command failed: " + std::string(e.what()) + "\n";
//        memcpy(data_send, error_msg.c_str(), error_msg.length());
//        data_send[error_msg.length()] = '\0';
//        offset = error_msg.length();
//    }

//    if (write(fd, data_send, offset + 1) == -1) {
//        break;
//    }
//    continue;
}

std::unique_ptr<RmRecord> LoadExecutor::Next() {
    return nullptr;  // Load操作不返回记录
}

bool LoadExecutor::is_end() const {
    return current_row_ >= data_rows_.size();
}

Rid &LoadExecutor::rid() {
    return rid_;
}

const std::vector<ColMeta> &LoadExecutor::cols() const {
    return tab_.cols;
}

size_t LoadExecutor::tupleLen() const {
    return tab_.cols.back().offset + tab_.cols.back().len;
}