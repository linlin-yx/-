#pragma once
#include <cstdint>
#include <string>

#include "infra/kv_conf.h"

/*
 * FrontConfig：前置启动参数（支持 conf + argv 覆盖）
 * - login_timeout_sec：需求书要求 2 分钟未登录断开:contentReference[oaicite:7]{index=7}
 * - rt_interval_ms：实时日志刷新周期
 */
struct FrontConfig {
	uint16_t port = 9500;
	int workers = 4;

	std::string conf_path = "conf/front.conf";
	std::string log_dir = "logs";

	int rt_interval_ms = 1000;
	int rt_topn = 50;

	int login_timeout_sec = 120;     // 2分钟
	int heartbeat_timeout_sec = 60;  // 可后续按需求书细化
	int kick_scan_tick_ms = 1000;

	bool reset_ipc = false;
};

FrontConfig LoadFrontConfig(int argc, char** argv);
