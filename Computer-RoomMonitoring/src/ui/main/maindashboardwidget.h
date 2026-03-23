#ifndef MAINDASHBOARDWIDGET_H
#define MAINDASHBOARDWIDGET_H

#include <QWidget>
#include <QTimer>
#include <QProcess>
#include <QCoreApplication>
#include "leftenvpanel.h"
#include "centervideopanel.h"
#include "rightalarmpanel.h"
#include "src/controller/settingscontroller.h"
#include "ui/settingsdialog.h"
#include "QDebug"
#include "controller/authcontroller.h"
#include "ui/auth/loginwidget.h"
#include "ui/auth/registerwidget.h"
#include "controller/videocontroller.h"
#include "ui/video/playbackwindow.h"

/**
 * @brief MainDashboardWidget 系统主界面
 *
 * 左：环境监测面板（传感器+图表）
 * 中：视频监控面板（多通道实时预览）
 * 右：告警信息与统计面板
 *
 * 同时负责：
 * - 响应中心面板的“系统设置”/“视频列表”请求
 * - 弹出设置对话框并在需要时自动重启程序
 * - 登录/注册流程控制、打开回放窗口等
 */

class MainDashboardWidget : public QWidget
{
    Q_OBJECT
public:
    explicit MainDashboardWidget(QWidget *parent = nullptr);
private:
    void initUi();
    void initLayout();
    void applyStyle();
    void initConnect();

private slots:
    /**
     * @brief onSettingsRequested 处理中心面板发出的“打开设置”请求
     *
     * 逻辑：
     * - 从 SettingsController 读取当前配置
     * - 弹出 SettingsDialog 供用户修改
     * - 保存成功后，如摄像头配置有变化 → 提示并延时重启程序
     * - 否则配置即时生效（例如串口相关），无需重启
     */
    void onSettingsRequested();

    /**
     * @brief onVideoListRequested 中心面板点击“视频列表”时触发
     *
     * 逻辑：
     * - 检查登录状态，未登录则引导用户登录/注册
     * - 登录成功后打开 PlaybackWindow 回放窗口，隐藏主界面
     */
    void onVideoListRequested();

    /**
     * @brief onPlaybackBackToMain 处理回放窗口“返回主界面”信号
     */
    void onPlaybackBackToMain();

    /**
     * @brief onPlaybackLogout 处理回放窗口“注销登录”信号
     *        清除登录状态并回到主界面
     */
    void onPlaybackLogout();
protected:
    /**
     * @brief closeEvent 窗口关闭事件
     * @param event 输入：事件对象
     *
     * 当前实现中直接 accept 事件，摄像头/传感器线程在别处统一管理。
     */
    void closeEvent(QCloseEvent *event);

private:
    LeftEnvPanel     *m_leftPanel   = nullptr;// 左侧环境监测面板
    CenterVideoPanel *m_centerPanel = nullptr;// 中间视频监控面板
    RightAlarmPanel  *m_rightPanel  = nullptr;// 右侧告警面板

    PlaybackWindow *m_playbackWindow = nullptr;

};



#endif // MAINDASHBOARDWIDGET_H
