#include "utils/configmanager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSettings>

ConfigManager::ConfigManager(QObject *parent)
    : QObject(parent)
{
    m_appDir = QCoreApplication::applicationDirPath();    // bin 目录
    m_iniPath = m_appDir + "/config.ini";

    // 给一个默认配置，防止没读到 ini 时无值
    m_settings = SettingsEntity();
    m_settings.videoStoragePath = m_appDir + "/videos";
}

ConfigManager& ConfigManager::instance()
{
    static ConfigManager inst;
    return inst;
}

bool ConfigManager::load()
{
    QFileInfo fi(m_iniPath);
    if (!fi.exists()) {
        // ini 不存在：认为未加载成功 & 未配置
        m_loaded = false;
        m_configured = false;
        return false;
    }

    QSettings settings(m_iniPath, QSettings::IniFormat);
#if QT_VERSION >= QT_VERSION_CHECK(5, 0, 0)
    settings.setIniCodec("UTF-8");
#endif

    m_firstRun = settings.value("App/FirstRun", true).toBool();

    // Video
    m_settings.videoStoragePath = settings.value("Video/StoragePath",
                                                 m_settings.videoStoragePath).toString();
    m_settings.captureIntervalSec = settings.value("Video/CaptureIntervalSec",
                                                   m_settings.captureIntervalSec).toInt();
    m_settings.mainCameraIndex    = settings.value("Video/MainCameraIndex",
                                                   m_settings.mainCameraIndex).toInt();

    // 多摄像头列表，格式如 "0,1,2"
    QString camListStr = settings.value("Video/SelectedCameraIndexes", "").toString();
    m_settings.selectedCameraIndexes.clear();
    if (!camListStr.trimmed().isEmpty()) {
        const QStringList parts = camListStr.split(',', QString::SkipEmptyParts);
        for (const QString &p : parts) {
            bool ok = false;
            int idx = p.trimmed().toInt(&ok);
            if (ok && idx >= 0) {
                m_settings.selectedCameraIndexes.push_back(idx);
            }
        }
    }

    // 如果列表为空，但 mainCameraIndex 合法，则兼容旧配置：把它塞进列表
    if (m_settings.selectedCameraIndexes.isEmpty() && m_settings.mainCameraIndex >= 0) {
        m_settings.selectedCameraIndexes.push_back(m_settings.mainCameraIndex);
    }

    // AlarmThreshold
    m_settings.tempLevel1      = settings.value("AlarmThreshold/TempLevel1",
                                                m_settings.tempLevel1).toInt();
    m_settings.tempLevel2      = settings.value("AlarmThreshold/TempLevel2",
                                                m_settings.tempLevel2).toInt();
    m_settings.humidityLevel1  = settings.value("AlarmThreshold/HumidityLevel1",
                                                m_settings.humidityLevel1).toInt();
    m_settings.humidityLevel2  = settings.value("AlarmThreshold/HumidityLevel2",
                                                m_settings.humidityLevel2).toInt();
    m_settings.lightLevel1     = settings.value("AlarmThreshold/LightLevel1",
                                                m_settings.lightLevel1).toInt();
    m_settings.lightLevel2     = settings.value("AlarmThreshold/LightLevel2",
                                                m_settings.lightLevel2).toInt();

    // Sensor
    m_settings.useSerialPort     = settings.value("Sensor/UseSerialPort",
                                                  m_settings.useSerialPort).toBool();
    m_settings.serialPortName    = settings.value("Sensor/SerialPortName",
                                                  m_settings.serialPortName).toString();
    m_settings.sensorIntervalSec = settings.value("Sensor/SensorIntervalSec",
                                                  m_settings.sensorIntervalSec).toInt();

    m_loaded = true;
    updateConfiguredFlag();
    return true;
}

bool ConfigManager::isLoaded() const { return m_loaded; }

bool ConfigManager::isConfigured() const { return m_configured; }

const SettingsEntity &ConfigManager::settings() const { return m_settings; }

void ConfigManager::applySettings(const SettingsEntity &settingsEntity)
{
    m_settings = settingsEntity;

    // 计算 mainCameraIndex（兼容旧版本）：取多选列表中的第一个
    if (!m_settings.selectedCameraIndexes.isEmpty()) {
        m_settings.mainCameraIndex = m_settings.selectedCameraIndexes.first();
    }
    QSettings settings(m_iniPath, QSettings::IniFormat);
#if QT_VERSION >= QT_VERSION_CHECK(5, 0, 0)
    settings.setIniCodec("UTF-8");
#endif

    // Video
    settings.setValue("Video/StoragePath", m_settings.videoStoragePath);
    settings.setValue("Video/CaptureIntervalSec", m_settings.captureIntervalSec);
    settings.setValue("Video/MainCameraIndex", m_settings.mainCameraIndex);

    QStringList camParts;
    for (int idx : m_settings.selectedCameraIndexes) {
        if (idx >= 0)
            camParts << QString::number(idx);
    }
    settings.setValue("Video/SelectedCameraIndexes", camParts.join(','));

    // AlarmThreshold
    settings.setValue("AlarmThreshold/TempLevel1", m_settings.tempLevel1);
    settings.setValue("AlarmThreshold/TempLevel2", m_settings.tempLevel2);
    settings.setValue("AlarmThreshold/HumidityLevel1", m_settings.humidityLevel1);
    settings.setValue("AlarmThreshold/HumidityLevel2", m_settings.humidityLevel2);
    settings.setValue("AlarmThreshold/LightLevel1", m_settings.lightLevel1);
    settings.setValue("AlarmThreshold/LightLevel2", m_settings.lightLevel2);

    // Sensor
    settings.setValue("Sensor/UseSerialPort", m_settings.useSerialPort);
    settings.setValue("Sensor/SerialPortName", m_settings.serialPortName);
    settings.setValue("Sensor/SensorIntervalSec", m_settings.sensorIntervalSec);

    settings.setValue("App/FirstRun", false);
    m_firstRun = false;


    settings.sync();

    m_loaded = true;
    updateConfiguredFlag();
}

bool ConfigManager::isFirstRun() const { return m_firstRun; }

QString ConfigManager::iniPath() const { return m_iniPath; }

void ConfigManager::updateConfiguredFlag()
{
    // 最基本判断：视频存储路径非空 & 目录存在
    if (m_settings.videoStoragePath.trimmed().isEmpty()) {
        m_configured = false;
        return;
    }

    QDir dir(m_settings.videoStoragePath);
    if (!dir.exists()) {
        m_configured = false;
        return;
    }

    // 你可以在这里加入更多合法性判断，例如阈值范围等
    m_configured = true;
}
