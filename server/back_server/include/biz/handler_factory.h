#pragma once
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

#include "biz/handler.h"

/*
 * HandlerFactory：工厂（注册式）
 *
 * - Register(cmd, creator)
 * - Create(cmd) -> handler
 *
 * 好处：
 * - 新增业务只需新增 handler 文件 + 注册一次
 * - 框架主流程不用改，不会形成巨大 switch(cmd)
 */
class HandlerFactory {
public:
	using Creator = std::function<std::unique_ptr<IHandler>()>;

	void Register(const std::string& cmd, Creator creator);
	std::unique_ptr<IHandler> Create(const std::string& cmd) const;

private:
	std::unordered_map<std::string, Creator> creators_;
};
