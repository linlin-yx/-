#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct BizRequest {
	int32_t conn_id = -1;
	uint32_t trans_id = 0;
	std::string func_id;             // 4字节，例如 "1001"
	std::vector<uint8_t> body_bytes; // 原始 body
	std::string client_ip;
};
