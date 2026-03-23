
PRAGMA foreign_keys = ON;

-- =========================================
-- 1. 用户表：登录 / 注册
-- =========================================
CREATE TABLE IF NOT EXISTS t_user (
    id            INTEGER PRIMARY KEY AUTOINCREMENT,
    username      TEXT    NOT NULL UNIQUE,      -- 账号，6~10位字母数字
    password_md5  TEXT    NOT NULL,             -- 密码 MD5
    nickname      TEXT    NOT NULL,             -- 昵称
    create_time   TEXT    NOT NULL DEFAULT (datetime('now', 'localtime')) -- 注册时间
);

CREATE INDEX IF NOT EXISTS idx_user_username ON t_user(username);


-- =========================================
-- 2. 设备表：摄像头 / 模拟通道 / 传感器节点
-- =========================================
-- device_type:
--   1 = 实际摄像头
--   2 = 模拟视频通道
--   3 = 传感器节点
CREATE TABLE IF NOT EXISTS t_device (
    id             INTEGER PRIMARY KEY AUTOINCREMENT,
    device_code    TEXT    NOT NULL UNIQUE,      -- 设备编号
    device_name    TEXT    NOT NULL,             -- 设备名称
    device_type    INTEGER NOT NULL CHECK (device_type IN (1, 2, 3)),
    channel_no     INTEGER,                      -- 通道号（可选）
    connect_time   TEXT    NOT NULL,             -- 接入时间
    is_online      INTEGER NOT NULL DEFAULT 0 CHECK (is_online IN (0, 1)),
    remark         TEXT                          -- 备注
);

CREATE INDEX IF NOT EXISTS idx_device_type ON t_device(device_type);


-- =========================================
-- 3. 视频文件表：本地录制的视频信息
-- =========================================
CREATE TABLE IF NOT EXISTS t_video_file (
    id              INTEGER PRIMARY KEY AUTOINCREMENT,
    file_path       TEXT    NOT NULL,            -- 录像文件路径（H264）
    start_time      TEXT    NOT NULL,            -- 录制开始时间
    end_time        TEXT,                        -- 录制结束时间（可为空，录制中）
    duration_sec    INTEGER,                     -- 时长（秒，可选）
    file_size_bytes INTEGER,                     -- 文件大小（字节，可选）
    device_id       INTEGER,                     -- 对应的设备（摄像头）
    create_time     TEXT    NOT NULL DEFAULT (datetime('now', 'localtime')),

    FOREIGN KEY (device_id) REFERENCES t_device(id) ON DELETE SET NULL
);

CREATE INDEX IF NOT EXISTS idx_video_start_time ON t_video_file(start_time);
CREATE INDEX IF NOT EXISTS idx_video_device ON t_video_file(device_id);


-- =========================================
-- 4. 传感器数据表：温度 / 湿度 / 光照
-- =========================================
CREATE TABLE IF NOT EXISTS t_sensor_data (
    id            INTEGER PRIMARY KEY AUTOINCREMENT,
    device_id     INTEGER,                       -- 对应的传感器节点 / 设备
    temperature   REAL,                          -- 温度值
    humidity      REAL,                          -- 湿度值
    illumination  REAL,                          -- 光照强度
    collected_at  TEXT    NOT NULL,              -- 采集时间（实际采集）
    create_time   TEXT    NOT NULL DEFAULT (datetime('now', 'localtime')),

    FOREIGN KEY (device_id) REFERENCES t_device(id) ON DELETE SET NULL
);

CREATE INDEX IF NOT EXISTS idx_sensor_time ON t_sensor_data(collected_at);
CREATE INDEX IF NOT EXISTS idx_sensor_device_time ON t_sensor_data(device_id, collected_at);


-- =========================================
-- 5. 告警表：温度 / 湿度 / 光照 告警信息
-- =========================================
-- 告警类型 alarm_type：
--   1 = 温度
--   2 = 湿度
--   3 = 光照
--
-- 告警等级 alarm_level：
--   1 = 一般告警
--   2 = 严重告警
-- （不再包含“紧急告警”）
-- =========================================
CREATE TABLE IF NOT EXISTS t_alarm (
    id            INTEGER PRIMARY KEY AUTOINCREMENT,
    sensor_id     INTEGER,                       -- 关联的传感器数据记录
    device_id     INTEGER,                       -- 关联设备（方便按设备统计）
    alarm_type    INTEGER NOT NULL CHECK (alarm_type IN (1, 2, 3)),
    alarm_level   INTEGER NOT NULL CHECK (alarm_level IN (1, 2)),
    value         REAL    NOT NULL,              -- 实际值
    threshold     REAL    NOT NULL,              -- 告警阈值
    alarm_time    TEXT    NOT NULL,              -- 告警时间
    message       TEXT,                          -- 告警描述信息
    create_time   TEXT    NOT NULL DEFAULT (datetime('now', 'localtime')),

    FOREIGN KEY (sensor_id) REFERENCES t_sensor_data(id) ON DELETE SET NULL,
    FOREIGN KEY (device_id) REFERENCES t_device(id) ON DELETE SET NULL
);

CREATE INDEX IF NOT EXISTS idx_alarm_time ON t_alarm(alarm_time);
CREATE INDEX IF NOT EXISTS idx_alarm_type_level ON t_alarm(alarm_type, alarm_level);
CREATE INDEX IF NOT EXISTS idx_alarm_device_time ON t_alarm(device_id, alarm_time);
