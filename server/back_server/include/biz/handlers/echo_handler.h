#pragma once
#include "biz/handler.h"

class EchoHandler : public IHandler {
public:
	BizResponse Handle(const BizRequest& req) override;
};
