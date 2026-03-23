#pragma once
#include <sys/stat.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

/*
 * KvConf：key=value 配置 + argv 覆盖
 * - conf：忽略空行与以 # 开头的注释
 * - argv：支持 --k=v / --k v / --flag
 * - 优先级：argv > conf > default
 */
class KvConf {
public:
    void LoadFileIfExists(const std::string& path) {
        if (path.empty() || !FileExists(path)) return;
        std::ifstream fin(path.c_str());
        if (!fin.is_open()) return;

        std::string line;
        while (std::getline(fin, line)) {
            line = Trim(line);
            if (line.empty()) continue;
            if (line[0] == '#') continue;

            const size_t eq = line.find('=');
            if (eq == std::string::npos) continue;

            std::string k = Trim(line.substr(0, eq));
            std::string v = Trim(line.substr(eq + 1));
            if (!k.empty()) kv_[k] = v;
        }
    }

    void ApplyArgv(int argc, char** argv) {
        for (int i = 1; i < argc; ++i) {
            std::string s(argv[i]);
            if (s.rfind("--", 0) != 0) continue;
            s = s.substr(2);

            // --k=v
            const size_t eq = s.find('=');
            if (eq != std::string::npos) {
                kv_[s.substr(0, eq)] = s.substr(eq + 1);
                continue;
            }

            // --flag
            if (i + 1 >= argc || std::string(argv[i + 1]).rfind("--", 0) == 0) {
                kv_[s] = "1";
                continue;
            }

            // --k v
            kv_[s] = argv[i + 1];
            ++i;
        }
    }

    bool Has(const std::string& k) const { return kv_.find(k) != kv_.end(); }

    std::string GetString(const std::string& k, const std::string& def) const {
        auto it = kv_.find(k);
        if (it == kv_.end()) return def;
        return it->second;
    }

    int GetInt(const std::string& k, int def) const {
        auto it = kv_.find(k);
        if (it == kv_.end()) return def;
        return std::atoi(it->second.c_str());
    }

    bool GetBool(const std::string& k, bool def) const {
        auto it = kv_.find(k);
        if (it == kv_.end()) return def;
        std::string v = it->second;
        std::transform(v.begin(), v.end(), v.begin(),
            [](unsigned char c) { return (char)std::tolower(c); });
        if (v == "1" || v == "true" || v == "yes" || v == "on") return true;
        if (v == "0" || v == "false" || v == "no" || v == "off") return false;
        return def;
    }

private:
    static bool FileExists(const std::string& path) {
        struct stat st;
        return ::stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
    }

    static std::string Trim(const std::string& s) {
        size_t b = 0;
        while (b < s.size() && std::isspace((unsigned char)s[b])) ++b;
        size_t e = s.size();
        while (e > b && std::isspace((unsigned char)s[e - 1])) --e;
        return s.substr(b, e - b);
    }

    std::unordered_map<std::string, std::string> kv_;
};
