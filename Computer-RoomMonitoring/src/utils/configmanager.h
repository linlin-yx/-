#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <QObject>
#include <QString>
#include "model/entity/settingsentity.h"
/**
 * @brief ConfigManager 封装对 config.ini 的读取与写入
 *
 * 负责：
 * - 计算 ini 路径（bin 目录下的 config.ini）
 * - 将 ini 文件内容映射到 SettingsEntity 结构体
 * - 维护“是否已加载 / 是否配置完成 / 是否第一次运行”等状态
 */
class ConfigManager : public QObject
{
    Q_OBJECT
public:
    /**
     * @brief instance 获取单例对象
     * @return 输出：ConfigManager 全局唯一实例引用
     */
    static ConfigManager& instance();

    /**
     * @brief load 从 bin/config.ini 读取配置，并更新内部 SettingsEntity
     * @return 输出：true 表示文件存在且解析成功，false 表示未加载成功
     */
    bool load();

    /**
    * @brief isLoaded 是否成功从 ini 读取（文件存在并已解析）
    * @return 输出：true = 已加载，false = 未加载
    */
    bool isLoaded() const;

    // 是否已经配置完成（关键字段有效，比如路径存在）
    bool isConfigured() const;

    /**
     * @brief settings 获取当前内存中的配置实体
     * @return 输出：SettingsEntity 当前配置副本
     */
    const SettingsEntity& settings() const;

    // 应用新的设置并写回 ini 文件
    void applySettings(const SettingsEntity &settings);

    // 新增：是否第一次运行
    bool isFirstRun() const;


    QString iniPath() const;

private:
    explicit ConfigManager(QObject *parent = nullptr);

    /**
     * @brief updateConfiguredFlag 根据当前 m_settings 计算 m_configured 标志
     */
    void updateConfiguredFlag();

private:
    SettingsEntity m_settings;
    bool   m_loaded     = false; // 是否已经成功从 ini 加载
    bool   m_configured = false; // 配置是否合法可用
    bool   m_firstRun   = true; // 是否第一次运行（来自 ini）

    QString m_appDir;   // bin 目录
    QString m_iniPath;  // bin/config.ini
};

#endif // CONFIGMANAGER_H
