// protocol_codec.cpp
#include "protocol/protocol_codec.h"

#include <arpa/inet.h>
#include <algorithm>
#include <cstring>

bool ProtocolCodec::crc_table_inited_ = false;
uint32_t ProtocolCodec::crc_table_[256] = { 0 };

static inline void CopyFixed(char* dst, size_t dst_len, const char* src) {
    std::memset(dst, 0, dst_len);
    if (!src) return;
    const size_t n = std::min(dst_len, std::strlen(src));
    std::memcpy(dst, src, n);
}

void ProtocolCodec::InitCrcTable() {
    if (crc_table_inited_) return;
    for (uint32_t i = 0; i < 256; ++i) {
        uint32_t c = i;
        for (int j = 0; j < 8; ++j) {
            if (c & 1) c = 0xEDB88320u ^ (c >> 1);
            else c >>= 1;
        }
        crc_table_[i] = c;
    }
    crc_table_inited_ = true;
}

uint32_t ProtocolCodec::Crc32(const uint8_t* data, size_t len) {
    InitCrcTable();
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        c = crc_table_[(c ^ data[i]) & 0xFFu] ^ (c >> 8);
    }
    return c ^ 0xFFFFFFFFu;
}

std::vector<uint8_t> ProtocolCodec::Encode(const char func_id[kFuncIdLen],
    const uint8_t* body, size_t body_len,
    uint32_t trans_id,
    uint8_t packet_seq,
    uint8_t packet_sum,
    const char err_code[kErrCodeLen],
    const char* err_msg) {
    const size_t total_size = kPacketHeaderSize + body_len + kPacketTailSize;

    std::vector<uint8_t> buf(total_size, 0);

    PacketHeader hdr{};
    hdr.magic_head = htons(kMagicHead);
    hdr.access.packet_size = htons(static_cast<uint16_t>(total_size));
    hdr.access.packet_seq = packet_seq;
    hdr.access.packet_sum = packet_sum;
    hdr.access.trans_id = htonl(trans_id);
    hdr.access.proto_ver = kProtoVer;
    std::memset(hdr.access.reserved, 0, sizeof(hdr.access.reserved));
    std::memcpy(hdr.func_id, func_id, kFuncIdLen);

    std::memcpy(buf.data(), &hdr, sizeof(hdr));

    if (body_len > 0 && body) {
        std::memcpy(buf.data() + sizeof(hdr), body, body_len);
    }

    PacketTailFixed tail{};
    tail.option = 0;
    std::memcpy(tail.err_code, err_code, kErrCodeLen);
    CopyFixed(tail.err_msg, kErrMsgLen, err_msg);
    tail.crc32 = 0;                 // MOD: 先置 0（重要）
    tail.magic_tail = htons(kMagicTail);

    // MOD: 关键修复：先把 tail（含 option/err_code/err_msg，crc32=0）写入 buf
    const size_t tail_off = kPacketHeaderSize + body_len;
    std::memcpy(buf.data() + tail_off, &tail, sizeof(tail));

    // CRC 覆盖：从 AccessHeader 开始到 ErrMsg 结束（不含 MagicHead，不含 CRC/MagicTail）
    const size_t crc_begin = 2;
    const size_t crc_end = total_size - 4 /*crc32*/ - 2 /*magic_tail*/;
    const uint32_t crc = Crc32(buf.data() + crc_begin, crc_end - crc_begin);

    // MOD: 回填最终 crc32 并再写一次 tail
    tail.crc32 = htonl(crc);
    std::memcpy(buf.data() + tail_off, &tail, sizeof(tail));

    return buf;
}

bool ProtocolCodec::TryDecodeOne(std::vector<uint8_t>& inout_buf, DecodedPacket& out) {
    // 1) 同步到 MagicHead
    while (inout_buf.size() >= 2) {
        uint16_t mh = 0;
        std::memcpy(&mh, inout_buf.data(), 2);
        if (ntohs(mh) == kMagicHead) break;
        inout_buf.erase(inout_buf.begin());  // 丢 1 字节继续同步（可后续优化成读指针）
    }
    if (inout_buf.size() < kPacketMinSize) return false;

    // 2) 读取头
    PacketHeader hdr{};
    std::memcpy(&hdr, inout_buf.data(), sizeof(hdr));
    if (ntohs(hdr.magic_head) != kMagicHead) {
        inout_buf.erase(inout_buf.begin());
        return false;
    }

    const uint16_t packet_size = ntohs(hdr.access.packet_size);
    if (packet_size < kPacketMinSize || packet_size > kMaxPacketSize) {
        inout_buf.erase(inout_buf.begin());
        return false;
    }
    if (inout_buf.size() < packet_size) return false;

    // 3) 校验尾
    PacketTailFixed tail{};
    std::memcpy(&tail, inout_buf.data() + packet_size - sizeof(tail), sizeof(tail));
    if (ntohs(tail.magic_tail) != kMagicTail) {
        inout_buf.erase(inout_buf.begin());
        return false;
    }

    // 4) CRC 校验
    const size_t body_len = packet_size - kPacketHeaderSize - kPacketTailSize;
    const uint32_t pkt_crc = ntohl(tail.crc32);
    const size_t crc_begin = 2;
    const size_t crc_end = packet_size - 4 - 2;
    const uint32_t calc_crc = Crc32(inout_buf.data() + crc_begin, crc_end - crc_begin);
    if (pkt_crc != calc_crc) {
        inout_buf.erase(inout_buf.begin());
        return false;
    }

    // 5) 输出字段
    out.trans_id = ntohl(hdr.access.trans_id);
    out.packet_seq = hdr.access.packet_seq;
    out.packet_sum = hdr.access.packet_sum;
    std::memcpy(out.func_id, hdr.func_id, kFuncIdLen);

    std::memcpy(out.err_code, tail.err_code, kErrCodeLen);
    std::memcpy(out.err_msg, tail.err_msg, kErrMsgLen);

    out.body.assign(inout_buf.begin() + kPacketHeaderSize,
        inout_buf.begin() + kPacketHeaderSize + body_len);

    // 6) 消费 buffer
    inout_buf.erase(inout_buf.begin(), inout_buf.begin() + packet_size);
    return true;
}
