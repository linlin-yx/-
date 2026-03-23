#include "controller/sensorcontroller.h"

#include "utils/configmanager.h"

SensorController& SensorController::instance()
{
    static SensorController inst;
    return inst;
}

SensorController::SensorController(QObject *parent)
    : QObject(parent)
{
    m_sampleTimer = new QTimer(this);
    m_sampleTimer->setSingleShot(false);
    connect(m_sampleTimer, &QTimer::timeout,
            this, &SensorController::onSampleTimerTimeout);
    m_sampleIndex = 0;
    m_sensorDataDao = new SensorDataDao();
    m_alarmDao      = new AlarmDao();
}

SensorController::~SensorController()
{
    stop();
}

void SensorController::start()
{
    if (m_started) {
        // 已经启动过，直接重新加载配置即可
        reloadFromConfig();
        return;
    }

    m_started = true;
    reloadFromConfig();
}

void SensorController::stop()
{
    m_sampleTimer->stop();
    qDebug()<<"closeSerial success";
    closeSerial();
    m_started = false;
}

bool SensorController::isSerialOpen() const
{
    return m_serial && m_serial->isOpen();
}

void SensorController::reloadFromConfig()
{
    // 每次重新加载配置都先关一次串口
    closeSerial();

    // 这里直接按项目说明从 bin/config.ini 读取配置
    SettingsEntity s = ConfigManager::instance().settings();
    m_useSerialPort   = s.useSerialPort;
    m_serialPortName  = s.serialPortName;

    int intervalSec = s.sensorIntervalSec;


    if (intervalSec <= 0) {
        intervalSec = 1;
    }
    m_sampleIntervalMs = intervalSec * 1000;

//    Q_UNUSED(intervalSec);
   // 无论是否使用串口，都可以先从 DB 初始化今天的最高/最低温
    reloadTodayTempStatFromDb();

    if (!m_useSerialPort) {
        m_sampleTimer->stop();
        emit serialStatusChanged(tr("当前配置为模拟传感器数据，未打开串口"), true);
        return;
    }

    openSerialFromConfig();
    m_sampleTimer->setInterval(m_sampleIntervalMs);

    m_sampleTimer->start();
}

void SensorController::openSerialFromConfig()
{
    if (m_serialPortName.trimmed().isEmpty()) {
        emit serialStatusChanged(tr("config.ini 中未配置有效串口号 (Sensor/SerialPortName)"), false);
        return;
    }

    if (!m_serial) {
        m_serial = new QSerialPort(this);
        connect(m_serial, &QSerialPort::readyRead,
                this, &SensorController::onSerialReadyRead);
    }

    if (m_serial->isOpen()) {
        m_serial->close();
    }

    m_serial->setPortName(m_serialPortName);
    m_serial->setBaudRate(115200);
    m_serial->setDataBits(QSerialPort::Data8);
    m_serial->setParity(QSerialPort::NoParity);
    m_serial->setStopBits(QSerialPort::OneStop);
    m_serial->setFlowControl(QSerialPort::NoFlowControl);

    if (!m_serial->open(QIODevice::ReadWrite)) {
        emit serialStatusChanged(
            tr("打开串口失败 [%1]: %2")
                .arg(m_serialPortName, m_serial->errorString()),
            false);
        return;
    }
    emit serialStatusChanged(tr("串口已打开：%1").arg(m_serialPortName), true);
}

void SensorController::closeSerial()
{
    if (m_serial && m_serial->isOpen()) {
        m_serial->close();
        emit serialStatusChanged(tr("串口已关闭"), true);
    }
}

