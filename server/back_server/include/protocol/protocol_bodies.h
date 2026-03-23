#pragma once
#include <cstdint>
#include <cstring>
#include <algorithm>

#pragma pack(push, 1)

// =========================
// FuncId 常量（4字节 ASCII，不带 '\0'）
// =========================
static constexpr char kFuncHeartbeat[4] = { '0','0','0','1' }; //心跳业务
static constexpr char kFuncLogin[4] = { '1','0','0','1' }; //登录业务
static constexpr char kFuncRegister[4] = { '1','0','0','2' }; //注册业务
static constexpr char kFuncSendSmsCode[4] = { '1','0','0','3' };//短信服务业务

static constexpr char kFuncUploadFeature[4] = { '2','0','0','1' }; //上传图片特征业务
static constexpr char kFuncGetPlayRecord[4] = { '2','0','0','2' }; //获取播放记录业务

static constexpr char kFuncGetFeatureImageList[4] = { '2','0','0','3' }; // 获取特征图片列表
static constexpr char kFuncGetFeatureImage[4] = { '2','0','0','4' }; //查看特征图片

static constexpr char kFuncUploadPlayInfo[4] = { '2','0','1','0' }; //上传播放记录业务
static constexpr char kFuncGetVideoList[4] = { '2','0','2','0' }; // 获取视频列表

static constexpr char kFuncUploadVideoMeta[4] = { '2','0','2','1' }; // 上报元信息（路径/封面）
static constexpr char kFuncDeleteVideo[4] = { '2','0','2','2' }; // 删除（触发级联删播放记录）



// =========================
// 6.1 心跳 func_id="0001"
// Req: user_id(int32) + ts(char[14])
// Resp: ok(int32)
// =========================
struct HeartbeatReq {
	int32_t user_id;     // network order
	char ts[14];         // YYYYMMDDHHMMSS (14 bytes, no '\0' required)
};

struct HeartbeatResp {
	int32_t ok;          // network order: 1=正常
};

// =========================
// 6.2 登录 func_id="1001"
// Req: soft_ver[6] + username[20] + pwd_md5[32]（不带\0）
// Resp: user_id(int32) + login_ret(int32)
// =========================
struct LoginReq {
	char soft_ver[6];    // e.g. "010001" (not necessarily '\0')
	char username[20];   // <=20 bytes, recommend 0 padded
	char pwd_md5[32];    // 32 bytes md5 hex string, NO '\0'
};

struct LoginResp {
	int32_t user_id;     // network order
	int32_t login_ret;   // network order: 1成功/0失败
};

// =========================
// 6.3 注册 func_id="1002"
// Req: username[20] + pwd_md5[32]
// Resp: reg_ret(int32)
// =========================
struct RegisterReq {
	char mobile[20];        // 手机号（用于验证码绑定验证）
	char pwd_md5[32];       // 32字节 MD5 字符串（允许全0，服务端默认 123456 的 md5）
	int32_t Verifycode;     // 短信验证码（network order，6位整数）
};

struct RegisterResp {
	int32_t reg_ret;     // network order: 1成功/0失败
};

// =========================
// 6.4 发送短信验证码 func_id="1003"
// Req: mobile[20] + scene[4]（默认用 "1002" 表示注册场景）
// Resp: result + expire_sec + retry_after_sec + debug_code[6] + update_flowid[23]
// =========================
struct SendSmsCodeReq {
	char mobile[20];
};

struct SendSmsCodeResp {
	int32_t result;         // network order: 1成功/0失败
	int32_t expire_sec;     // network order: 例如 300
	int32_t retry_after_sec;// network order: 频控剩余秒数（0 表示无需等待）
	char debug_code[6];     // 开发/Mock 模式回填验证码；生产环境应为 0
	char update_flowid[23];
};

// =========================
// 6.5 特征截图上传 func_id="2001"
// Req: 固定头 + img_bytes[img_len]
// Resp: result(int32) + update_flowid[23]
// =========================

// 固定部分（后面紧跟 img_len 字节原始图片数据）
struct UploadFeatureReqFixed {
	int32_t user_id;     // network order
	int32_t video_id;    // network order
	char now_time[23];   // char[23]
	char img_fmt[4];     // "JPG"/"PNG" (4 bytes, can be 0 padded)
	int32_t img_len;     // network order, bytes
	// uint8_t img_bytes[img_len];  // 变长，编码时拼接
};

struct UploadFeatureResp {
	int32_t result;        // network order: 1成功/0失败
	char update_flowid[23];
};

// =========================
// 6.5.1 获取特征图片列表 func_id="2003"
// Req: user_id + offset + limit
// Resp: result + total + count + items[count]
// 说明：Resp 采用 “Header + items[count]”
// =========================
struct GetFeatureImageListReq {
	int32_t user_id;     // network order
	int32_t offset;      // network order（从0开始）
	int32_t limit;       // network order（建议 1~100）
};

