#include "controller/settingscontroller.h"
#include "utils/configmanager.h"

#include <QDir>
#include <QDebug>

SettingsController::SettingsController(QObject *parent)
    : QObject(parent)
{
}

SettingsController& SettingsController::instance()
{
    static SettingsController inst;
    return inst;
}

SettingsEntity SettingsController::loadSettings()
{
    ConfigManager &cfg = ConfigManager::instance();

    // 尝试从 ini 加载
    cfg.load();

    SettingsEntity entity = cfg.settings();

    // 如果未加载成功，可以在这里根据需要调整默认值
    return entity;
}

bool SettingsController::isConfigLoaded() const
{
    return ConfigManager::instance().isLoaded();
}

bool SettingsController::isFirstRun() const
{
    return ConfigManager::instance().isFirstRun();
}


bool SettingsController::isConfigured() const
{
    return ConfigManager::instance().isConfigured();
}

void SettingsController::handleSaveRequested(const SettingsEntity &settings)
{
    // 1. 基础检查：视频目录
    if (settings.videoStoragePath.trimmed().isEmpty()) {
        emit settingsSaveFailed(QStringLiteral("视频存储路径不能为空"));
        return;
    }

    QDir dir(settings.videoStoragePath);
    if (!dir.exists()) {
        emit settingsSaveFailed(QStringLiteral("视频存储路径不存在，请先创建该目录"));
        return;
    }

    // 2. 串口相关
    if (settings.useSerialPort && settings.serialPortName.trimmed().isEmpty()) {
        emit settingsSaveFailed(QStringLiteral("已选择串口采集，请选择串口号"));
        return;
    }

    // 3. 传感器采集间隔 > 0
    if (settings.sensorIntervalSec <= 0) {
        emit settingsSaveFailed(QStringLiteral("传感器采集间隔必须为正整数"));
        return;
    }

    // 4. 阈值非负 & 一般 < 严重 （这里按常规逻辑：严重阈值更“高”）
    auto checkThresholdPair = [&](int level1, int level2,
                                  const QString &name) -> bool {
        if (level1 < 0 || level2 < 0) {
            emit settingsSaveFailed(
                        QStringLiteral("%1阈值不能为负数").arg(name));
            return false;
        }
        if (level1 >= level2) {
            emit settingsSaveFailed(
                        QStringLiteral("%1一般告警阈值必须小于严重告警阈值,光照相反").arg(name));
            return false;
        }
        return true;
    };

    if (!checkThresholdPair(settings.tempLevel1, settings.tempLevel2,
                            QStringLiteral("温度"))) {
        return;
    }

    if (!checkThresholdPair(settings.humidityLevel1, settings.humidityLevel2,
                            QStringLiteral("湿度"))) {
        return;
    }

    if (!checkThresholdPair(settings.lightLevel2, settings.lightLevel1,
                            QStringLiteral("光照"))) {
        return;
    }

    // 5. 视频采集间隔 > 0
    if (settings.captureIntervalSec <= 0) {
        emit settingsSaveFailed(QStringLiteral("视频采集间隔必须大于 0"));
        return;
    }

    // 通过校验，写回 ini
    ConfigManager::instance().applySettings(settings);

    qDebug() << "[SettingsController] settings saved to"
             << ConfigManager::instance().iniPath();

    emit settingsSaved();
}