// 串口 readyRead 槽：按行缓存解析
void SensorController::onSerialReadyRead()
{
    if (!m_serial)
        return;

    m_rxBuffer.append(m_serial->readAll());

    int newlineIndex = m_rxBuffer.indexOf('\n');
    while (newlineIndex != -1) {
        QByteArray oneLine = m_rxBuffer.left(newlineIndex + 1);
        m_rxBuffer.remove(0, newlineIndex + 1);

        oneLine = oneLine.trimmed();
        if (!oneLine.isEmpty()) {
            parseOneLine(oneLine);
        }

        newlineIndex = m_rxBuffer.indexOf('\n');
    }
}
void SensorController::parseOneLine(const QByteArray &lineBytes)
{
    const QString line = QString::fromLatin1(lineBytes).trimmed();
    const QStringList parts = line.split(',', QString::SkipEmptyParts);

    if (parts.size() < 3) {
        // 可能是控制应答之类的信息
        qDebug() << "[Sensor] 非标准数据行或控制应答:" << line;
        return;
    }

    bool okTemp  = false;
    bool okHumi  = false;
    bool okLight = false;

    float light = parts.at(0).toFloat(&okLight);  // 光照
    float humi  = parts.at(1).toFloat(&okHumi);   // 湿度
    float temp  = parts.at(2).toFloat(&okTemp);   // 温度

    // 再打印解析后的数值
    qDebug().nospace()
            << "[Sensor] parsed values: "
            << "light=" << (okLight ? QString::number(light, 'f', 2) : "NaN")
            << ", humi=" << (okHumi  ? QString::number(humi,  'f', 2) : "NaN")
            << ", temp=" << (okTemp  ? QString::number(temp,  'f', 2) : "NaN");

    if (okTemp)  m_currTemp  = temp;
    if (okHumi)  m_currHumi  = humi;
    if (okLight) m_currLight = light;

    checkAlarmForCurrentValues();
    if(m_sampleIndex==0)
    {
        emit envDataUpdated(m_currTemp,
                            m_currHumi,
                            m_currLight,
                            m_sampleIndex);
        m_sampleIndex++;
    }



}

// ===== 控制灯 / 风机 =====

void SensorController::setLedOn(bool on)
{
    if (!m_serial || !m_serial->isOpen()) {
        emit serialStatusChanged(tr("请先检查串口配置并确保已成功打开"), false);
        return;
    }

    const QByteArray cmd = on ? QByteArray("LED=1\r\n")
                              : QByteArray("LED=0\r\n");
    m_serial->write(cmd);

    m_ledOn = on;
    emit ledStateChanged(on);
}

void SensorController::setFanOn(bool on)
{
    if (!m_serial || !m_serial->isOpen()) {
        emit serialStatusChanged(tr("请先检查串口配置并确保已成功打开"), false);
        return;
    }

    const QByteArray cmd = on ? QByteArray("FAN=1\r\n")
                              : QByteArray("FAN=0\r\n");
    m_serial->write(cmd);

    m_fanOn = on;
    emit fanStateChanged(on);
}

bool SensorController::ledOn() const  { return m_ledOn; }

bool SensorController::fanOn() const  { return m_fanOn; }

float SensorController::currentTemperature() const { return m_currTemp; }

float SensorController::currentHumidity() const { return m_currHumi; }

float SensorController::currentIllumination() const { return m_currLight; }


void SensorController::onSampleTimerTimeout()
{
    // 如果还没收到任何有效数据，就不采样
    if (std::isnan(m_currTemp) &&
        std::isnan(m_currHumi) &&
        std::isnan(m_currLight))
    {
        qDebug() << "[Sensor] 采样定时器触发，但尚无有效数据";
        return;
    }

    qDebug().nospace()
            <<"m_sampleIndex="<<m_sampleIndex
            << "[Sensor] SAMPLE #" << m_sampleIndex
            << " temp=" << (std::isnan(m_currTemp)  ? QString("NaN") : QString::number(m_currTemp,  'f', 2))
            << " humi=" << (std::isnan(m_currHumi)  ? QString("NaN") : QString::number(m_currHumi,  'f', 2))
            << " light="<< (std::isnan(m_currLight) ? QString("NaN") : QString::number(m_currLight, 'f', 2));

    ++m_sampleIndex;
    // 真正“采集一次”的时刻：温度, 湿度, 光照
    emit envDataUpdated(m_currTemp,
                        m_currHumi,
                        m_currLight,
                        m_sampleIndex);

    SensorDataEntity entity = buildCurrentEntityForInsert();
    emit sensorDataSampled(entity);


    if (!m_sensorDataDao) {
            return;
        }

    // 全部 NaN 就没必要写库了
    if (std::isnan(m_currTemp) &&
        std::isnan(m_currHumi) &&
        std::isnan(m_currLight)) {
        return;
    }

    SensorDataEntity en = buildCurrentEntityForInsert();

    QString err;
    if (!m_sensorDataDao->insert(en, &err)) {
        qDebug() << "[SensorController] 写入 t_sensor_data 失败:" << err;
    }


    if (!std::isnan(m_currTemp)) {
        QDate today = QDate::currentDate();
        if (!m_todayDate.isValid() || m_todayDate != today) {
            // 跨天了，从今天第一条开始
            m_todayDate    = today;
            m_todayMinTemp = m_currTemp;
            m_todayMaxTemp = m_currTemp;
        } else {
            if (std::isnan(m_todayMinTemp) || m_currTemp < m_todayMinTemp)
                m_todayMinTemp = m_currTemp;
            if (std::isnan(m_todayMaxTemp) || m_currTemp > m_todayMaxTemp)
                m_todayMaxTemp = m_currTemp;
        }

        emit todayTempStatChanged(m_todayMinTemp, m_todayMaxTemp);
    }

}

