#include "protocol/proto_ipc.h"
#include "protocol/protocol_shared.h" 

#include <algorithm>
#include <cstring>

static inline void CopyIp46(char dst[46], const std::string& ip) {
    std::memset(dst, 0, 46);
    const size_t n = std::min<size_t>(45, ip.size());
    if (n > 0) std::memcpy(dst, ip.data(), n);
    dst[n] = '\0';
}

std::vector<uint8_t> BuildProtoIpcPayload(const DecodedPacket& pkt,
    const std::string& client_ip) {
    ProtoIpcHeader h{};
    h.trans_id = pkt.trans_id;
    h.packet_seq = pkt.packet_seq;
    h.packet_sum = pkt.packet_sum;
    h.reserved = 0;
    std::memcpy(h.func_id, pkt.func_id, 4);
    h.body_len = static_cast<uint32_t>(pkt.body.size());
    CopyIp46(h.client_ip, client_ip);

    std::vector<uint8_t> out(sizeof(ProtoIpcHeader) + pkt.body.size());
    std::memcpy(out.data(), &h, sizeof(h));
    if (!pkt.body.empty()) {
        std::memcpy(out.data() + sizeof(h), pkt.body.data(), pkt.body.size());
    }
    return out;
}
