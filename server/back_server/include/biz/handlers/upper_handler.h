#pragma once
#include "biz/handler.h"

class UpperHandler : public IHandler {
public:
	BizResponse Handle(const BizRequest& req) override;
};
