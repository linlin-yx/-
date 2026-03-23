#pragma once
#include <atomic>
#include <cstdint>

struct Stats {
	std::atomic<uint64_t> curr_conns{ 0 };
	std::atomic<uint64_t> total_accept{ 0 };
	std::atomic<uint64_t> total_close{ 0 };

	std::atomic<uint64_t> req_total{ 0 };     // 拆包成功次数（真实业务请求数）
	std::atomic<uint64_t> bytes_in{ 0 };      // TCP recv 字节总量（可选：在 AppendIn 时加）
	std::atomic<uint64_t> bytes_out{ 0 };     // TCP send 字节总量（FlushOut 时加）
};
