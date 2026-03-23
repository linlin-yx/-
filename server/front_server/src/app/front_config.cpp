#include "app/front_config.h"

#include <string>

static std::string GetArgValue(int argc, char** argv, const std::string& key) {
    const std::string k1 = "--" + key + "=";
    const std::string k2 = "--" + key;
    for (int i = 1; i < argc; ++i) {
        std::string s(argv[i]);
        if (s.rfind(k1, 0) == 0) return s.substr(k1.size());
        if (s == k2 && i + 1 < argc) return argv[i + 1];
    }
    return "";
}

FrontConfig LoadFrontConfig(int argc, char** argv) {
    FrontConfig cfg;

    const std::string conf = GetArgValue(argc, argv, "conf");
    if (!conf.empty()) cfg.conf_path = conf;

    KvConf kv;
    kv.LoadFileIfExists(cfg.conf_path);
    kv.ApplyArgv(argc, argv);

    cfg.port = (uint16_t)kv.GetInt("port", cfg.port);
    cfg.workers = kv.GetInt("workers", cfg.workers);

    cfg.log_dir = kv.GetString("log_dir", cfg.log_dir);

    cfg.rt_interval_ms = kv.GetInt("rt_interval_ms", cfg.rt_interval_ms);
    cfg.rt_topn = kv.GetInt("rt_topn", cfg.rt_topn);

    cfg.login_timeout_sec = kv.GetInt("login_timeout_sec", cfg.login_timeout_sec);
    cfg.heartbeat_timeout_sec = kv.GetInt("heartbeat_timeout_sec", cfg.heartbeat_timeout_sec);

    cfg.reset_ipc = kv.GetBool("reset-ipc", cfg.reset_ipc);
    return cfg;
}
