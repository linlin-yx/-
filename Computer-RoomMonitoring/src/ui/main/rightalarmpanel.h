#ifndef RIGHTALARMPANEL_H
#define RIGHTALARMPANEL_H

#include <QWidget>
#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QDateTime>
#include <QDebug>
#include <QCameraInfo>
#include <QMessageBox>
#include <QTableWidget>
#include <QTimer>
#include <QStackedWidget>

#include "model/dao/devicedao.h"
#include "utils/configmanager.h"
#include "controller/sensorcontroller.h"
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QChart>

QT_CHARTS_USE_NAMESPACE

/**
 * @brief 右侧告警与设备管理面板（设备列表、告警列表、告警饼图）
 */

class RightAlarmPanel : public QWidget
{
    Q_OBJECT
public:
    explicit RightAlarmPanel(QWidget *parent = nullptr);

private slots:
    /**
     * @brief onDetectDevicesClicked 扫描设备按钮触发
     * 功能：清空当前设备表 → 扫描摄像头/串口设备 → 写入数据库 → 刷新 UI
     */
    void onDetectDevicesClicked();

    /**
    * @brief onAlarmRaised 处理来自 SensorController 的实时告警
    * @param alarmType 输入：告警类型（温度/湿度/光照）
    * @param alarmLevel 输入：告警等级（1 一般，2 严重）
    * @param timeText 输入：告警时间字符串
    * @param message 输入：告警提示文本
    *
    * 功能：刷新告警列表 + 饼图，并弹出提示框。
    */
    void onAlarmRaised(int alarmType,
                           int alarmLevel,
                           const QString &timeText,
                           const QString &message);
    /**
     * @brief onAlarmPageTimeout 告警自动翻页槽函数（每 5 秒切换一页）
     */
    void onAlarmPageTimeout();
    /**
     * @brief onPieToggleClicked 切换饼状图显示模式（按类型 / 按等级）
     */
    void onPieToggleClicked();
private:
    void initWin();
    void initUi();
    void initLayout();
    void initData();
    void initConnect();
    void applyStylesheet(const QString &qssName);
    /**
     * @brief reloadDeviceTable 从数据库重新加载设备列表并刷新 UI
     */
    void reloadDeviceTable();

    void reloadAlarmDataFromController();
    void updateAlarmPage();
    /**
    * @brief initPieCharts 初始化饼图控件（类型 + 等级）
    */
    void initPieCharts();
    void reloadPieChartsFromController();

private:
    QFrame *m_devicePanel    = nullptr;  // 设备列表
    QFrame *m_alarmListPanel = nullptr;  // 告警信息列表
    QFrame *m_piePanel       = nullptr;  // 报警统计饼图

    // 设备面板里的控件
    QTableWidget *m_deviceTable   = nullptr;
    QPushButton  *m_detectBtn    = nullptr;

    DeviceDao    m_deviceDao;
    // 告警列表控件 + 自动翻页
    QTableWidget *m_alarmTable     = nullptr;
    QTimer       *m_alarmPageTimer = nullptr;
    SensorController *m_sensorController =nullptr;

    // 缓存最近 N 条告警
    QList<AlarmEntity> m_alarmCache;
    int                m_alarmPageIndex = 0;

    // 饼图 1：按告警类型
    QChartView *m_typeChartView  = nullptr;
    QPieSeries *m_typePieSeries  = nullptr;

    // 饼图 2：按告警等级
    QChartView *m_levelChartView = nullptr;
    QPieSeries *m_levelPieSeries = nullptr;

    QStackedWidget *m_pieStack   = nullptr;
    QPushButton    *m_pieToggleBtn = nullptr;
};

#endif // RIGHTALARMPANEL_H
