// protocol_codec.h
#pragma once

#include "protocol_shared.h"

class ProtocolCodec {
public:
    // Encode：func_id/body/trans_id + 分片信息 + 错误码/错误信息 -> bytes
    static std::vector<uint8_t> Encode(const char func_id[kFuncIdLen],
        const uint8_t* body, size_t body_len,
        uint32_t trans_id,
        uint8_t packet_seq = 1,
        uint8_t packet_sum = 1,
        const char err_code[kErrCodeLen] = ErrorCode::kOk,
        const char* err_msg = nullptr);

    // TryDecodeOne：从 inout_buf 中拆出一个完整包（成功会消费 buffer）
    // 返回 true 表示 out 填好一个包；false 表示还不够/需要继续接收
    static bool TryDecodeOne(std::vector<uint8_t>& inout_buf, DecodedPacket& out);

private:
    // 标准 CRC32(IEEE) 实现
    static uint32_t Crc32(const uint8_t* data, size_t len);
    static void InitCrcTable();

private:
    static bool crc_table_inited_;
    static uint32_t crc_table_[256];
};
