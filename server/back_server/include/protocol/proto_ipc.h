#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>

#pragma pack(push, 1)
struct ProtoIpcHeader {
    uint32_t trans_id;
    uint8_t  packet_seq;
    uint8_t  packet_sum;
    uint16_t reserved;

    char     func_id[4];
    uint32_t body_len;

    // STEP10-2: 透传客户端 IP（IPv6 最长 45）
    char     client_ip[46];
};
#pragma pack(pop)

// 只前向声明即可：后置不需要完整类型
struct DecodedPacket;

// 只保留声明（实现放到 front_server/src/protocol/proto_ipc.cpp）
std::vector<uint8_t> BuildProtoIpcPayload(const DecodedPacket& pkt,
    const std::string& client_ip);

static inline bool ParseProtoIpcPayload(const std::vector<uint8_t>& in,
    ProtoIpcHeader& out_h,
    const uint8_t*& out_body_ptr) {
    if (in.size() < sizeof(ProtoIpcHeader)) return false;
    std::memcpy(&out_h, in.data(), sizeof(ProtoIpcHeader));
    if (sizeof(ProtoIpcHeader) + out_h.body_len > in.size()) return false;
    out_body_ptr = in.data() + sizeof(ProtoIpcHeader);
    return true;
}
