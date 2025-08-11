/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include <netinet/in.h>
#include <readline/history.h>
#include <readline/readline.h>
#include <setjmp.h>
#include <signal.h>
#include <unistd.h>
#include <atomic>
#include <sys/mman.h>

#include "errors.h"
#include "optimizer/optimizer.h"
#include "recovery/log_recovery.h"
#include "optimizer/plan.h"
#include "optimizer/planner.h"
#include "portal.h"
#include "analyze/analyze.h"
#include "common/common.h"

#define SOCK_PORT 8765
#define MAX_CONN_LIMIT 8

// 定义全局变量：控制输出文件开关
bool g_enable_output_file = true;

std::vector<std::thread> load_threads_pool;
std::mutex load_threads_pool_mutex;

static bool should_exit = false;

// 构建全局所需的管理器对象
auto disk_manager = std::make_unique<DiskManager>();
auto buffer_pool_manager = std::make_unique<BufferPoolManager>(BUFFER_POOL_SIZE, disk_manager.get());
auto rm_manager = std::make_unique<RmManager>(disk_manager.get(), buffer_pool_manager.get());
auto ix_manager = std::make_unique<IxManager>(disk_manager.get(), buffer_pool_manager.get());
auto sm_manager = std::make_unique<SmManager>(disk_manager.get(), buffer_pool_manager.get(), rm_manager.get(), ix_manager.get());
auto lock_manager = std::make_unique<LockManager>();
auto txn_manager = std::make_unique<TransactionManager>(lock_manager.get(), sm_manager.get());
auto planner = std::make_unique<Planner>(sm_manager.get());
auto optimizer = std::make_unique<Optimizer>(sm_manager.get(), planner.get());
auto ql_manager = std::make_unique<QlManager>(sm_manager.get(), txn_manager.get(), nullptr, buffer_pool_manager.get());
auto log_manager = std::make_unique<LogManager>(disk_manager.get());
auto recovery = std::make_unique<RecoveryManager>(disk_manager.get(), buffer_pool_manager.get(), sm_manager.get(), log_manager.get(), txn_manager.get());
auto portal = std::make_unique<Portal>(sm_manager.get());
auto analyze = std::make_unique<Analyze>(sm_manager.get());
pthread_mutex_t *buffer_mutex;
pthread_mutex_t *sockfd_mutex;

static jmp_buf jmpbuf;
void sigint_handler(int signo)
{
    should_exit = true;
    log_manager->flush_log_to_disk();
    std::cout << "The Server receive Crtl+C, will been closed\n";
    longjmp(jmpbuf, 1);
}

// 判断当前正在执行的是显式事务还是单条SQL语句的事务，并更新事务ID
void SetTransaction(txn_id_t *txn_id, Context *context)
{
    context->txn_ = txn_manager->get_transaction(*txn_id);
    if (context->txn_ == nullptr || context->txn_->get_state() == TransactionState::COMMITTED ||
        context->txn_->get_state() == TransactionState::ABORTED)
    {
        context->txn_ = txn_manager->begin(nullptr, context->log_mgr_);
        *txn_id = context->txn_->get_transaction_id();
        context->txn_->set_txn_mode(false);
    }
}

