#ifndef SENSORCONTROLLER_H
#define SENSORCONTROLLER_H

#include <QObject>
#include <QByteArray>
#include <QString>
#include <QTimer>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QSettings>
#include <QCoreApplication>
#include <QDebug>
#include <cmath>
#include <limits>
#include <QHash>
#include <QThread>

#include "model/entity/settingsentity.h"
#include "model/entity/sensordataentity.h"
#include "model/dao/sensordatadao.h"
#include "model/dao/alarmdao.h"

/**
 * @brief SensorController 传感器控制器（单例）
 *
 * 负责：
 * - 按 config.ini 配置打开/关闭串口，采集温度/湿度/光照数据
 * - 定时采样，将数据写入 t_sensor_data 数据表
 * - 根据设置阈值进行告警判定，写入 t_alarm，并向 UI 发出 alarmRaised 信号
 * - 统计每日最高/最低温，用于左侧柱状图显示
 * - 控制灯光/风机（通过串口发送控制命令）
 */

class SensorController : public QObject
{
    Q_OBJECT
public:
    // 单例
    static SensorController& instance();

    /**
    * @brief start 启动传感器控制逻辑
    *
    * 从 config.ini 读取配置：
    * - 是否使用串口
    * - 串口号
    * - 采样间隔
    *
    * 并按配置打开串口、启动采样定时器。
    */
    void start();

    /**
     * @brief stop 停止传感器控制：关闭定时器和串口
     */
    void stop();

    /**
     * @brief reloadFromConfig 重新从 config.ini 加载配置并按配置重开串口
     *
     * 一般在设置窗口保存后调用，使新配置生效。
     */
    void reloadFromConfig();

    // 控制灯 / 风机
    void setLedOn(bool on);
    void setFanOn(bool on);

    bool ledOn() const;
    bool fanOn() const;

    // 当前环境值
    float currentTemperature()  const;
    float currentHumidity()     const;
    float currentIllumination() const;

    bool isSerialOpen() const;
    /**
     * @brief queryLastNDaysTempStats 查询最近 N 天（含今天）的每日最高/最低温
     * @param days 输入：天数（<=0 时默认 7 天）
     * @param outStats 输出：每日统计结果列表
     * @param outError 输出：失败时返回错误信息（可为空）
     * @return true=成功, false=失败
     */
    bool queryLastNDaysTempStats(int days,
                                     QList<DailyTempStat> &outStats,
                                     QString *outError = nullptr);
    /**
    * @brief queryLatestAlarms 查询最近若干条告警记录
    * @param limit 输入：最多返回的记录数
    * @param outList 输出：告警实体列表
    * @param outError 输出：错误信息（可为空）
    * @return true=成功, false=失败
    */
    bool queryLatestAlarms(int limit,
                               QList<AlarmEntity> &outList,
                               QString *outError = nullptr);

    /**
     * @brief queryAlarmPieStats 查询告警类型/等级统计（用于饼状图）
     * @param typeCounts 输出：按 alarm_type 分组计数
     * @param levelCounts 输出：按 alarm_level 分组计数
     * @param outError 输出：错误信息（可为空）
     * @return true=成功, false=失败
     */
    bool queryAlarmPieStats(QMap<int,int> &typeCounts,
                            QMap<int,int> &levelCounts,
                            QString *outError = nullptr);

signals:
    /**
     * @brief envDataUpdated 实时环境数据更新信号
     * @param temperature 输入：最新温度
     * @param humidity 输入：最新湿度
     * @param illumination 输入：最新光照
     * @param sampleIndex 输入：采样序号
     */
    void envDataUpdated(float temperature,
                        float humidity,
                        float illumination,
                        int   sampleIndex);

    /**
     * @brief serialStatusChanged 串口状态变化信号
     * @param message 输入：提示信息
     * @param ok 输入：true=成功状态，false=错误状态
     */
    void serialStatusChanged(const QString &message, bool ok);

