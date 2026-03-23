#include "biz/handlers/time_handler.h"

#include <ctime>

BizResponse TimeHandler::Handle(const BizRequest& req) {
	(void)req;
	BizResponse resp;
	resp.conn_id = req.conn_id;
	resp.code = 0;
	resp.msg = "ok";

	std::time_t t = std::time(nullptr);
	resp.body = std::string(std::ctime(&t));  // 带换行，调试足够
	return resp;
}
