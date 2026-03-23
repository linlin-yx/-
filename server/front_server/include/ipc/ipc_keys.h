#pragma once
#include <sys/types.h>

/*
 * System V IPC 的 key 统一定义：
 * - 前置/后置必须使用完全一致的 key 才能访问同一组 IPC 资源。
 * - 开发阶段使用固定 key，避免 ftok() 路径/权限差异导致 key 不一致。
 * - 生产或多环境可改为 ftok()，但必须保证两端生成逻辑一致。
 */
static constexpr key_t kShmKey = 0x36036001;  // 共享内存 key（承载真实数据）
static constexpr key_t kSemKey = 0x36036002;  // 信号量集 key（控制并发与互斥）
static constexpr key_t kReqMqKey = 0x36036003;  // 请求消息队列 key（通知“有请求slot可读”）
static constexpr key_t kRespMqKey = 0x36036004;  // 响应消息队列 key（通知“有响应slot可读”）

/*
 * IPC 权限：
 * - 0666：允许同机器上其它用户进程读写（开发联调更方便）
 * - 若需要更严格权限可调整为 0600
 */
static constexpr int kIpcPerm = 0666;
