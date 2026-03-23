#ifndef SETTINGSCONTROLLER_H
#define SETTINGSCONTROLLER_H

#include <QObject>
#include "model/entity/settingsentity.h"

class SettingsController : public QObject
{
    Q_OBJECT
public:
    static SettingsController& instance();

    SettingsController(const SettingsController&) = delete;
    SettingsController& operator=(const SettingsController&) = delete;

    // 尝试从 ini 加载配置，如果失败则返回默认配置
    SettingsEntity loadSettings();


    // 直接代理 ConfigManager 的状态判断
    bool isConfigLoaded() const;

    bool isFirstRun() const;

    bool isConfigured() const;

signals:
    void settingsSaved();
    void settingsSaveFailed(const QString &message);

public slots:
    void handleSaveRequested(const SettingsEntity &settings);

private:
    explicit SettingsController(QObject *parent = nullptr);
};

#endif // SETTINGSCONTROLLER_H
