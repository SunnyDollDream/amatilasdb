/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "rm_file_handle.h"
#include "transaction/transaction_manager.h"

void update_file_hdr(DiskManager* disk_manager, int fd, const RmFileHdr& file_hdr) {
    disk_manager->write_page(fd, RM_FILE_HDR_PAGE, (char*)&file_hdr, sizeof(RmFileHdr));
}
/**
 * @description: 获取当前表中记录号为rid的记录
 * @param {Rid&} rid 记录号，指定记录的位置
 * @param {Context*} context
 * @return {unique_ptr<RmRecord>} rid对应的记录对象指针
 */
std::unique_ptr<RmRecord> RmFileHandle::get_record(const Rid& rid, Context* context) const {
    RmPageHandle page_handle = fetch_page_handle(rid.page_no);

    if (!Bitmap::is_set(page_handle.bitmap, rid.slot_no)) {
        buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
        throw RecordNotFoundError(rid.page_no, rid.slot_no); // 明确异常类型
    }

    char* slot_data = page_handle.get_slot(rid.slot_no);
    auto record = std::make_unique<RmRecord>(file_hdr_.record_size, slot_data);
    
    // MVCC版本选择逻辑
    if (context != nullptr && context->txn_mgr_ != nullptr && 
        context->txn_mgr_->get_concurrency_mode() == ConcurrencyMode::MVCC) {
        
        // 获取表名（从文件名推导）
        std::string file_name = disk_manager_->get_file_name(fd_);
        std::string table_name = file_name;
        // 移除文件扩展名获取表名
        size_t pos = table_name.find_last_of('.');
        if (pos != std::string::npos) {
            table_name = table_name.substr(0, pos);
        }
        // 移除路径获取纯表名
        pos = table_name.find_last_of('/');
        if (pos != std::string::npos) {
            table_name = table_name.substr(pos + 1);
        }
        pos = table_name.find_last_of('\\');
        if (pos != std::string::npos) {
            table_name = table_name.substr(pos + 1);
        }
        
        // 获取版本链
        auto version_link = context->txn_mgr_->GetVersionLink(rid, table_name);
        
        if (version_link.has_value()) {
            // 遍历版本链寻找可见版本
            auto current_link = version_link.value();
            
            while (true) {
                // 检查当前版本是否可见
                if (current_link.in_progress_) {
                    // 版本正在进行中，检查是否属于当前事务
                    if (current_link.prev_.prev_txn_ == context->txn_->get_transaction_id()) {
                        // 属于当前事务，可见
                        break;
                    } else {
                        // 属于其他未提交事务，不可见，继续查找前一版本
                        auto undo_log_opt = context->txn_mgr_->GetUndoLogOptional(current_link.prev_);
                        if (!undo_log_opt.has_value()) {
                            break; // 没有更早版本
                        }
                        
                        auto undo_log = undo_log_opt.value();
                        if (undo_log.is_deleted_) {
                            // 记录被删除，不可见
                            buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
                            throw RecordNotFoundError(rid.page_no, rid.slot_no);
                        }
                        
                        // 使用UndoLog重构历史版本（简化处理）
                        // record = std::make_unique<RmRecord>(file_hdr_.record_size, undo_log.tuple_.data);
                        
                        // 继续查找前一版本
                        if (!undo_log.prev_version_.IsValid()) {
                            break;
                        }
                        
                        auto prev_version_link = context->txn_mgr_->GetVersionLink(rid, table_name);
                        if (!prev_version_link.has_value()) {
                            break;
                        }
                        current_link = prev_version_link.value();
                    }
                } else {
                    // 版本已提交，检查提交时间戳
                    auto undo_log_opt = context->txn_mgr_->GetUndoLogOptional(current_link.prev_);
                    if (!undo_log_opt.has_value()) {
                        break; // 使用当前版本
                    }
                    
                    auto undo_log = undo_log_opt.value();
                    if (undo_log.ts_ <= context->txn_->get_read_ts()) {
                        // 提交时间戳小于等于读时间戳，可见
                        if (undo_log.is_deleted_) {
                            // 记录被删除，不可见
                            buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
                            throw RecordNotFoundError(rid.page_no, rid.slot_no);
                        }
                        // 使用UndoLog重构历史版本（简化处理）
                        // record = std::make_unique<RmRecord>(file_hdr_.record_size, undo_log.tuple_.data);
                        break;
                    } else {
                        // 提交时间戳大于读时间戳，不可见，继续查找前一版本
                        if (!undo_log.prev_version_.IsValid()) {
                            break;
                        }
                        
                        auto prev_version_link = context->txn_mgr_->GetVersionLink(rid, table_name);
                        if (!prev_version_link.has_value()) {
                            break;
                        }
                        current_link = prev_version_link.value();
                    }
                }
            }
        }
    }
    
    buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);

    return record;
}

