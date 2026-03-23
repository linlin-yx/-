#pragma once
#include <atomic>
#include <cstdint>

/*
 * Stats：用于“实时日志/统计日志”输出的原子计数
 * - 前置：连接数、收发字节、按业务类型计数等
 * - 后置：请求数、DB 操作数、异常数等
 */
struct Stats {
	std::atomic<uint64_t> curr_conns{ 0 };
	std::atomic<uint64_t> total_accept{ 0 };
	std::atomic<uint64_t> total_close{ 0 };

	std::atomic<uint64_t> bytes_in{ 0 };
	std::atomic<uint64_t> bytes_out{ 0 };

	std::atomic<uint64_t> req_total{ 0 };

	// 需求书点名的业务统计（先留着，后续业务增加时在对应位置 ++）
	std::atomic<uint64_t> login_cnt{ 0 };
	std::atomic<uint64_t> video_list_cnt{ 0 };
	std::atomic<uint64_t> play_record_upload_cnt{ 0 };

	// 线程池异常隔离计数
	std::atomic<uint64_t> task_exceptions{ 0 };

	// 后置 DB 操作次数（如在 DAO 层/BackApp 统一 ++）
	std::atomic<uint64_t> db_ops{ 0 };
};