SensorDataEntity SensorController::buildCurrentEntityForInsert() const
{
    SensorDataEntity e;

    // id 由数据库自增，这里给个无效值占位
    e.setId(-1);

    // 如果暂时没有多设备，可以先写 0，后续从 Settings or Config 里扩展
    e.setDeviceId(0);

    e.setTemperature(static_cast<double>(m_currTemp));
    e.setHumidity(static_cast<double>(m_currHumi));
    e.setIllumination(static_cast<double>(m_currLight));

    e.setCollectedAt(QDateTime::currentDateTime());
    e.setCreateTime(QDateTime::currentDateTime());

    return e;
}

void SensorController::reloadTodayTempStatFromDb()
{
    if (!m_sensorDataDao)
        return;

    double minT = std::numeric_limits<double>::quiet_NaN();
    double maxT = std::numeric_limits<double>::quiet_NaN();
    QString err;
    if (!m_sensorDataDao->queryTodayMinMax(minT, maxT, &err)) {
        qDebug() << "[SensorController] queryTodayMinMax failed:" << err;
    }

    m_todayDate    = QDate::currentDate();
    m_todayMinTemp = minT;
    m_todayMaxTemp = maxT;

    emit todayTempStatChanged(m_todayMinTemp, m_todayMaxTemp);
}


bool SensorController::queryLastNDaysTempStats(int days,
                                               QList<DailyTempStat> &outStats,
                                               QString *outError)
{
    if (!m_sensorDataDao) {
        if (outError) *outError = QStringLiteral("sensorDataDao is null");
        return false;
    }
    return m_sensorDataDao->queryLastNDaysMinMax(days, outStats, outError);
}


void SensorController::checkAlarmForCurrentValues()
{
    // 每次调用算一次“采样点”，一秒一次的话，就相当于 1 tick = 1 秒
    ++m_alarmTick;

    // 没有有效数据就不用判
    if (std::isnan(m_currTemp) &&
        std::isnan(m_currHumi) &&
        std::isnan(m_currLight)) {
        return;
    }

    SettingsEntity s = ConfigManager::instance().settings();

    // 小工具：判断某种告警是否在抑制期内
    auto shouldRaise = [this](int alarmType, int alarmLevel) -> bool {
        const QString key = QStringLiteral("%1_%2")
                                .arg(alarmType)
                                .arg(alarmLevel);
        const int lastTick = m_lastAlarmTickMap.value(key, -1000000);
        // 当前检查次数与上次触发间隔 < 10，就不再触发
        if (m_alarmTick - lastTick < 10) {
            return false;
        }
        // 记录本次触发时刻
        m_lastAlarmTickMap.insert(key, m_alarmTick);
        return true;
    };

    // 1) 温度告警（alarm_type = 1）
    if (!std::isnan(m_currTemp)) {
        double temp = m_currTemp;
        if (s.tempLevel2 > 0 && temp >= s.tempLevel2) {
            // 严重告警（2 级），10 次内只触发一次
            if (shouldRaise(/*type*/1, /*level*/2)) {
                raiseOneAlarm(1, 2, temp, s.tempLevel2);
            }
        } else if (s.tempLevel1 > 0 && temp >= s.tempLevel1) {
            // 一般告警（1 级），10 次内只触发一次
            if (shouldRaise(1, 1)) {
                raiseOneAlarm(1, 1, temp, s.tempLevel1);
            }
        }
    }

    // 2) 湿度告警（alarm_type = 2）
    if (!std::isnan(m_currHumi)) {
        double humi = m_currHumi;
        if (s.humidityLevel2 > 0 && humi >= s.humidityLevel2) {
            if (shouldRaise(2, 2)) {
                raiseOneAlarm(2, 2, humi, s.humidityLevel2);
            }
        } else if (s.humidityLevel1 > 0 && humi >= s.humidityLevel1) {
            if (shouldRaise(2, 1)) {
                raiseOneAlarm(2, 1, humi, s.humidityLevel1);
            }
        }
    }

    // 3) 光照告警（alarm_type = 3）
    if (!std::isnan(m_currLight)) {
        double light = m_currLight;
        if (s.lightLevel2 > 0 && light <= s.lightLevel2) {
            if (shouldRaise(3, 2)) {
                raiseOneAlarm(3, 2, light, s.lightLevel2);
            }
        } else if ( light >= s.lightLevel2  && light <= s.lightLevel1) {
            if (shouldRaise(3, 1)) {
                raiseOneAlarm(3, 1, light, s.lightLevel1);
            }
        }
    }
}


