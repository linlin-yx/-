#pragma once
#include <cstdint>

/*
 * IpcEnvelope：前置<->后置 内部路由信封（不属于客户端协议）
 *
 * 用途：
 * - conn_id：标识前置中的某个连接（这里直接用客户端 fd 也可以）
 * - payload_len：有效数据长度
 * - payload：实际 bytes（客户端发来的原始数据）
 *
 * 注意：
 * - 该结构必须在前置与后置完全一致
 * - payload 是变长，实际存储时为：IpcEnvelope 头 + payload_len 字节数据
 */
#pragma pack(push, 1)
struct IpcEnvelope {
	int32_t  conn_id;       // 前置连接标识：可直接用 client fd
	uint64_t conn_uid;      // 连接唯一号（防 fd 复用串包）
	uint32_t payload_len;   // payload 长度
	// uint8_t payload[payload_len]; // 紧随其后
};
#pragma pack(pop)
