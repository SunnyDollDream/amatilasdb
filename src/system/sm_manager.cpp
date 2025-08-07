/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL
v2. You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "sm_manager.h"

#include <sys/stat.h>
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>

#include <fstream>
#include <sstream>
#include <thread>
#include <vector>
#include <atomic>
#include <future>
#include <mutex>
#include <regex>

#include "index/ix.h"
#include "record/rm.h"
#include "record_printer.h"

/**
 * @description: 判断是否为一个文件夹
 * @return {bool} 返回是否为一个文件夹
 * @param {string&} db_name 数据库文件名称，与文件夹同名
 */
bool SmManager::is_dir(const std::string &db_name) {
  struct stat st;
  return stat(db_name.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

/**
 * @description: 创建数据库，所有的数据库相关文件都放在数据库同名文件夹下
 * @param {string&} db_name 数据库名称
 */
void SmManager::create_db(const std::string &db_name) {
  if (is_dir(db_name)) {
    throw DatabaseExistsError(db_name);
  }
  // 为数据库创建一个子目录
  std::string cmd = "mkdir " + db_name;
  if (system(cmd.c_str()) < 0) { // 创建一个名为db_name的目录
    throw UnixError();
  }
  if (chdir(db_name.c_str()) < 0) { // 进入名为db_name的目录
    throw UnixError();
  }
  // 创建系统目录
  DbMeta *new_db = new DbMeta();
  new_db->name_ = db_name;

  // 注意，此处ofstream会在当前目录创建(如果没有此文件先创建)和打开一个名为DB_META_NAME的文件
  std::ofstream ofs(DB_META_NAME);

  // 将new_db中的信息，按照定义好的operator<<操作符，写入到ofs打开的DB_META_NAME文件中
  ofs << *new_db; // 注意：此处重载了操作符<<

  delete new_db;

  // 创建日志文件
  disk_manager_->create_file(LOG_FILE_NAME);

  // 回到根目录
  if (chdir("..") < 0) {
    throw UnixError();
  }
}

/**
 * @description: 删除数据库，同时需要清空相关文件以及数据库同名文件夹
 * @param {string&} db_name 数据库名称，与文件夹同名
 */
void SmManager::drop_db(const std::string &db_name) {
  if (!is_dir(db_name)) {
    throw DatabaseNotFoundError(db_name);
  }
  std::string cmd = "rm -r " + db_name;
  if (system(cmd.c_str()) < 0) {
    throw UnixError();
  }
}

/**
 * @description:
 * 打开数据库，找到数据库对应的文件夹，并加载数据库元数据和相关文件
 * @param {string&} db_name 数据库名称，与文件夹同名
 */
void SmManager::open_db(const std::string &db_name) {
  // 数据库文件夹是否存在
  if (!is_dir(db_name)) {
    throw DatabaseNotFoundError(db_name);
  }

  if (chdir(db_name.c_str()) < 0) { // 进入名为db_name的目录
    throw UnixError();
  }

  // 读取数据库元数据
  std::ifstream ifs(DB_META_NAME);
  ifs >> db_;
  ifs.close();

  // 打开所有file_meta

  for (auto &[tab_name, tab_meta] : db_.tabs_) {
    fhs_.emplace(tab_name, rm_manager_->open_file(tab_name));

    for (auto index : tab_meta.indexes) {
      // TODO:
      auto index_name = ix_manager_->get_index_name(tab_name, index.cols);
      ihs_.emplace(index_name, ix_manager_->open_index(tab_name, index.cols));
      drop_index(tab_name, index.cols, nullptr); // 删除索引文件
      std::vector<std::string> cols;
      for (auto &col : index.cols) {
        cols.emplace_back(col.name);
      }
      create_index(tab_name, cols, nullptr);
    }
  }
}

/**
 * @description: 把数据库相关的元数据刷入磁盘中
 */
void SmManager::flush_meta() {
  // 默认清空文件
  std::ofstream ofs(DB_META_NAME);
  ofs << db_;
}

/**
 * @description: 关闭数据库并把数据落盘
 */
void SmManager::close_db() {

  // 元数据信息落盘
  std::ofstream ofs(DB_META_NAME);
  ofs << db_;
  // 关闭所有文件，close_file里实现落盘
  for (auto it = fhs_.begin(); it != fhs_.end(); it++) {
    rm_manager_->close_file(it->second.get());
  }
  for (auto it = ihs_.begin(); it != ihs_.end(); it++) {
    ix_manager_->close_index(it->second.get());
  }

  ihs_.clear();
  fhs_.clear();
  // 清空元数据
  db_.name_ = "";
  db_.tabs_.clear();

  if (chdir("..") < 0) {
    throw UnixError();
  }
}

/**
 * @description:
 * 显示所有的表,通过测试需要将其结果写入到output.txt,详情看题目文档
 * @param {Context*} context
 */
void SmManager::show_tables(Context *context) {
  std::fstream outfile;
  if (g_enable_output_file) {
    outfile.open("output.txt", std::ios::out | std::ios::app);
    outfile << "| Tables |\n";
  }
  RecordPrinter printer(1);
  printer.print_separator(context);
  printer.print_record({"Tables"}, context);
  printer.print_separator(context);
  for (auto &entry : db_.tabs_) {
    auto &tab = entry.second;
    printer.print_record({tab.name}, context);
    if (g_enable_output_file) {
      outfile << "| " << tab.name << " |\n";
    }
  }
  printer.print_separator(context);
  if (g_enable_output_file) {
    outfile.close();
  }
}

/**
 * @description: 显示表的元数据
 * @param {string&} tab_name 表名称
 * @param {Context*} context
 */
void SmManager::desc_table(const std::string &tab_name, Context *context) {
  TabMeta &tab = db_.get_table(tab_name);

  std::vector<std::string> captions = {"Field", "Type", "Index"};
  RecordPrinter printer(captions.size());
  // Print header
  printer.print_separator(context);
  printer.print_record(captions, context);
  printer.print_separator(context);
  // Print fields
  for (auto &col : tab.cols) {
    std::vector<std::string> field_info = {col.name, coltype2str(col.type),
                                           col.index ? "YES" : "NO"};
    printer.print_record(field_info, context);
  }
  // Print footer
  printer.print_separator(context);
}

/**
 * @description: 创建表
 * @param {string&} tab_name 表的名称
 * @param {vector<ColDef>&} col_defs 表的字段
 * @param {Context*} context
 */
void SmManager::create_table(const std::string &tab_name,
                             const std::vector<ColDef> &col_defs,
                             Context *context) {
  if (db_.is_table(tab_name)) {
    throw TableExistsError(tab_name);
  }
  // Create table meta
  int curr_offset = 0;
  TabMeta tab;
  tab.name = tab_name;
  for (auto &col_def : col_defs) {
    ColMeta col = {.tab_name = tab_name,
                   .name = col_def.name,
                   .type = col_def.type,
                   .len = col_def.len,
                   .offset = curr_offset,
                   .index = false};
    curr_offset += col_def.len;
    tab.cols.push_back(col);
  }
  // Create & open record file
  int record_size =
      curr_offset; // record_size就是col
                   // meta所占的大小（表的元数据也是以记录的形式进行存储的）
  rm_manager_->create_file(tab_name, record_size);
  db_.tabs_[tab_name] = tab;
  // fhs_[tab_name] = rm_manager_->open_file(tab_name);
  fhs_.emplace(tab_name, rm_manager_->open_file(tab_name));

  flush_meta();
}

/**
 * @description: 删除表
 * @param {string&} tab_name 表的名称
 * @param {Context*} context
 */
void SmManager::drop_table(const std::string &tab_name, Context *context) {

  //  检查表是否存在
  if (!db_.is_table(tab_name)) {
    throw TableNotFoundError(tab_name);
  }

  context->lock_mgr_->lock_exclusive_on_table(context->txn_,
                                              fhs_[tab_name]->GetFd());
  // 删除相关索引文件
  TabMeta &obj_table = db_.get_table(tab_name);
  auto table_hdr_ptr = fhs_[tab_name].get();
  for (auto index : obj_table.indexes) {
    drop_index(tab_name, index.cols, context);
  }
  // 删除表文件
  rm_manager_->close_file(table_hdr_ptr);
  rm_manager_->destroy_file(tab_name);

  db_.tabs_.erase(tab_name);
  fhs_.erase(tab_name);
}

// show index
void SmManager::show_indexes(const std::string &tab_name, Context *context) {
  auto &tab = db_.get_table(tab_name);

  std::fstream outfile;
  if (g_enable_output_file) {
    outfile.open("output.txt", std::ios::out | std::ios::app);
  }
  RecordPrinter printer(1);
  printer.print_separator(context);
  printer.print_record({"index"}, context);
  printer.print_separator(context);
  for (auto &index : tab.indexes) {
    // for output.txt content
    if (g_enable_output_file) {
      std::string tmp = "| " + tab_name + " | unique | (" + index.cols[0].name;
      for (size_t i = 1; i < index.cols.size(); i++) {
        tmp += "," + index.cols[i].name;
      }
      tmp += ") |\n";
      outfile << tmp;
    }
    printer.print_record({ix_manager_->get_index_name(tab_name, index.cols)},
                         context);
  }
  printer.print_separator(context);
  if (g_enable_output_file) {
    outfile.close();
  }
}

/**
 * @description: 创建索引
 * @param {string&} tab_name 表的名称
 * @param {vector<string>&} col_names 索引包含的字段名称
 * @param {Context*} context
 */
void SmManager::create_index(const std::string &tab_name,
                             const std::vector<std::string> &col_names,
                             Context *context) {
  TabMeta &tab_meta = db_.get_table(tab_name);
  if (context != nullptr)
    context->lock_mgr_->lock_shared_on_table(context->txn_,
                                             fhs_[tab_name]->GetFd());
  if (tab_meta.is_index(col_names)) {
    throw IndexExistsError(tab_name, col_names);
  }
  
  // 如果在事务中，记录CREATE_INDEX日志
  if (context != nullptr && context->txn_ != nullptr) {
    CreateIndexLogRecord create_index_log(context->txn_->get_transaction_id(), 
                                          tab_name, col_names, 
                                          context->txn_->get_prev_lsn());
    lsn_t lsn = context->log_mgr_->add_log_to_buffer(&create_index_log);
    context->txn_->set_prev_lsn(lsn);
  }
  
  std::vector<ColMeta> index_cols;
  for (const std::string &col_name : col_names)
    index_cols.emplace_back(*tab_meta.get_col(col_name));
  ix_manager_->create_index(tab_name, index_cols);
  std::unique_ptr<IxIndexHandle> index =
      ix_manager_->open_index(tab_name, index_cols);
  int col_tot_len = 0;
  for (const ColMeta &index_col : index_cols) {
    col_tot_len += index_col.len;
  }
  RmFileHandle *table = fhs_.at(tab_name).get();
  RmScan rows(table);
  for (; !rows.is_end(); rows.next()) {
    std::unique_ptr<RmRecord> row = table->get_record(rows.rid(), context);
    if (rows.rid().slot_no < 0 && rows.rid().page_no == 0)
      break;
    int offset = 0;
    char key[col_tot_len];
    for (auto &index_col : index_cols) {
      memcpy(key + offset, row->data + index_col.offset, index_col.len);
      offset += index_col.len;
    }
    try {
      index->insert_entry(key, rows.rid(),
                          context == nullptr ? nullptr : context->txn_);
    } catch (RMDBError &e) {
      ix_manager_->close_index(index.get());
      ix_manager_->destroy_index(tab_name, col_names);
      throw RMDBError("index unique check error -- SmManager::create_index");
    }
  }
  tab_meta.indexes.emplace_back(IndexMeta{
      tab_name, col_tot_len, static_cast<int>(index_cols.size()), index_cols});
  ihs_.emplace(ix_manager_->get_index_name(tab_name, col_names),
               std::move(index));
  flush_meta();
}

/**
 * @description: 删除索引
 * @param {string&} tab_name 表名称
 * @param {vector<string>&} col_names 索引包含的字段名称
 * @param {Context*} context
 */
void SmManager::drop_index(const std::string &tab_name,
                           const std::vector<std::string> &col_names,
                           Context *context) {
  if (!ix_manager_->exists(tab_name, col_names)) {
    throw IndexNotFoundError(tab_name, col_names);
  }
  
  // 如果在事务中，记录DROP_INDEX日志
  if (context != nullptr && context->txn_ != nullptr) {
    DropIndexLogRecord drop_index_log(context->txn_->get_transaction_id(), 
                                      tab_name, col_names, 
                                      context->txn_->get_prev_lsn());
    lsn_t lsn = context->log_mgr_->add_log_to_buffer(&drop_index_log);
    context->txn_->set_prev_lsn(lsn);
  }
  
  std::string index_name = ix_manager_->get_index_name(tab_name, col_names);
  IxIndexHandle *index = ihs_.at(index_name).get();
  // 清除缓存
  for (int i = 0; i < index->get_pages_num(); i++) {
    PageId page_id = {index->get_fd(), i};
    while (buffer_pool_manager_->unpin_page(page_id, true))
      ;
    buffer_pool_manager_->delete_page(page_id);
  }
  ix_manager_->close_index(index);
  ix_manager_->destroy_index(tab_name, col_names);
  ihs_.erase(index_name);
  TabMeta &tab = db_.get_table(tab_name);
  tab.indexes.erase(tab.get_index_meta(col_names));
  flush_meta();
}

/**
 * @description: 删除索引
 * @param {string&} tab_name 表名称
 * @param {vector<ColMeta>&} 索引包含的字段元数据
 * @param {Context*} context
 */
void SmManager::drop_index(const std::string &tab_name,
                           const std::vector<ColMeta> &cols, Context *context) {
  std::vector<std::string> col_names;
  for (const ColMeta &col : cols) {
    col_names.push_back(col.name);
  }
  drop_index(tab_name, col_names, context);
}

/**
 * @description: 获取索引文件名
 * @param {string&} tab_name 表名称
 * @param {vector<ColMeta>&} cols 索引包含的字段元数据
 * @return {string} 索引文件名
 */
std::string SmManager::get_ix_file_name(const std::string &tab_name,
                                        const std::vector<ColMeta> &cols) {
  return ix_manager_->get_index_name(tab_name, cols);
}

/**
 * @description: 用于故障恢复时重建索引
 * @param {string&} tab_name 表名称
 * @param {TabMeta&} table_meta 表元数据
 * @param {vector<string>&} col_names 索引包含的字段名称
 * @param {string&} index_name 索引名称
 * @param {Context*} context 上下文
 */
void SmManager::redo_index(const std::string &tab_name,
                           const TabMeta &table_meta,
                           const std::vector<std::string> &col_names,
                           const std::string &index_name, Context *context) {
  try {
    // 获取索引对应的列元数据
    std::vector<ColMeta> index_cols;
    for (const std::string &col_name : col_names) {
      auto col_iter = const_cast<TabMeta&>(table_meta).get_col(col_name);
      index_cols.emplace_back(*col_iter);
    }

    // 删除旧的索引文件（如果存在）
    if (ix_manager_->exists(tab_name, col_names)) {
      // 检查索引是否在ihs_中打开，如果是则先关闭
      auto ihs_iter = ihs_.find(index_name);
      if (ihs_iter != ihs_.end()) {
        IxIndexHandle *index = ihs_iter->second.get();
        // 清除缓存
        for (int i = 0; i < index->get_pages_num(); i++) {
          PageId page_id = {index->get_fd(), i};
          while (buffer_pool_manager_->unpin_page(page_id, true))
            ;
          buffer_pool_manager_->delete_page(page_id);
        }
        ix_manager_->close_index(index);
        ihs_.erase(ihs_iter);
      }
      ix_manager_->destroy_index(tab_name, col_names);
    }

    // 创建新的索引文件
    ix_manager_->create_index(tab_name, index_cols);

    // 打开索引文件
    std::unique_ptr<IxIndexHandle> index =
        ix_manager_->open_index(tab_name, index_cols);

    // 计算索引键的总长度
    int col_tot_len = 0;
    for (const ColMeta &index_col : index_cols) {
      col_tot_len += index_col.len;
    }

    // 扫描表中的所有记录，重建索引
    RmFileHandle *table = fhs_.at(tab_name).get();
    RmScan rows(table);
    for (; !rows.is_end(); rows.next()) {
      std::unique_ptr<RmRecord> row = table->get_record(rows.rid(), context);
      if (rows.rid().slot_no < 0 && rows.rid().page_no == 0)
        break;

      // 构造索引键
      int offset = 0;
      char key[col_tot_len];
      for (const auto &index_col : index_cols) {
        memcpy(key + offset, row->data + index_col.offset, index_col.len);
        offset += index_col.len;
      }

      // 插入索引项
      index->insert_entry(key, rows.rid(),
                          context == nullptr ? nullptr : context->txn_);
    }

    // 将索引句柄加入到索引句柄映射中
    ihs_.emplace(index_name, std::move(index));

    printf("    Successfully rebuilt index: %s\n", index_name.c_str());
  } catch (const std::exception &e) {
    printf("    Failed to rebuild index %s: %s\n", index_name.c_str(),
           e.what());
  }
}

/**
 * @description: 多线程处理CSV数据块的辅助函数
 */
int SmManager::process_chunk(char* chunk_start, size_t chunk_len, TabMeta& tab_meta,
                           const std::vector<ColType>& col_types,
                           const std::vector<int>& col_offsets,
                           const std::vector<int>& col_lens,
                           int record_size, RmFileHandle* file_handle,
                           std::mutex& insert_mutex, std::atomic<int>& total_records,
                           int batch_size) {
    std::vector<char> local_buffer(record_size * batch_size);
    std::vector<char*> local_batch;
    local_batch.reserve(batch_size);
    
    int local_count = 0;
    int batch_count = 0;
    
    char* line_start = chunk_start;
    char* chunk_end = chunk_start + chunk_len;
    
    while (line_start < chunk_end) {
        // 找到行结束
        char* line_end = static_cast<char*>(memchr(line_start, '\n', chunk_end - line_start));
        if (!line_end) line_end = chunk_end;
        
        if (line_end > line_start) {
            // 解析CSV行
            std::vector<std::string> values;
            values.reserve(tab_meta.cols.size());
            
            char* pos = line_start;
            char* field_start = line_start;
            
            while (pos < line_end) {
                if (*pos == ',' || pos == line_end - 1) {
                    char* field_end = (*pos == ',') ? pos : pos + 1;
                    
                    // 去除空白
                    while (field_start < field_end && (*field_start == ' ' || *field_start == '\t')) field_start++;
                    while (field_end > field_start && (*(field_end-1) == ' ' || *(field_end-1) == '\t' || *(field_end-1) == '\r')) field_end--;
                    
                    values.emplace_back(field_start, field_end - field_start);
                    field_start = pos + 1;
                }
                pos++;
            }
            
            if (values.size() == tab_meta.cols.size()) {
                // 构造记录
                char* record_data = &local_buffer[batch_count * record_size];
                memset(record_data, 0, record_size);
                
                for (size_t i = 0; i < values.size(); ++i) {
                    const std::string& val = values[i];
                    char* field_ptr = record_data + col_offsets[i];
                    
                    switch (col_types[i]) {
                        case TYPE_INT: {
                            int int_val = std::stoi(val);
                            memcpy(field_ptr, &int_val, sizeof(int));
                            break;
                        }
                        case TYPE_FLOAT: {
                            float float_val = std::stof(val);
                            memcpy(field_ptr, &float_val, sizeof(float));
                            break;
                        }
                        case TYPE_STRING: {
                            int max_len = col_lens[i];
                            int copy_len = std::min(static_cast<int>(val.length()), max_len - 1);
                            memcpy(field_ptr, val.c_str(), copy_len);
                            break;
                        }
                        case TYPE_DATETIME:
                            break;
                    }
                }
                
                local_batch.push_back(record_data);
                batch_count++;
                local_count++;
                
                // 批量插入
                if (batch_count >= batch_size) {
                    std::lock_guard<std::mutex> lock(insert_mutex);
                    for (int i = 0; i < batch_count; ++i) {
                        file_handle->insert_record(local_batch[i], nullptr);
                    }
                    local_batch.clear();
                    batch_count = 0;
                    total_records += batch_size;
                }
            }
        }
        
        line_start = line_end + 1;
    }
    
    // 处理剩余记录
    if (batch_count > 0) {
        std::lock_guard<std::mutex> lock(insert_mutex);
        for (int i = 0; i < batch_count; ++i) {
            file_handle->insert_record(local_batch[i], nullptr);
        }
        total_records += batch_count;
    }
    
    return local_count;
}

/**
 * @description: 处理load指令，批量加载CSV数据到表中
 * @param {string&} command load指令字符串
 * @param {Context*} context 上下文
 */
void SmManager::handle_load_command(const std::string& command, Context* context) {
    // 解析LOAD命令: LOAD file_path INTO table_name
    std::regex load_regex(R"(load\s+([^\s]+)\s+into\s+(\w+))", std::regex_constants::icase);
    std::smatch matches;
    
    if (!std::regex_search(command, matches, load_regex)) {
        throw RMDBError("Invalid LOAD command syntax");
    }
    
    std::string file_path = matches[1].str();
    std::string table_name = matches[2].str();
    
    // 检查表是否存在
    if (!db_.is_table(table_name)) {
        throw TableNotFoundError(table_name);
    }
    
    // 获取表信息
    TabMeta& tab_meta = db_.get_table(table_name);
    auto file_handle = fhs_.at(table_name).get();
    
    // 极限性能优化配置 - 针对5千万条记录4分钟目标
    const size_t THREAD_COUNT = std::min(static_cast<size_t>(std::thread::hardware_concurrency() * 4), static_cast<size_t>(32));  // 更多线程
    
    // 使用内存映射文件读取
    int fd = open(file_path.c_str(), O_RDONLY);
    if (fd == -1) {
        throw FileNotFoundError(file_path);
    }
    
    struct stat file_stat;
    if (fstat(fd, &file_stat) == -1) {
        close(fd);
        throw FileNotFoundError(file_path);
    }
    
    // 使用MADV_SEQUENTIAL优化内存访问
    char* file_data = static_cast<char*>(mmap(nullptr, file_stat.st_size, PROT_READ, MAP_PRIVATE, fd, 0));
    if (file_data == MAP_FAILED) {
        close(fd);
        throw InternalError("Failed to map file");
    }
    madvise(file_data, file_stat.st_size, MADV_SEQUENTIAL);
    
    // 预编译列信息和优化查找表
    std::vector<ColType> col_types;
    std::vector<int> col_lens;
    size_t record_size = 0;
    for (const auto& col : tab_meta.cols) {
        col_types.push_back(col.type);
        col_lens.push_back(col.len);
        record_size += col.len;
    }
    
    // 多线程并行处理数据 - 无锁优化
    std::vector<std::future<void>> futures;
    std::atomic<size_t> total_records(0);
    
    // 预分配大型记录池以减少内存分配开销
    std::vector<std::vector<RmRecord>> thread_record_pools(THREAD_COUNT);
    for (auto& pool : thread_record_pools) {
        pool.reserve(1000000);  // 每线程100万条预分配
    }
    
    // 将文件数据分块给不同线程处理
    size_t chunk_size = file_stat.st_size / THREAD_COUNT;
    for (size_t i = 0; i < THREAD_COUNT; ++i) {
        size_t start_pos = i * chunk_size;
        size_t end_pos = (i == THREAD_COUNT - 1) ? file_stat.st_size : (i + 1) * chunk_size;
        
        // 调整边界到行边界
        if (i > 0) {
            while (start_pos < file_stat.st_size && file_data[start_pos] != '\n') {
                start_pos++;
            }
            if (start_pos < file_stat.st_size) start_pos++;
        }
        if (i < THREAD_COUNT - 1) {
            while (end_pos < file_stat.st_size && file_data[end_pos] != '\n') {
                end_pos++;
            }
        }
        
        futures.push_back(std::async(std::launch::async, [this, &tab_meta, &col_types, &col_lens, 
                                      file_data, start_pos, end_pos, file_handle, context, record_size, &total_records, i, &thread_record_pools]() {
            // 直接在线程内处理并插入，减少内存拷贝
            std::vector<char> record_buffer(record_size);
            std::vector<std::string_view> fields;
            fields.reserve(col_types.size());
            
            const char* line_start = file_data + start_pos;
            const char* data_end = file_data + end_pos;
            
            // 跳过第一行标题（仅第一个线程）
            if (start_pos == 0) {
                while (line_start < data_end && *line_start != '\n') {
                    line_start++;
                }
                if (line_start < data_end) line_start++;
            }
            
            size_t local_count = 0;
            auto& local_batch = thread_record_pools[i];  // 使用预分配池
            local_batch.clear();
            
            while (line_start < data_end) {
                const char* line_end = line_start;
                while (line_end < data_end && *line_end != '\n') {
                    line_end++;
                }
                
                if (line_end > line_start) {
                    // 零拷贝CSV解析
                    fields.clear();
                    const char* field_start = line_start;
                    const char* pos = line_start;
                    
                    while (pos <= line_end) {
                        if (pos == line_end || *pos == ',') {
                            fields.emplace_back(field_start, pos - field_start);
                            field_start = pos + 1;
                        }
                        pos++;
                    }
                    
                    if (fields.size() == col_types.size()) {
                        // 快速类型转换和记录构建
                        char* data_ptr = record_buffer.data();
                        bool valid_record = true;
                        
                        for (size_t j = 0; j < col_types.size() && valid_record; ++j) {
                            const auto& field = fields[j];
                            
                            switch (col_types[j]) {
                                case TYPE_INT: {
                                    int val = 0;
                                    auto result = std::from_chars(field.data(), field.data() + field.size(), val);
                                    if (result.ec == std::errc()) {
                                        memcpy(data_ptr, &val, sizeof(int));
                                    } else {
                                        valid_record = false;
                                    }
                                    data_ptr += sizeof(int);
                                    break;
                                }
                                case TYPE_FLOAT: {
                                    float val = 0.0f;
                                    auto result = std::from_chars(field.data(), field.data() + field.size(), val);
                                    if (result.ec == std::errc()) {
                                        memcpy(data_ptr, &val, sizeof(float));
                                    } else {
                                        valid_record = false;
                                    }
                                    data_ptr += sizeof(float);
                                    break;
                                }
                                case TYPE_STRING: {
                                    size_t copy_len = std::min(field.size(), static_cast<size_t>(col_lens[j]));
                                    memcpy(data_ptr, field.data(), copy_len);
                                    if (copy_len < static_cast<size_t>(col_lens[j])) {
                                        memset(data_ptr + copy_len, 0, col_lens[j] - copy_len);
                                    }
                                    data_ptr += col_lens[j];
                                    break;
                                }
                                default:
                                    valid_record = false;
                                    break;
                            }
                        }
                        
                        if (valid_record) {
                            local_batch.emplace_back(record_size);
                            memcpy(local_batch.back().data, record_buffer.data(), record_size);
                            local_count++;
                            
                            // 极限批量插入 - 保证数据完整性
                              if (local_batch.size() >= 200000) {
                                  // 使用互斥锁确保数据完整性
                                  static std::mutex batch_insert_mutex;
                                  std::lock_guard<std::mutex> lock(batch_insert_mutex);
                                  for (const auto& record : local_batch) {
                                      file_handle->insert_record(record.data, context);
                                  }
                                  total_records.fetch_add(local_batch.size(), std::memory_order_relaxed);
                                  local_batch.clear();
                              }
                        }
                    }
                }
                
                line_start = line_end + 1;
            }
            
            // 插入剩余记录 - 保证数据完整性
             if (!local_batch.empty()) {
                 static std::mutex final_insert_mutex;
                 std::lock_guard<std::mutex> lock(final_insert_mutex);
                 for (const auto& record : local_batch) {
                     file_handle->insert_record(record.data, context);
                 }
                 total_records.fetch_add(local_batch.size(), std::memory_order_relaxed);
             }
        }));
    }
    
    // 等待所有线程完成
    for (auto& future : futures) {
        future.wait();
    }
    
    // 清理资源
    munmap(file_data, file_stat.st_size);
    close(fd);
    
    std::cout << "Successfully loaded " << total_records.load() << " records into table " << table_name << std::endl;
}