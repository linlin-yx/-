// protocol_shared.h
#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace ProtocolShared {

//关键字constexpr与const类似，但是可以表示常量表达式
//网络字节uintXX_t，无符号数据库类型，xx表示长度 16表示有16个比特位，即2字节
static constexpr uint16_t kMagicHead = 0x0404;
static constexpr uint16_t kMagicTail = 0x0505;
static constexpr uint8_t  kProtoVer = 1;

static constexpr size_t kFuncIdLen = 4;
static constexpr size_t kErrCodeLen = 4;
static constexpr size_t kErrMsgLen = 30;

// 包头：MagicHead(2) + AccessHeader(12) + FuncId(4)
static constexpr size_t kPacketHeaderSize = 2 + 12 + 4;
// 包尾：Option(1) + ErrCode(4) + ErrMsg(30) + CRC32(4) + MagicTail(2)
static constexpr size_t kPacketTailSize = 1 + 4 + 30 + 4 + 2;
static constexpr size_t kPacketMinSize = kPacketHeaderSize + kPacketTailSize;

// 单包最大长度（AccessHeader.packet_size 是 uint16）
static constexpr uint16_t kMaxPacketSize = 65535;

//结构体的字节对齐方式在不同的编译器中不同，会存在数据冗余
//pragma pack()可以规定字节对齐方式，大家可以搜索
#pragma pack(push, 1)

// 接入层头 12B（固定）
struct PacketAccessHeader {
    uint16_t packet_size;   // 整包长度（含头尾）
    uint8_t  packet_seq;    // 分片序号
    uint8_t  packet_sum;    // 分片总数
    uint32_t trans_id;      // 交易号
    uint8_t  proto_ver;     // 协议版本
    uint8_t  reserved[3];   // 0
};

// 包头（固定部分）
struct PacketHeader {
    uint16_t magic_head;            // 0x0404
    PacketAccessHeader access;      // 12B
    char func_id[kFuncIdLen];       // 4B
};

// 包尾固定部分（紧跟 body 后）
struct PacketTailFixed {
    uint8_t option;                 // 预留
    char err_code[kErrCodeLen];     // "0000"
    char err_msg[kErrMsgLen];       // 0补齐
    uint32_t crc32;                 // CRC32（网络序）
    uint16_t magic_tail;            // 0x0505
};

#pragma pack(pop)

// 解码输出（给业务层使用）
struct DecodedPacket {
    uint32_t trans_id = 0;
    uint8_t  packet_seq = 1;
    uint8_t  packet_sum = 1;
    char     func_id[kFuncIdLen] = { 0 };

    std::vector<uint8_t> body;

    char err_code[kErrCodeLen] = { '0','0','0','0' };
    char err_msg[kErrMsgLen] = { 0 };
};

namespace ErrorCode {
    static constexpr char kOk[4] = { '0','0','0','0' };
    static constexpr char kBadFunc[4] = { '1','0','0','1' };
    static constexpr char kBadPacket[4] = { '1','0','0','2' };
    static constexpr char kCrcFail[4] = { '1','0','0','3' };
    static constexpr char kNotLogin[4] = { '2','0','0','1' };
    static constexpr char kAuthFail[4] = { '2','0','0','2' };
    static constexpr char kServerBusy[4] = { '3','0','0','1' };
    static constexpr char kInternal[4] = { '9','0','0','0' };
}  // namespace ErrorCode

}  // namespace ProtocolShared

