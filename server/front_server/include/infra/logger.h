#pragma once
#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <string>

/*
 * Logger：按天滚动日志文件（YYYYMMDD），线程安全
 * - prefix_YYYYMMDD.log
 * - 每行都带时间戳，便于 grep/回放
 */
class Logger {
public:
	enum class Level { kInfo, kWarn, kError, kDebug };

	Logger() = default;
	Logger(std::string dir, std::string prefix);
	~Logger();

	// 支持运行时设置（用于 main 里先解析配置再 Init）
	void Init(std::string dir, std::string prefix);

	void Log(Level lv, const char* fmt, ...);
	void Flush();

	// 直接写一行（已经是最终字符串）
	void WriteLine(const std::string& line);

private:
	void RotateIfNeededLocked();
	std::string TodayYmd() const;
	std::string NowTs() const;
	std::string LevelStr(Level lv) const;
	bool EnsureDir(const std::string& dir);

private:
	std::mutex mu_;
	std::string dir_;
	std::string prefix_;
	std::string opened_ymd_;
	std::FILE* fp_ = nullptr;
};

// 便捷宏（可选）
#define LOGI(L, FMT, ...) (L).Log(Logger::Level::kInfo,  FMT, ##__VA_ARGS__)
#define LOGW(L, FMT, ...) (L).Log(Logger::Level::kWarn,  FMT, ##__VA_ARGS__)
#define LOGE(L, FMT, ...) (L).Log(Logger::Level::kError, FMT, ##__VA_ARGS__)
#define LOGD(L, FMT, ...) (L).Log(Logger::Level::kDebug, FMT, ##__VA_ARGS__)
