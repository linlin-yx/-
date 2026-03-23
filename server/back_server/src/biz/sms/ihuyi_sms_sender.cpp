#include "biz/sms/ihuyi_sms_sender.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>


// ====== HARD CODE DEFAULT (fallback) ======
static const char* kDefaultIhuyiAccount = "C59437906";
static const char* kDefaultIhuyiPassword = "854917e6204becbb65a0584cd67499d1";

static std::string GetEnvOrDefault(const char* key, const char* defv) {
    const char* v = std::getenv(key);
    if (v && *v) return std::string(v);
    return defv ? std::string(defv) : std::string();
}


static std::string TrimResp(const std::string& s, size_t maxn) {
    if (s.size() <= maxn) return s;
    return s.substr(0, maxn);
}

bool IhuyiSmsSender::IsMock() {
    const char* v = std::getenv("MOCK_SMS");
    return (v && std::string(v) == "1");
}


std::string IhuyiSmsSender::UrlEncodeForm(const std::string& s) {
    // application/x-www-form-urlencoded：空格变 +，其他非安全字符 %XX
    static const char* hex = "0123456789ABCDEF";
    std::string out;
    out.reserve(s.size() * 3);

    for (unsigned char ch : s) {
        if (std::isalnum(ch) || ch == '-' || ch == '_' || ch == '.' || ch == '~') {
            out.push_back((char)ch);
        }
        else if (ch == ' ') {
            out.push_back('+');
        }
        else {
            out.push_back('%');
            out.push_back(hex[(ch >> 4) & 0xF]);
            out.push_back(hex[ch & 0xF]);
        }
    }
    return out;
}

bool IhuyiSmsSender::TcpConnect80(const std::string& host, int& out_fd) {
    out_fd = -1;
    struct hostent* he = ::gethostbyname(host.c_str());
    if (!he || !he->h_addr) return false;

    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return false;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(80);
    addr.sin_addr = *((struct in_addr*)he->h_addr);

    if (::connect(fd, (sockaddr*)&addr, sizeof(addr)) != 0) {
        ::close(fd);
        return false;
    }

    out_fd = fd;
    return true;
}

bool IhuyiSmsSender::HttpPostForm(int fd, const std::string& host,
    const std::string& uri, const std::string& form_body,
    std::string& out_resp) {

    std::ostringstream oss;
    oss << "POST " << uri << " HTTP/1.1\r\n"
        << "Host: " << host << "\r\n"
        << "Connection: close\r\n"
        << "Content-Type: application/x-www-form-urlencoded\r\n"
        << "Content-Length: " << form_body.size() << "\r\n\r\n"
        << form_body;

    const std::string req = oss.str();
    ssize_t wn = ::write(fd, req.data(), req.size());
    if (wn <= 0) return false;

    char buf[4096];
    out_resp.clear();
    while (true) {
        ssize_t n = ::read(fd, buf, sizeof(buf));
        if (n == 0) break;
        if (n < 0) return false;
        out_resp.append(buf, buf + n);
        if (out_resp.size() > 64 * 1024) break; // 防止异常响应
    }
    return true;
}

static bool ParseIntAfterColon(const std::string& s, size_t pos, int& out) {
    // 找 ':' 后的数字（可能带引号）
    size_t i = s.find(':', pos);
    if (i == std::string::npos) return false;
    i++;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\"')) i++;
    bool neg = false;
    if (i < s.size() && s[i] == '-') { neg = true; i++; }
    long v = 0;
    bool any = false;
    while (i < s.size() && std::isdigit((unsigned char)s[i])) {
        any = true;
        v = v * 10 + (s[i] - '0');
        i++;
    }
    if (!any) return false;
    out = (int)(neg ? -v : v);
    return true;
}

static bool ParseStringAfterColon(const std::string& s, size_t pos, std::string& out) {
    size_t i = s.find(':', pos);
    if (i == std::string::npos) return false;
    i++;
    while (i < s.size() && (s[i] == ' ')) i++;
    if (i >= s.size() || s[i] != '\"') return false;
    i++;
    size_t j = s.find('\"', i);
    if (j == std::string::npos) return false;
    out = s.substr(i, j - i);
    return true;
}

void IhuyiSmsSender::ParseJsonBestEffort(const std::string& resp, int& out_code, std::string& out_msg) {
    out_code = 0;
    out_msg.clear();

    // 互亿无线常见 json： {"code":2,"msg":"提交成功","smsid":"..."}
    // 有时 HTTP 响应头+body，先找 '{'
    size_t b = resp.find('{');
    if (b == std::string::npos) return;
    std::string body = resp.substr(b);

    size_t pcode = body.find("\"code\"");
    if (pcode != std::string::npos) {
        int c = 0;
        if (ParseIntAfterColon(body, pcode, c)) out_code = c;
        else {
            // 可能是 "2" 形式
            std::string tmp;
            if (ParseStringAfterColon(body, pcode, tmp)) out_code = std::atoi(tmp.c_str());
        }
    }

    size_t pmsg = body.find("\"msg\"");
    if (pmsg != std::string::npos) {
        std::string m;
        if (ParseStringAfterColon(body, pmsg, m)) out_msg = m;
    }
}

IhuyiSmsSender::Result IhuyiSmsSender::SendVerifyCode(const std::string& mobile, const std::string& code6) {
    Result r;

    if (IsMock()) {
        r.ok = true;
        r.provider_code = 2;
        r.provider_msg = "MOCK_OK";
        r.resp_raw = "MOCK";
        return r;
    }

    //const std::string account = GetEnv("IHUYI_ACCOUNT", "");
    //const std::string password = GetEnv("IHUYI_PASSWORD", "");
    const std::string host = GetEnvOrDefault("IHUYI_HOST", "api.ihuyi.com");
    const std::string uri = "/sms/Submit.json";

    std::string account = GetEnvOrDefault("IHUYI_ACCOUNT", kDefaultIhuyiAccount);
    std::string password = GetEnvOrDefault("IHUYI_PASSWORD", kDefaultIhuyiPassword);

    if (account.empty() || password.empty()) {
        r.ok = false;
        r.provider_msg = "missing IHUYI_ACCOUNT/IHUYI_PASSWORD";
        return r;
    }


    std::string content = "您的验证码是：" + code6 + "。请不要把验证码泄露给其他人。";
    std::ostringstream form;
    form << "account=" << UrlEncodeForm(account)
        << "&password=" << UrlEncodeForm(password)
        << "&mobile=" << UrlEncodeForm(mobile)
        << "&content=" << UrlEncodeForm(content);

    int fd = -1;
    if (!TcpConnect80(host, fd)) {
        r.ok = false;
        r.provider_msg = "tcp connect failed";
        return r;
    }

    std::string resp;
    bool ok = HttpPostForm(fd, host, uri, form.str(), resp);
    ::close(fd);

    r.resp_raw = TrimResp(resp, 4096);

    if (!ok) {
        r.ok = false;
        r.provider_msg = "http post failed";
        return r;
    }

    int code = 0;
    std::string msg;
    ParseJsonBestEffort(resp, code, msg);
    r.provider_code = code;
    r.provider_msg = msg;

    // 互亿无线：code==2 表示成功
    r.ok = (code == 2);
    if (r.provider_msg.empty()) r.provider_msg = r.ok ? "OK" : "FAIL";
    return r;
}