    // 灯 / 风机状态变化
    void ledStateChanged(bool on);
    void fanStateChanged(bool on);
    /**
     * @brief sensorDataSampled 一次有效采样完成后发出的数据实体信号
     * @param entity 输出：封装好的传感器数据实体
     */
    void sensorDataSampled(const SensorDataEntity &entity);

    /**
     * @brief todayTempStatChanged 今日最高/最低温变化
     * @param minTemp 输入：今日最低温
     * @param maxTemp 输入：今日最高温
     */
    void todayTempStatChanged(double minTemp, double maxTemp);

    /**
     * @brief alarmRaised 告警触发信号，供右侧告警面板使用
     * @param alarmType 输入：告警类型（1=温度，2=湿度，3=光照，等等）
     * @param alarmLevel 输入：告警等级（1=一般，2=严重）
     * @param alarmTimeText 输入：告警时间字符串
     * @param message 输入：告警消息文本
     */
    void alarmRaised(int alarmType,
                     int alarmLevel,
                     QString alarmTimeText,
                     QString message);



private slots:
    /**
     * @brief onSerialReadyRead 串口 readyRead 槽函数，按行缓存并解析数据
     */
    void onSerialReadyRead();
    /**
     * @brief onSampleTimerTimeout 采样定时器超时槽函数，定期发出 envDataUpdated 并写入数据库
     */
    void onSampleTimerTimeout();

private:
    explicit SensorController(QObject *parent = nullptr);
    ~SensorController() override;

    Q_DISABLE_COPY(SensorController)

    void openSerialFromConfig();
    void closeSerial();

    /**
     * @brief parseOneLine 解析一行串口数据，更新当前温湿度光照值并做告警判定
     * @param line 输入：一行原始字节数据
     */
    void parseOneLine(const QByteArray &line);

    /**
     * @brief buildCurrentEntityForInsert 构造当前数据对应的 sensor_data 实体
     * @return 输出：封装好的 SensorDataEntity（用于写入 DB）
     */
    SensorDataEntity buildCurrentEntityForInsert() const;

    void reloadTodayTempStatFromDb();

    // 告警判定
    /**
    * @brief checkAlarmForCurrentValues 根据当前值和阈值进行告警判定（带去抖）
    */
    void checkAlarmForCurrentValues();
    /**
     * @brief raiseOneAlarm 生成并写入一条告警记录并发出 alarmRaised 信号
     * @param alarmType 输入：告警类型
     * @param alarmLevel 输入：告警等级
     * @param value 输入：当前值
     * @param threshold 输入：对应的阈值
     */
    void raiseOneAlarm(int alarmType,
                       int alarmLevel,
                       double value,
                       double threshold);
private:
    QSerialPort *m_serial       = nullptr;// 串口对象
    QByteArray   m_rxBuffer;    // 串口接收缓冲区（按行解析）

    QTimer      *m_sampleTimer  = nullptr;
    int          m_sampleIntervalMs = 0;// 采样周期（毫秒）

    int   m_sampleIndex         = 0;
    float m_currTemp            = std::numeric_limits<float>::quiet_NaN();
    float m_currHumi            = std::numeric_limits<float>::quiet_NaN();
    float m_currLight           = std::numeric_limits<float>::quiet_NaN();

    QDate  m_todayDate;
    double m_todayMinTemp = std::numeric_limits<double>::quiet_NaN();
    double m_todayMaxTemp = std::numeric_limits<double>::quiet_NaN();

    bool  m_ledOn               = false;
    bool  m_fanOn               = false;

    bool    m_useSerialPort     = true;
    QString m_serialPortName;
    bool    m_started           = false;

    SensorDataDao *m_sensorDataDao = nullptr;
    AlarmDao      *m_alarmDao      = nullptr;

    // ===== 告警去抖相关 =====
    int m_alarmTick = 0;                     // 告警检查计数（每次 checkAlarmForCurrentValues 调用 +1）
    QHash<QString, int> m_lastAlarmTickMap;  // key = "type_level" 上一次触发的 tick

};

#endif // SENSORCONTROLLER_H
