#include "biz/handlers/unknown_handler.h"

#include <cstring>

BizResponse UnknownHandler::Handle(const BizRequest& req, MysqlClient& db) {
    (void)db;

    BizResponse resp;
    resp.conn_id = req.conn_id;
    resp.trans_id = req.trans_id;
    resp.func_id = req.func_id;

    resp.err_code = "0404";
    resp.err_msg = "unknown func";

    const char* tip = "unsupported func_id. example: 1001(login)\n";
    resp.body_bytes.assign(tip, tip + std::strlen(tip));
    return resp;
}