void load_data(const std::string &tab_name, const std::string &path) {
    is_load = true;
    TabMeta tab_ = sm_manager->db_.get_table(tab_name);

    int fd = open(path.c_str(), O_RDONLY);
    if (fd == -1) {
        throw  RMDBError("Failed to open file.");
//        logger.log(ERROR, );
        return;
    }

    size_t size = lseek(fd, 0, SEEK_END);
    lseek(fd, 0, SEEK_SET);

    char *data = static_cast<char *>(mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0));
    if (data == MAP_FAILED) {
        close(fd);
        throw RMDBError("Failed to map file.");
//        logger.log(ERROR, );
        return;
    }

    close(fd);

    const char *line_start = data;
    const char *line_end = nullptr;

    line_end = std::strchr(line_start, '\n');
    if (line_end) line_start = line_end + 1;

    auto fh_ = sm_manager->fhs_.at(tab_name).get();
    auto ixm = sm_manager->db_.tabs_[tab_name].indexes;
    std::vector<IxIndexHandle *> ix;
    for (auto &index: ixm) {
        ix.emplace_back(sm_manager->ihs_.at(sm_manager->get_ix_manager()->get_index_name(tab_name, index.cols)).get());
    }
    while (line_start < data + size) {
        line_end = std::strchr(line_start, '\n');
        if (!line_end) line_end = data + size;

        const char *col_start = line_start;
        size_t col_index = 0;
        RmRecord rec(fh_->get_file_hdr().record_size);

        for (const char *p = line_start; p <= line_end; ++p) {
            if (*p == ',' || p == line_end) {
                if (col_index >= tab_.cols.size()) {
                    munmap(data, size);
                    throw std::runtime_error("Column count in file exceeds table definition");
                }

                const ColMeta &col_meta = tab_.cols[col_index];
                Value val;

                switch (col_meta.type) {
                    case TYPE_INT:
                        val.set_int(std::strtol(col_start, nullptr, 10));
                        break;
                    case TYPE_FLOAT:
                        val.set_float(std::strtof(col_start, nullptr));
                        break;
                    case TYPE_STRING:
                        val.set_str(std::string(col_start, p - col_start));
                        break;
                    default:
                        munmap(data, size);
                        throw std::runtime_error("Unsupported column type");
                }

                if (col_meta.type != val.type) {
                    munmap(data, size);
                    throw IncompatibleTypeError(coltype2str(col_meta.type), coltype2str(val.type));
                }
                val.init_raw(col_meta.len);
                memcpy(rec.data + col_meta.offset, val.raw->data, col_meta.len);

                col_start = p + 1;
                col_index++;
            }
        }

        if (col_index != tab_.cols.size()) {
            munmap(data, size);
            throw RMDBError("Column count in file does not match table definition");
        }

        Rid rid = fh_->insert_record_plus(rec.data, nullptr);
        int i = 0;
        for (auto &index: ixm) {
            char node_key[index.col_tot_len];
            int offset = 0;
            for (size_t i = 0; i < index.col_num; ++i) {
                memcpy(node_key + offset, rec.data + index.cols[i].offset, index.cols[i].len);
                offset += index.cols[i].len;
            }
            ix[i]->insert_entry_load(node_key, rid, nullptr);
            i++;
        }
        line_start = line_end + 1;
    }
    munmap(data, size);
    is_load = false;
}

