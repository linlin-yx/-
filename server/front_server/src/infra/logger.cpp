#include "infra/logger.h"

#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <cstring>
#include <ctime>
#include <sstream>
#include <vector>

static bool IsDirExists(const std::string& path) {
    struct stat st;
    if (::stat(path.c_str(), &st) != 0) return false;
    return S_ISDIR(st.st_mode);
}

// mkdir -p
static bool MkdirP(const std::string& dir) {
    if (dir.empty()) return false;
    if (IsDirExists(dir)) return true;

    std::vector<std::string> parts;
    std::string cur;
    for (size_t i = 0; i < dir.size(); ++i) {
        cur.push_back(dir[i]);
        if (dir[i] == '/') parts.push_back(cur);
    }
    parts.push_back(dir);

    for (const auto& p : parts) {
        if (p.empty()) continue;
        if (IsDirExists(p)) continue;
        if (::mkdir(p.c_str(), 0755) != 0) {
            if (errno == EEXIST) continue;
            return false;
        }
    }
    return true;
}

Logger::Logger(std::string dir, std::string prefix) { Init(std::move(dir), std::move(prefix)); }

Logger::~Logger() {
    std::lock_guard<std::mutex> lk(mu_);
    if (fp_) {
        std::fflush(fp_);
        std::fclose(fp_);
        fp_ = nullptr;
    }
}

void Logger::Init(std::string dir, std::string prefix) {
    std::lock_guard<std::mutex> lk(mu_);
    dir_ = std::move(dir);
    prefix_ = std::move(prefix);
    opened_ymd_.clear();
    if (fp_) {
        std::fflush(fp_);
        std::fclose(fp_);
        fp_ = nullptr;
    }
    RotateIfNeededLocked();
}

bool Logger::EnsureDir(const std::string& dir) {
    return MkdirP(dir);
}

std::string Logger::TodayYmd() const {
    time_t t = ::time(nullptr);
    struct tm tmv;
    localtime_r(&t, &tmv);
    char buf[16] = { 0 };
    std::snprintf(buf, sizeof(buf), "%04d%02d%02d",
        tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday);
    return std::string(buf);
}

std::string Logger::NowTs() const {
    time_t t = ::time(nullptr);
    struct tm tmv;
    localtime_r(&t, &tmv);
    char buf[32] = { 0 };
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d",
        tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
        tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
    return std::string(buf);
}

std::string Logger::LevelStr(Level lv) const {
    switch (lv) {
    case Level::kInfo: return "INFO";
    case Level::kWarn: return "WARN";
    case Level::kError: return "ERROR";
    case Level::kDebug: return "DEBUG";
    }
    return "INFO";
}

void Logger::RotateIfNeededLocked() {
    const std::string ymd = TodayYmd();
    if (fp_ && ymd == opened_ymd_) return;

    if (!EnsureDir(dir_)) {
        // 如果目录创建失败，退化为当前目录
        dir_.clear();
    }

    if (fp_) {
        std::fflush(fp_);
        std::fclose(fp_);
        fp_ = nullptr;
    }

    opened_ymd_ = ymd;
    std::string path = dir_.empty()
        ? (prefix_ + "_" + ymd + ".log")
        : (dir_ + "/" + prefix_ + "_" + ymd + ".log");

    fp_ = std::fopen(path.c_str(), "a");
    if (!fp_) {
        // 最后兜底：stderr
        fp_ = stderr;
    }
}

void Logger::WriteLine(const std::string& line) {
    std::lock_guard<std::mutex> lk(mu_);
    RotateIfNeededLocked();
    std::fwrite(line.data(), 1, line.size(), fp_);
    std::fwrite("\n", 1, 1, fp_);
    fflush(fp_);
}

void Logger::Log(Level lv, const char* fmt, ...) {
    char msg[2048];
    std::va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);

    std::ostringstream oss;
    oss << NowTs() << " [" << LevelStr(lv) << "] " << msg;

    WriteLine(oss.str());
}

void Logger::Flush() {
    std::lock_guard<std::mutex> lk(mu_);
    if (fp_) std::fflush(fp_);
}
