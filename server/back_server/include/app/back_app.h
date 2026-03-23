#pragma once
#include <cstddef>
#include <cstdint>

#include "biz/handler_factory.h"
#include "db/mysql_pool.h"
#include "ipc/ipc_server.h"
#include "thread/thread_pool.h"
#include "infra/back_rt_stats.h"   
#include "infra/biz_log_policy.h"
#include "infra/frag_reassembler.h"


/*
 * BackApp：后置主程序封装
 *
 * 主线程职责：
 * - 从 MQ 收到请求通知（req_slot_idx）
 * - 投递线程池执行
 *
 * worker 任务职责：
 * - 读共享内存拿到 bytes
 * - 解出 IpcEnvelope(conn_id + payload)
 * - 做路由解析（当前用文本命令）
 * - 通过 HandlerFactory 找 handler
 * - handler 生成 BizResponse
 * - 把 BizResponse 写回共享内存 resp slot，并通知前置
 */
class BackApp {
public:
	BackApp(size_t worker_threads);

	void Run();  // 阻塞循环

private:
	void InitFactory();
	void ProcessOne(uint32_t req_slot_idx);

	// 从客户端 payload（字符串）解析 cmd/body：
	// 例： "echo:hello" -> cmd="echo", body="hello"
	//      "time"       -> cmd="time", body=""
	void ParseCommand(const std::string& payload, std::string& cmd, std::string& body);

private:
	IpcServer ipc_;
	ThreadPool pool_;
	HandlerFactory factory_;
	MysqlPool db_pool_;
	DbConfig db_cfg_;
	std::atomic<bool> running_{ true };
	BackRtStats rt_stats_;
	std::thread rt_thread_;
	BizLogPolicy log_policy_;
	FragReassembler frag_;
};
