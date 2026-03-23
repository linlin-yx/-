#include "biz/handlers/upper_handler.h"

#include <cctype>

BizResponse UpperHandler::Handle(const BizRequest& req) {
    BizResponse resp;
    resp.conn_id = req.conn_id;
    resp.code = 0;
    resp.msg = "ok";

    resp.body = req.body;
    for (auto& ch : resp.body) {
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    return resp;
}
