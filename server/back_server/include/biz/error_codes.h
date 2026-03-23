#pragma once

// 4 字节 ASCII 错误码（协议尾部 err_code[4]）
namespace BizErrorCode {
	static constexpr const char* kOk = "0000";

	static constexpr const char* kBadBody = "0400"; // body 长度不对/缺字段
	static constexpr const char* kLoginFail = "0401"; // 用户名/密码不匹配
	static constexpr const char* kUnknownFunc = "0404"; // 未知 func_id

	static constexpr const char* kBadMobile = "0402"; //手机号错误
	static constexpr const char* kSmsTooFast = "0403"; //重复发送
	static constexpr const char* kVerifyFail = "0405"; //短信验证失败
	static constexpr const char* kUserExists = "0406"; //用户已存在

	static constexpr const char* kDbError = "0500"; //数据库查询失败
	static constexpr const char* kSmsProviderFail = "0501"; //短信业务api发送失败
}
