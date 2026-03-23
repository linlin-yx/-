#include "ipc/ipc_server.h"
#include "ipc/ipc_envelope.h"
#include <iostream>
#include <vector>

/*
 * 后置回显服务（Step2 测试程序）
 *
 * 行为：
 * - 阻塞等待 REQ MQ 消息
 * - 读取请求 slot 的 bytes
 * - 原样写入 resp slot
 * - 通过 RESP MQ 通知前置
 *
 * 说明：
 * - 当前阶段不解析业务，不访问数据库
 * - 用于验证“后置进程能正确消费请求并返回响应”
 */

int main() {
    try {
        IpcServer server;
        std::cout << "[BACK] ipc_echo_back started.\n";

        while (true) {
            uint32_t req_idx = 0;
            if (!server.RecvReq(req_idx)) continue;

            std::vector<uint8_t> in;
            if (!server.ReadReq(req_idx, in)) continue;

            // 可选：检查信封头是否完整
            if (in.size() < sizeof(IpcEnvelope)) {
                std::cerr << "[BACK] invalid envelope size=" << in.size() << "\n";
                server.SendResp(req_idx, in.data(), static_cast<uint32_t>(in.size()));
                continue;
            }

            // 回显：原样返回（包含 conn_id 和 payload）
            server.SendResp(req_idx, in.data(), static_cast<uint32_t>(in.size()));

            const IpcEnvelope* env = reinterpret_cast<const IpcEnvelope*>(in.data());
            std::cout << "[BACK] handled conn_id=" << env->conn_id
                << " payload_len=" << env->payload_len << "\n";
        }
    }
    catch (const std::exception& ex) {
        std::cerr << "[BACK][EXCEPTION] " << ex.what() << "\n";
        return 2;
    }
}
