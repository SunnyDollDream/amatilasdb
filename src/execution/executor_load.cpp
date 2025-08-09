#include "executor_load.h"
#include "recovery/log_manager.h"

// 多线程CSV读取实现
void LoadExecutor::load_data_from_file_multithread() {
    std::ifstream file(file_name_);
    if (!file.is_open()) {
        throw RMDBError("Cannot open file: " + file_name_);
    }
    
    // 跳过第一行（列名行）
    std::string header_line;
    if (!std::getline(file, header_line)) {
        throw RMDBError("Empty file: " + file_name_);
    }
    
    // 生产者-消费者队列
    std::queue<std::string> line_queue;
    std::mutex queue_mutex;
    std::condition_variable cv;
    std::atomic<bool> reading_finished{false};
    
    // 存储各线程解析结果
    std::vector<std::vector<std::vector<Value>>> thread_results(thread_count_);
    std::vector<std::exception_ptr> thread_exceptions(thread_count_, nullptr);
    
    // 生产者线程：读取文件行
    std::thread producer([&]() {
        try {
            std::string line;
            while (std::getline(file, line)) {
                if (line.empty()) continue;
                
                {
                    std::lock_guard<std::mutex> lock(queue_mutex);
                    line_queue.push(line);
                }
                cv.notify_one();
            }
        } catch (...) {
            // 生产者异常处理
        }
        
        reading_finished = true;
        cv.notify_all();
    });
    
    // 消费者线程：解析CSV行
    std::vector<std::thread> consumers;
    for (int i = 0; i < thread_count_; ++i) {
        consumers.emplace_back([&, i]() {
            try {
                while (true) {
                    std::unique_lock<std::mutex> lock(queue_mutex);
                    cv.wait(lock, [&] { 
                        return !line_queue.empty() || reading_finished.load(); 
                    });
                    
                    if (line_queue.empty() && reading_finished.load()) {
                        break;
                    }
                    
                    if (line_queue.empty()) {
                        continue;
                    }
                    
                    std::string line = line_queue.front();
                    line_queue.pop();
                    lock.unlock();
                    
                    // 解析这一行数据
                    auto row = parse_line(line);
                    thread_results[i].push_back(row);
                }
            } catch (...) {
                thread_exceptions[i] = std::current_exception();
            }
        });
    }
    
    // 等待所有线程完成
    producer.join();
    for (auto& consumer : consumers) {
        consumer.join();
    }
    
    file.close();
    
    // 检查是否有异常
    for (int i = 0; i < thread_count_; ++i) {
        if (thread_exceptions[i]) {
            std::rethrow_exception(thread_exceptions[i]);
        }
    }
    
    // 合并所有线程的结果
    for (const auto& result : thread_results) {
        data_rows_.insert(data_rows_.end(), result.begin(), result.end());
    }
    
    std::cout << "Multi-threaded CSV loading completed. Total rows: " 
              << data_rows_.size() << std::endl;
}

// 解析单行CSV数据
std::vector<Value> LoadExecutor::parse_line(const std::string &line) {
    std::vector<Value> row;
    std::stringstream ss(line);
    std::string cell;
    size_t col_idx = 0;
    
    while (std::getline(ss, cell, ',') && col_idx < tab_.cols.size()) {
        Value val = parse_value(cell, tab_.cols[col_idx].type);
        row.push_back(val);
        col_idx++;
    }
    
    if (row.size() != tab_.cols.size()) {
        throw RMDBError("Column count mismatch in line: " + line);
    }
    
    return row;
}

// 保留原有的单线程实现作为备选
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
//            cell.erase(0, cell.find_first_not_of(" \t"));
//            cell.erase(cell.find_last_not_of(" \t") + 1);
            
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

void LoadExecutor::beginTuple() {
    current_row_ = 0;
}

void LoadExecutor::nextTuple() {
    if (current_row_ < data_rows_.size()) {
        // 插入当前行数据
        std::vector<Value> &values = data_rows_[current_row_];
        
        // 创建记录
        RmRecord rec(fh_->get_file_hdr().record_size);
        for (size_t i = 0; i < values.size(); i++) {
            auto &col = tab_.cols[i];
            auto &val = values[i];
            
            // 类型转换
//            if (col.type == TYPE_FLOAT && val.type == TYPE_INT) {
//                val.set_float(static_cast<float>(val.get_int()));
//                val.type = TYPE_FLOAT;
//            }
//
//            if (col.type != val.type) {
//                throw IncompatibleTypeError(coltype2str(col.type), coltype2str(val.type));
//            }
            
            val.init_raw(col.len);
            memcpy(rec.data + col.offset, val.raw->data, col.len);
        }
        
        // 插入记录
        rid_ = fh_->insert_record(rec.data, context_);
        
        // 记录日志
        // if (context_->log_mgr_ != nullptr) {
        //     InsertLogRecord insert_log(context_->txn_->get_transaction_id(), rec, rid_, tab_name_, context_->txn_->get_prev_lsn());
        //     lsn_t lsn = context_->log_mgr_->add_log_to_buffer(&insert_log);
        //     context_->txn_->set_prev_lsn(lsn);
        // }
        
        // 更新索引
        // for (auto &index : tab_.indexes) {
        //     auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
        //     char *key = new char[index.col_tot_len];
        //     int offset = 0;
        //     for (size_t j = 0; j < index.col_num; ++j) {
        //         memcpy(key + offset, rec.data + index.cols[j].offset, index.cols[j].len);
        //         offset += index.cols[j].len;
        //     }
            
        //     // 检查是否有重复键（假设所有索引都是唯一的）
        //     std::vector<Rid> rids;
        //     if (ih->get_value(key, &rids, context_->txn_)) {
        //         delete[] key;
        //         throw InternalError("Duplicate key violation on index");
        //     }
            
        //     ih->insert_entry(key, rid_, context_->txn_);
        //     delete[] key;
        // }
        
        current_row_++;
    }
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