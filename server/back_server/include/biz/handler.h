#pragma once
#include "biz/request.h"
#include "biz/response.h"
#include "db/mysql_client.h"

/*
 * IHandler：业务处理接口
 *
 * 约束：
 * - Handle 必须是线程安全的（线程池并发调用）
 * - handler 内不直接操作 IPC；只负责“计算结果”
 * - IPC 回写由框架层统一完成（BackApp/worker）
 */
class IHandler {
public:
    virtual ~IHandler() = default;

    /*
     * Handle：执行业务并返回 BizResponse
     *
     * 设计理由
     * - 每个请求在 worker 内只占用 1 条 MySQL 连接（避免连接池耗尽/排队放大）
     * - 框架层统一写 biz_logs（请求/应答）并测 cost_ms
     * - handler 仅负责业务语义，不管理连接池
     */
    virtual BizResponse Handle(const BizRequest& req, MysqlClient& db) = 0;
};