void *client_handler(void *sock_fd)
{
    int fd = *((int *)sock_fd);
    pthread_mutex_unlock(sockfd_mutex);

    int i_recvBytes;
    // 接收客户端发送的请求
    char data_recv[BUFFER_LENGTH];
    // 需要返回给客户端的结果
    char *data_send = new char[BUFFER_LENGTH];
    // 需要返回给客户端的结果的长度
    int offset = 0;
    // 记录客户端当前正在执行的事务ID
    txn_id_t txn_id = INVALID_TXN_ID;

    std::string output = "establish client connection, sockfd: " + std::to_string(fd) + "\n";
    std::cout << output;

    while (true)
    {
        std::cout << "Waiting for request..." << std::endl;
        memset(data_recv, 0, BUFFER_LENGTH);

        i_recvBytes = read(fd, data_recv, BUFFER_LENGTH);

        if (i_recvBytes == 0)
        {
            std::cout << "Maybe the client has closed" << std::endl;
            break;
        }
        if (i_recvBytes == -1)
        {
            std::cout << "Client read error!" << std::endl;
            break;
        }

        printf("i_recvBytes: %d \n ", i_recvBytes);

        if (strcmp(data_recv, "exit") == 0)
        {
            std::cout << "Client exit." << std::endl;
            break;
        }
        if (strcmp(data_recv, "crash") == 0)
        {
            std::cout << "Server crash" << std::endl;
            exit(1);
        }
        if (strncmp(data_recv, "load", 4) == 0) {
            std::string str(data_recv);
            int path_end = str.find(" into ");
            //提取表名和文件路径
            std::string path = str.substr(5, path_end - 5);
            int table_name_start = path_end + 6;
            int table_name_end = str.find(";");
            std::string table_name = str.substr(table_name_start, table_name_end - table_name_start);

            load_threads_pool_mutex.lock();
            load_threads_pool.push_back(std::thread(load_data,table_name,path));
            load_threads_pool_mutex.unlock();

            // 添加成功响应消息
            std::string success_msg = "Load command executed successfully\n";
            memcpy(data_send, success_msg.c_str(), success_msg.length());
            data_send[success_msg.length()] = '\0';
            offset = success_msg.length();

            if (write(fd, data_send, offset + 1) == -1) {
                break;
            }
            continue;
        }
        while (true) {
            if (load_threads_pool.size() == 0) {
                break;
            }
            for (auto it = load_threads_pool.begin();
                 it != load_threads_pool.end(); it++) {
                if (it->joinable()) {
                    it->join();
                }
            }
            // 删除已经join的线程
            load_threads_pool_mutex.lock();
            load_threads_pool.erase(std::remove_if(load_threads_pool.begin(),
                                                   load_threads_pool.end(),
                                                   [](std::thread &t) {
                                                       return !t.joinable();
                                                   }), load_threads_pool.end());
            load_threads_pool_mutex.unlock();
        }
//        // 当输入的命令不为load且当前有正在执行load操作的线程时,阻塞其他命令
//        if(strncmp(data_recv, "load", 4) != 0 && load_threads_pool.size() != 0){
//            while (true) {
//                if (load_threads_pool.size() == 0) {
//                    break;
//                }
//                for (auto it = load_threads_pool.begin();
//                     it != load_threads_pool.end(); it++) {
//                    if (it->joinable()) {
//                        it->join();
//                    }
//                }
//                // 删除已经join的线程
//                load_threads_pool_mutex.lock();
//                load_threads_pool.erase(std::remove_if(load_threads_pool.begin(),
//                                                       load_threads_pool.end(),
//                                                       [](std::thread &t) {
//                                                           return !t.joinable();
//                                                       }), load_threads_pool.end());
//                load_threads_pool_mutex.unlock();
//            }
//        }
        std::cout << "Read from client " << fd << ": " << data_recv << std::endl;

        memset(data_send, '\0', BUFFER_LENGTH);
        offset = 0;

        // 开启事务，初始化系统所需的上下文信息（包括事务对象指针、锁管理器指针、日志管理器指针、存放结果的buffer、记录结果长度的变量）
        Context *context = new Context(lock_manager.get(), log_manager.get(), nullptr, data_send, &offset);
        SetTransaction(&txn_id, context);

        // 用于判断是否已经调用了yy_delete_buffer来删除buf
        bool finish_analyze = false;
        pthread_mutex_lock(buffer_mutex);
        YY_BUFFER_STATE buf = yy_scan_string(data_recv);
        if (yyparse() == 0)
        {
            if (ast::parse_tree != nullptr)
            {
                try
                {
                    // analyze and rewrite
                    std::shared_ptr<Query> query = analyze->do_analyze(ast::parse_tree);
                    yy_delete_buffer(buf);
                    finish_analyze = true;
                    // pthread_mutex_unlock(buffer_mutex);
                    // 优化器
                    std::shared_ptr<Plan> plan = optimizer->plan_query(query, context);
                    // portal
                    std::shared_ptr<PortalStmt> portalStmt = portal->start(plan, context);
                    portal->run(portalStmt, ql_manager.get(), &txn_id, context);
                    portal->drop();
                }
                catch (TransactionAbortException &e)
                {
                    // 事务需要回滚，需要把abort信息返回给客户端并写入output.txt文件中
                    std::string str = "abort\n";
                    memcpy(data_send, str.c_str(), str.length());
                    data_send[str.length()] = '\0';
                    offset = str.length();

                    // 回滚事务
                    txn_manager->abort(context->txn_, log_manager.get());
                    std::cout << e.GetInfo() << std::endl;

                    if (g_enable_output_file) {
                        std::fstream outfile;
                        outfile.open("output.txt", std::ios::out | std::ios::app);
                        outfile << str;
                        outfile.close();
                    }
                }
                catch (RMDBError &e)
                {
                    // 遇到异常，需要打印failure到output.txt文件中，并发异常信息返回给客户端
                    std::cerr << e.what() << std::endl;

                    memcpy(data_send, e.what(), e.get_msg_len());
                    data_send[e.get_msg_len()] = '\n';
                    data_send[e.get_msg_len() + 1] = '\0';
                    offset = e.get_msg_len() + 1;

                    // 将报错信息写入output.txt
                    if (g_enable_output_file) {
                        std::fstream outfile;
                        outfile.open("output.txt", std::ios::out | std::ios::app);
                        outfile << "failure\n";
                        outfile.close();
                    }
                }
            }
        }
        else
        {
            // 解析失败，输出failure到output.txt文件中
            std::string error_msg = "Parser Error";
            memcpy(data_send, error_msg.c_str(), error_msg.length());
            data_send[error_msg.length()] = '\n';
            data_send[error_msg.length() + 1] = '\0';
            offset = error_msg.length() + 1;


            if (g_enable_output_file) {
                std::cout << "Parser Error能够写入output文件" << g_enable_output_file <<std::endl;
                std::fstream outfile;
                outfile.open("output.txt", std::ios::out | std::ios::app);
                outfile << "failure\n";
                outfile.close();
            }
        }
        if (finish_analyze == false)
        {
            yy_delete_buffer(buf);
            // pthread_mutex_unlock(buffer_mutex);
        }
        // future TODO: 格式化 sql_handler.result, 传给客户端
        // send result with fixed format, use protobuf in the future
        if (write(fd, data_send, offset + 1) == -1)
        {
            break;
        }
        pthread_mutex_unlock(buffer_mutex);
        // 如果是单条语句，需要按照一个完整的事务来执行，所以执行完当前语句后，自动提交事务
        if(context->txn_->get_txn_mode() == false)
        {
            txn_manager->commit(context->txn_, context->log_mgr_);
        }
    }

    // Clear
    std::cout << "Terminating current client_connection..." << std::endl;
    
    // 如果有未提交的事务，需要回滚
    if (txn_id != INVALID_TXN_ID) {
        Transaction* txn = txn_manager->get_transaction(txn_id);
        if (txn != nullptr && txn->get_state() == TransactionState::GROWING) {
            std::cout << "Rolling back uncommitted transaction " << txn_id << " on client disconnect" << std::endl;
            txn_manager->abort(txn, log_manager.get());
        }
    }
    
    close(fd);          // close a file descriptor.
    pthread_exit(NULL); // terminate calling thread!
}

