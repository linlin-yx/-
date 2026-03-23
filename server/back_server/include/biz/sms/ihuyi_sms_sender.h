#pragma once
#include <string>

/*
 * 互亿无线短信发送封装（HTTP socket，Ubuntu16.04 + C++11）
 *
 * 环境变量：
 *  - MOCK_SMS=1            => 不发真实短信，直接返回成功
 *  - IHUYI_ACCOUNT=xxx
 *  - IHUYI_PASSWORD=xxx
 *  - IHUYI_HOST=api.ihuyi.com（可选）
 *
 * 返回：
 *  - ok=true 表示平台返回 code==2（或 MOCK）
 *  - provider_msg/resp_raw 便于日志排错
 */
class IhuyiSmsSender {
public:
    struct Result {
        bool ok = false;
        int provider_code = 0;      // 解析到的 code
        std::string provider_msg;   // msg
        std::string resp_raw;       // 原始响应（截断后）
    };

    // 发送验证码短信（content 由内部拼接）
    static Result SendVerifyCode(const std::string& mobile, const std::string& code6);

private:
    static bool IsMock();
    static std::string GetEnv(const char* k, const std::string& defv);
    static std::string UrlEncodeForm(const std::string& s);

    static bool TcpConnect80(const std::string& host, int& out_fd);
    static bool HttpPostForm(int fd, const std::string& host,
        const std::string& uri, const std::string& form_body,
        std::string& out_resp);

    static void ParseJsonBestEffort(const std::string& resp, int& out_code, std::string& out_msg);
};
