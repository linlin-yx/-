#pragma once

#include <cstdint>
#include <string>

#include "db/mysql_client.h"

/*
 * BizLogDao：biz_logs 表写入（详细业务日志）
 *
 * 字段映射（schema.sql / biz_logs）：
 * - user_id     BIGINT UNSIGNED NULL
 * - trans_id    INT UNSIGNED    NULL
 * - func_id     CHAR(4)         NULL
 * - direction   TINYINT         NOT NULL   (0=request, 1=response)
 * - result_code CHAR(4)         NOT NULL   (协议 ErrCode)
 * - cost_ms     INT             NULL       (后置业务处理耗时)
 * - remark      VARCHAR(255)    NULL       (简要说明：不要存敏感/大文本)
 */
class BizLogDao {
public:
    static bool Insert(MysqlClient& db,
        bool has_user_id, uint64_t user_id,
        bool has_trans_id, uint32_t trans_id,
        const std::string& func_id,
        int direction,
        const std::string& result_code,
        bool has_cost_ms, int cost_ms,
        const std::string& remark);
};
