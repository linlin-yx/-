#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QSerialPortInfo>
#include <QCameraInfo>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QCheckBox>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QListWidget>

#include "model/entity/settingsentity.h"

/**
 * @brief SettingsDialog 系统设置界面，对应 config.ini 的编辑入口
 *
 * 负责：
 * - 视频存储路径选择
 * - 视频采集间隔配置
 * - 多摄像头选择
 * - 温湿度光照告警阈值配置
 * - 传感器串口配置
 */

class SettingsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SettingsDialog(QWidget *parent = nullptr);

    /**
       * @brief setSettings 使用当前配置填充界面控件
       * @param settings 输入：已有的设置实体（从 ConfigManager / SettingsController 获得）
       */
    void setSettings(const SettingsEntity &settings);

    // 弹出错误提示
    void showErrorMessage(const QString &message);


signals:
    // 用户点击“确定”，请求保存当前配置
    void saveRequested(const SettingsEntity &settings);

private slots:
    void onBrowsePathClicked();
    void onOkClicked();
    void onCancelClicked();

private:
    void initUi();
    void initConnections();
    void applyStyle();
    /**
     * @brief reloadSerialPorts 刷新串口列表（根据当前系统可用串口）
     */
    void reloadSerialPorts();
    /**
     * @brief reloadCameras 刷新摄像头列表
     */
    void reloadCameras();

private:
    QLineEdit   *m_storagePathEdit = nullptr;// 视频存储路径编辑框
    QPushButton *m_browseBtn       = nullptr;

    QComboBox   *m_intervalCombo   = nullptr;
    QListWidget *m_cameraListWidget= nullptr;

    QLineEdit   *m_tempLevel1Edit  = nullptr;
    QLineEdit   *m_tempLevel2Edit  = nullptr;
    QLineEdit   *m_humidityLevel1Edit = nullptr;
    QLineEdit   *m_humidityLevel2Edit = nullptr;
    QLineEdit   *m_lightLevel1Edit = nullptr;
    QLineEdit   *m_lightLevel2Edit = nullptr;

    QCheckBox   *m_useSerialPortCheck = nullptr; // 是否使用串口采集复选框
    QComboBox   *m_serialPortCombo     = nullptr; // 串口号列表
    QLineEdit   *m_sensorIntervalEdit = nullptr; // 传感器采集间隔

    QPushButton *m_okButton        = nullptr;
    QPushButton *m_cancelButton    = nullptr;
};

#endif // SETTINGSDIALOG_H