// 单条记录（仅返回 created_at + update_flowid）
struct FeatureImageItem {
	char created_at[19];   // "YYYY-MM-DD HH:MM:SS"
	char update_flowid[23];// 该条记录流水（便于定位）
};

// Resp 头（后面紧跟 FeatureImageItem items[count]）
struct GetFeatureImageListRespHeader {
	int32_t result;        // network order: 1成功/0失败
	int32_t total;         // network order: 该 user_id 的总记录数（便于分页）
	int32_t count;         // network order: 本次返回条数
	// FeatureImageItem items[count];
};

// =========================
// 6.6 获取播放记录 func_id="2002"
// Req: user_id(int32) + video_id(int32)
// Resp: user_id + video_id + video_seek + video_duration + update_flowid[23]
// =========================
struct GetPlayRecordReq {
	int32_t user_id;     // network order
	int32_t video_id;    // network order
};

struct GetPlayRecordResp {
	int32_t user_id;         // network order
	int32_t video_id;        // network order
	int32_t video_seek;      // network order (sec)
	int32_t video_duration;  // network order (sec)
	char update_flowid[23];
};

// =========================
// 6.5.2 获取特征图片数据 func_id="2004"
// Req: update_flowid[23]
// Resp: GetFeatureImageRespFixed + img_bytes[img_len]（对外下发可能分片）
// =========================

// 2004 请求
struct GetFeatureImageReq {
	char update_flowid[23];  // 请求该图片的唯一标识符
};

// 2004 响应固定头（后面紧跟 img_len 字节原始图片数据）
struct GetFeatureImageRespFixed {
	int32_t result;           // network order: 1成功/0失败
	int32_t img_len;          // network order: 图片的总字节数
};

// =========================
// （IPC 内部）2004 元信息回包：后置->前置
// 说明：后置不回传图片字节（IPC=4096），只回 meta；由前置读文件并分片下发
// =========================
struct GetFeatureImageMetaResp {
	int32_t result;           // network order: 1成功/0失败
	int32_t img_len;          // network order: 图片的总字节数
	char img_fmt[4];          // "JPG"/"PNG"（4字节，可0填充）
	char img_path[256];       // 图片绝对/相对路径（前置用来读文件）
	char update_flowid[23];   // echo（便于日志）
};

// =========================
// 6.7 上传播放记录信息 func_id="2010"
// Req: user_id + video_id + video_name[64] + seek_sec + duration_sec + play_time[19] + location[64]
// Resp: result + update_flowid[23]
// =========================
struct UploadPlayInfoReq {
	int32_t user_id;        // network order
	int32_t video_id;       // network order
	char video_name[64];
	int32_t seek_sec;       // network order
	int32_t duration_sec;   // network order
	char play_time[19];     // e.g. "YYYY-MM-DD HH:MM:SS" (19 bytes)
	char location[64];
};

struct UploadPlayInfoResp {
	int32_t result;         // network order: 1成功/0失败
	char update_flowid[23];
};

// =========================
// 视频业务（与 videos 表匹配，内容在本地，仅存路径/封面路径）
// =========================

// 2021 上报视频元信息（写入/更新 videos 表）
// Req: user_id + video_name[64] + video_path[256] + cover_path[256] + cover_fmt[4]
// Resp: result + video_id + update_flowid
struct UploadVideoMetaReq {
	int32_t user_id;          // network order
	char video_name[64];
	char video_path[256];
	char cover_path[256];
	char cover_fmt[4];        // "JPG"/"PNG"
};

struct UploadVideoMetaResp {
	int32_t result;           // network order
	int32_t video_id;         // network order
	char update_flowid[23];
};

// 2020 获取视频列表（客户端展示用）
// Req: user_id + offset + limit
// Resp: header + items[count]
struct GetVideoListReq {
	int32_t user_id;          // network order
	int32_t offset;           // network order
	int32_t limit;            // network order
};

struct VideoItem {
	int32_t video_id;         // network order
	char video_name[64];
	char video_path[256];
	char cover_path[256];
	char cover_fmt[4];
};

struct GetVideoListRespHeader {
	int32_t result;           // network order
	int32_t count;            // network order
	// VideoItem items[count]; // 变长
};

// 2022 删除视频（DELETE videos；数据库级联删除 play_records）
// Req: user_id + video_id
// Resp: result + update_flowid
struct DeleteVideoReq {
	int32_t user_id;          // network order
	int32_t video_id;         // network order
};

struct DeleteVideoResp {
	int32_t result;           // network order
	char update_flowid[23];
};

#pragma pack(pop)

// =========================
// 通用填充工具：固定长度 char[] 0 填充，避免越界
//具体用法大家可以搜索关键字inline 内联函数声明
// =========================
inline void FillFixed(char* dst, size_t dst_len, const char* src) {
	std::memset(dst, 0, dst_len);
	if (!src) return;
	const size_t n = std::min(dst_len, std::strlen(src));
	std::memcpy(dst, src, n);
}