/**
 * @description: 在当前表中插入一条记录，不指定插入位置
 * @param {char*} buf 要插入的记录的数据
 * @param {Context*} context
 * @return {Rid} 插入的记录的记录号（位置）
 */
Rid RmFileHandle::insert_record(char* buf, Context* context) {
    // Todo:
    // 1. 获取当前未满的page handle
    // 2. 在page handle中找到空闲slot位置
    // 3. 将buf复制到空闲slot位置
    // 4. 更新page_handle.page_hdr中的数据结构
    // 注意考虑插入一条记录后页面已满的情况，需要更新file_hdr_.first_free_page_no

    // 1. 获取当前未满的page handle
    RmPageHandle page_handle = create_page_handle();

    // 2. 查找空闲槽位
    int slot_no = Bitmap::first_bit(false, page_handle.bitmap, file_hdr_.num_records_per_page);
    if (slot_no == -1) {
        buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
        throw std::logic_error("No free slot found in page");
    }

    // 创建Rid用于加锁
    Rid rid{page_handle.page->get_page_id().page_no, slot_no};

    // 加锁
    if (context != nullptr) {
        context->lock_mgr_->lock_IX_on_table(context->txn_, fd_);
        context->lock_mgr_->lock_exclusive_on_record(context->txn_, rid, fd_);
    }

    // 3. 复制数据到槽位
    char* slot = page_handle.get_slot(slot_no);
    memcpy(slot, buf, file_hdr_.record_size);

    // 4. 更新位图和记录数
    Bitmap::set(page_handle.bitmap, slot_no);
    page_handle.page_hdr->num_records++;

    // 5. 检查页面是否变满
    if (page_handle.page_hdr->num_records == file_hdr_.num_records_per_page) {
        file_hdr_.first_free_page_no = page_handle.page_hdr->next_free_page_no;
        update_file_hdr(disk_manager_, fd_, file_hdr_);
    }

    // 6. 标记页面为脏并释放
    buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), true);

    return rid;
}

/**
 * @description: 在当前表中的指定位置插入一条记录
 * @param {Rid&} rid 要插入记录的位置
 * @param {char*} buf 要插入记录的数据
 */
void RmFileHandle::insert_record(const Rid& rid, char* buf) {
    if(rid.page_no==file_hdr_.num_pages){
        create_new_page_handle();
    }

    // 对于日志恢复的时候如果当前页面不存在，需要创建新的页面
    RmPageHandle page_handle = fetch_page_handle(rid.page_no);

    // 检查槽位是否已被占用（用于重复插入检查）
    bool exist = Bitmap::is_set(page_handle.bitmap, rid.slot_no);

    // 复制数据到槽位
    char* slot = page_handle.get_slot(rid.slot_no);
    memcpy(slot, buf, file_hdr_.record_size);

    // 更新位图，如果记录不存在才增加记录数
    Bitmap::set(page_handle.bitmap, rid.slot_no);
    if (!exist) {
        page_handle.page_hdr->num_records++;
    }

    // 检查页面是否变满
    if (!exist && page_handle.page_hdr->num_records == file_hdr_.num_records_per_page) {
        file_hdr_.first_free_page_no = page_handle.page_hdr->next_free_page_no;
    }

    // 标记页面为脏并释放
    buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), true);
}

/**
 * @description: 删除记录文件中记录号为rid的记录
 * @param {Rid&} rid 要删除的记录的记录号（位置）
 * @param {Context*} context
 */
