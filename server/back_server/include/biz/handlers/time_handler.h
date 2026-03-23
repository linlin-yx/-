#pragma once
#include "biz/handler.h"

class TimeHandler : public IHandler {
public:
	BizResponse Handle(const BizRequest& req) override;
};
