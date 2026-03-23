#include "biz/handlers/echo_handler.h"

BizResponse EchoHandler::Handle(const BizRequest& req) {
	BizResponse resp;
	resp.conn_id = req.conn_id;
	resp.code = 0;
	resp.msg = "ok";
	resp.body = req.body;  // 原样返回
	return resp;
}
