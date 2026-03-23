#pragma once
#include <cstdint>

/*
 * 共享内存布局（前置/后置必须完全一致）
 *
 * 设计说明：
 * 1) 共享内存负责承载“真实数据”（payload bytes）
 * 2) 消息队列只负责“事件通知”（告诉对方哪个 slot 可读）
 * 3) 信号量负责并发控制：
 *    - mutex：保护 slot 状态修改（扫描/占用/释放）
 *    - free ：限制可用 slot 数量（防止覆盖写）
 *
 * 注意：
 * - 任何字段长度、结构体成员顺序修改都会破坏兼容性。
 * - 修改后必须同时更新前置与后置，并清理旧 IPC 资源（ipcrm 或测试 Remove）。
 */

#pragma pack(push, 1)

 // 用于判定共享内存是否已经初始化（避免重复初始化覆盖数据）
static constexpr uint32_t kShmMagic = 0x36036036;

// 请求/响应 slot 数量（容量控制；可根据压力测试调整）
static constexpr uint32_t kReqCap = 256;
static constexpr uint32_t kRespCap = 256;

// 单个 slot payload 最大长度（当前阶段用于通道联调；后续可调整但必须两端同步）
static constexpr uint32_t kSlotPayloadMax = 4096;

/*
 * slot 状态机：
 * - kFree    ：空闲，可被分配
 * - kWriting ：写入中（防止对方读取到半包/脏数据）
 * - kReady   ：写入完成，可被对方读取
 * - kReading ：预留状态（当前阶段可不强制使用）
 */
enum class SlotState : uint32_t {
	kFree = 0,
	kWriting = 1,
	kReady = 2,
	kReading = 3,
};

// 共享内存头部：用于自检与版本管理
struct ShmHeader {
	uint32_t magic;     // 固定为 kShmMagic
	uint32_t version;   // 结构版本号，当前为 1
	uint32_t req_cap;   // 请求区 slot 数量（自检用）
	uint32_t resp_cap;  // 响应区 slot 数量（自检用）
};

/*
 * slot 数据结构：
 * - state     ：slot 状态（SlotState）
 * - slot_idx  ：slot 下标，仅用于日志/调试
 * - data_len  ：payload 实际长度（<= kSlotPayloadMax）
 * - data      ：payload 原始字节（不关心业务结构）
 */
struct ShmSlot {
	uint32_t state;
	uint32_t slot_idx;
	uint32_t data_len;
	uint8_t  data[kSlotPayloadMax];
};

// 共享内存总布局：header + 请求slot数组 + 响应slot数组
struct ShmLayout {
	ShmHeader header;
	ShmSlot   req[kReqCap];
	ShmSlot   resp[kRespCap];
};

/*
 * 消息队列通知消息：
 * - 只传 slot_idx（以及 is_resp），不传真实 payload
 * - 真实数据始终放在共享内存 slot.data 内
 *
 * 好处：
 * - 消息队列消息体极小，效率高
 * - 避免 msgqueue 拷贝大数据
 * - slot_idx 就能定位共享内存数据，适合高并发
 */
struct IpcMsg {
	long     mtype;     // 消息类型，建议固定为 1（简化接收）
	uint8_t  is_resp;   // 0=请求 1=响应（测试/调试辅助）
	uint32_t slot_idx;  // 对应共享内存 slot 下标
	uint32_t req_slot_idx; // 仅resp使用：对应的请求slot下标（用于前置释放）
};

#pragma pack(pop)

/*
 * 信号量索引固定约定（必须冻结，前后置一致）：
 * - kSemReqMutex  ：请求区互斥锁（保护 req slot 状态）
 * - kSemReqFree   ：请求区空闲计数（容量控制）
 * - kSemRespMutex ：响应区互斥锁（保护 resp slot 状态）
 * - kSemRespFree  ：响应区空闲计数（容量控制）
 */
enum SemIndex : int {
	kSemReqMutex = 0,
	kSemReqFree = 1,
	kSemRespMutex = 2,
	kSemRespFree = 3,
	kSemCount = 4
};