void start_server()
{
    // init mutex
    buffer_mutex = (pthread_mutex_t *)malloc(sizeof(pthread_mutex_t));
    sockfd_mutex = (pthread_mutex_t *)malloc(sizeof(pthread_mutex_t));
    pthread_mutex_init(buffer_mutex, nullptr);
    pthread_mutex_init(sockfd_mutex, nullptr);

    int sockfd_server;
    int fd_temp;
    struct sockaddr_in s_addr_in{};

    // 初始化连接
    sockfd_server = socket(AF_INET, SOCK_STREAM, 0); // ipv4,TCP
    assert(sockfd_server != -1);
    int val = 1;
    setsockopt(sockfd_server, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val));

    // before bind(), set the attr of structure sockaddr.
    memset(&s_addr_in, 0, sizeof(s_addr_in));
    s_addr_in.sin_family = AF_INET;
    s_addr_in.sin_addr.s_addr = htonl(INADDR_ANY);
    s_addr_in.sin_port = htons(SOCK_PORT);
    fd_temp = bind(sockfd_server, (struct sockaddr *)(&s_addr_in), sizeof(s_addr_in));
    if (fd_temp == -1)
    {
        std::cout << "Bind error!" << std::endl;
        exit(1);
    }

    fd_temp = listen(sockfd_server, MAX_CONN_LIMIT);
    if (fd_temp == -1)
    {
        std::cout << "Listen error!" << std::endl;
        exit(1);
    }

    while (!should_exit)
    {
        std::cout << "Waiting for new connection..." << std::endl;
        pthread_t thread_id;
        struct sockaddr_in s_addr_client{};
        int client_length = sizeof(s_addr_client);

        if (setjmp(jmpbuf))
        {
            std::cout << "Break from Server Listen Loop\n";
            break;
        }

        // Block here. Until server accepts a new connection.
        pthread_mutex_lock(sockfd_mutex);
        int sockfd = accept(sockfd_server, (struct sockaddr *)(&s_addr_client), (socklen_t *)(&client_length));
        if (sockfd == -1)
        {
            std::cout << "Accept error!" << std::endl;
            continue; // ignore current socket ,continue while loop.
        }

        // 和客户端建立连接，并开启一个线程负责处理客户端请求
        if (pthread_create(&thread_id, nullptr, &client_handler, (void *)(&sockfd)) != 0)
        {
            std::cout << "Create thread fail!" << std::endl;
            break; // break while loop
        }
    }

    // Clear
    std::cout << " Try to close all client-connection.\n";
    int ret = shutdown(sockfd_server, SHUT_WR); // shut down the all or part of a full-duplex connection.
    if (ret == -1)
    {
        printf("%s\n", strerror(errno));
    }
    //    assert(ret != -1);
    sm_manager->close_db();
    std::cout << " DB has been closed.\n";
    std::cout << "Server shuts down." << std::endl;
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        // 需要指定数据库名称
        std::cerr << "Usage: " << argv[0] << " <database>" << std::endl;
        exit(1);
    }

    signal(SIGINT, sigint_handler);
    try
    {
        std::cout << "\n"
                     "  _____  __  __ _____  ____  \n"
                     " |  __ \\|  \\/  |  __ \\|  _ \\ \n"
                     " | |__) | \\  / | |  | | |_) |\n"
                     " |  _  /| |\\/| | |  | |  _ < \n"
                     " | | \\ \\| |  | | |__| | |_) |\n"
                     " |_|  \\_\\_|  |_|_____/|____/ \n"
                     "\n"
                     "Welcome to RMDB!\n"
                     "Type 'help;' for help.\n"
                     "\n";
        // Database name is passed by args
        std::string db_name = argv[1];
        if (!sm_manager->is_dir(db_name))
        {
            // Database not found, create a new one
            sm_manager->create_db(db_name);
        }
        // Open database
        sm_manager->open_db(db_name);

        // recovery database using checkpoint-based recovery
        recovery->recover_from_checkpoint();

        // 开启服务端，开始接受客户端连接
        start_server();
    }
    catch (RMDBError &e)
    {
        std::cerr << e.what() << std::endl;
        exit(1);
    }
    return 0;
}