void SensorController::raiseOneAlarm(int alarmType,
                                     int alarmLevel,
                                     double value,
                                     double threshold)
{
    if (!m_alarmDao) return;

    // 1) 先插入一条传感器数据
    if (m_sensorDataDao) {
        SensorDataEntity sd = buildCurrentEntityForInsert();
        QString err;
        if (!m_sensorDataDao->insert(sd, &err)) {
            qDebug() << "[SensorController] insert sensor_data for alarm failed:" << err;
        }
    }

    // 2) 组织告警实体并写入 t_alarm
    QDateTime now = QDateTime::currentDateTime();

    AlarmEntity ae;
    ae.setSensorId(0);          // 当前先不关联具体 sensor_data 行
    ae.setDeviceId(0);          // 后续你可以根据实际设备 id 来设
    ae.setAlarmType(alarmType);
    ae.setAlarmLevel(alarmLevel);
    ae.setValue(value);
    ae.setThreshold(threshold);
    ae.setAlarmTime(now);
    ae.setCreateTime(now);

    QString typeText;
    if (alarmType == 1) typeText = tr("温度");
    else if (alarmType == 2) typeText = tr("湿度");
    else if (alarmType == 3) typeText = tr("光照");
    else typeText = tr("未知");

    QString levelText = (alarmLevel == 2)
            ? tr("严重告警")
            : tr("一般告警");

    QString msg = tr("%1%2：当前值 %3，阈值 %4")
            .arg(typeText)
            .arg(levelText)
            .arg(QString::number(value, 'f', 2))
            .arg(QString::number(threshold, 'f', 2));

    ae.setMessage(msg);

    QString err;
    if (!m_alarmDao->insert(ae, &err)) {
        qDebug() << "[SensorController] insert alarm failed:" << err;
    }

    // 3) 通知 UI：右侧告警列表刷新、弹窗
    QString timeText = now.toString("yyyy-MM-dd HH:mm:ss");
    emit alarmRaised(alarmType, alarmLevel, timeText, msg);
}



bool SensorController::queryLatestAlarms(int limit,
                                         QList<AlarmEntity> &outList,
                                         QString *outError)
{
    if (!m_alarmDao) {
        if (outError) *outError = QStringLiteral("alarmDao is null");
        return false;
    }
    return m_alarmDao->listLatest(limit, outList, outError);
}


bool SensorController::queryAlarmPieStats(QMap<int,int> &typeCounts,
                                          QMap<int,int> &levelCounts,
                                          QString *outError)
{
    if (!m_alarmDao) {
        if (outError) *outError = QStringLiteral("alarmDao is null");
        return false;
    }

    QString err1, err2;
    if (!m_alarmDao->queryTypeStats(typeCounts, &err1)) {
        if (outError) *outError = err1;
        return false;
    }
    if (!m_alarmDao->queryLevelStats(levelCounts, &err2)) {
        if (outError) *outError = err2;
        return false;
    }

    return true;
}