void RmFileHandle::delete_record(const Rid& rid, Context* context) {
    RmPageHandle page_handle = fetch_page_handle(rid.page_no);

    // 关键修复：在删除前检查记录是否存在
    if (!Bitmap::is_set(page_handle.bitmap, rid.slot_no)) {
        buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
        throw RecordNotFoundError(rid.page_no, rid.slot_no);
    }

    // 关键修复：使用删除前的状态判断页面是否满
    bool was_full = (page_handle.page_hdr->num_records == file_hdr_.num_records_per_page);

    Bitmap::reset(page_handle.bitmap, rid.slot_no);
    page_handle.page_hdr->num_records--;

    // 页面从满变为不满时加入空闲链表
    if (was_full) {
        page_handle.page_hdr->next_free_page_no = file_hdr_.first_free_page_no;
        file_hdr_.first_free_page_no = page_handle.page->get_page_id().page_no;
        update_file_hdr(disk_manager_, fd_, file_hdr_);  // 立即更新文件头
    }

    buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), true);
}


/**
 * @description: 更新记录文件中记录号为rid的记录
 * @param {Rid&} rid 要更新的记录的记录号（位置）
 * @param {char*} buf 新记录的数据
 * @param {Context*} context
 */
void RmFileHandle::update_record(const Rid& rid, char* buf, Context* context) {
    RmPageHandle page_handle = fetch_page_handle(rid.page_no);

    if (!Bitmap::is_set(page_handle.bitmap, rid.slot_no)) {
        buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
        throw RecordNotFoundError(rid.page_no, rid.slot_no);
    }

    memcpy(page_handle.get_slot(rid.slot_no), buf, file_hdr_.record_size);
    buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), true);
}

/**
 * 以下函数为辅助函数，仅提供参考，可以选择完成如下函数，也可以删除如下函数，在单元测试中不涉及如下函数接口的直接调用
*/
/**
 * @description: 获取指定页面的页面句柄
 * @param {int} page_no 页面号
 * @return {RmPageHandle} 指定页面的句柄
 */
RmPageHandle RmFileHandle::fetch_page_handle(int page_no) const {
    // 检查页面号是否有效
    if (page_no < 0 || page_no > file_hdr_.num_pages) {
        auto file_name = disk_manager_->get_file_name(fd_);
        throw PageNotExistError(file_name, page_no);
    }

    // 通过缓冲池获取页面
    Page* page = buffer_pool_manager_->fetch_page({fd_, page_no});
    if (page == nullptr) {
        throw std::logic_error("All pages have been pinned");
    }

    return RmPageHandle(&file_hdr_, page);
}

/**
 * @description: 创建一个新的page handle
 * @return {RmPageHandle} 新的PageHandle
 */
RmPageHandle RmFileHandle::create_new_page_handle() {
    // 1. 使用缓冲池来创建一个新page
    PageId new_page_id = {fd_, INVALID_PAGE_ID};
    Page* new_page = buffer_pool_manager_->new_page(&new_page_id);
    if (new_page == nullptr) {
        throw std::logic_error("All pages have been pinned");
    }

    // 2. 初始化页面句柄
    RmPageHandle new_page_handle(&file_hdr_, new_page);

    // 3. 初始化页面头
    new_page_handle.page_hdr->num_records = 0;
    // 调用该函数的时候，应该是当前文件的所有空页都满了
    assert(file_hdr_.first_free_page_no == RM_NO_PAGE);
    new_page_handle.page_hdr->next_free_page_no = RM_NO_PAGE;

    // 4. 初始化位图（全部设为0）
    Bitmap::init(new_page_handle.bitmap, file_hdr_.bitmap_size);
    memset(new_page_handle.bitmap, 0, file_hdr_.bitmap_size);

    // 5. 更新文件头
    file_hdr_.first_free_page_no = new_page_id.page_no;
    file_hdr_.num_pages++;
    update_file_hdr(disk_manager_, fd_, file_hdr_);
    return new_page_handle;
}

/**
 * @brief 创建或获取一个空闲的page handle
 *
 * @return RmPageHandle 返回生成的空闲page handle
 * @note pin the page, remember to unpin it outside!
 */
RmPageHandle RmFileHandle::create_page_handle() {
    auto free_page_no = file_hdr_.first_free_page_no;
    return free_page_no == RM_NO_PAGE ? create_new_page_handle() : fetch_page_handle(free_page_no);

}

/**
 * @description: 当一个页面从没有空闲空间的状态变为有空闲空间状态时，更新文件头和页头中空闲页面相关的元数据
 */
void RmFileHandle::release_page_handle(RmPageHandle&page_handle) {
    page_handle.page_hdr->next_free_page_no = file_hdr_.first_free_page_no;
    file_hdr_.first_free_page_no = page_handle.page->get_page_id().page_no;
    update_file_hdr(disk_manager_, fd_, file_hdr_);
}