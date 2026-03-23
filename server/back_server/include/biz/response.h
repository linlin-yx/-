#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct BizResponse {
	int32_t conn_id = -1;
	uint32_t trans_id = 0;
	std::string func_id;             // 4字节
	std::string err_code = "0000";   // 4字节
	std::string err_msg = "OK";      // <=16（按协议 tail）
	std::vector<uint8_t> body_bytes; // 响应 body（例如 LoginResp）
};
