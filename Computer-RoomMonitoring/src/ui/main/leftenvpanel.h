#ifndef LEFTENVPANEL_H
#define LEFTENVPANEL_H

#include <QWidget>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QList>
#include <QString>
#include <QToolButton>

#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QStackedBarSeries>


QT_CHARTS_USE_NAMESPACE
#include "utils/configmanager.h"
#include "controller/sensorcontroller.h"


/**
 * @brief LeftEnvPanel 左侧环境监测面板
 *
 * 负责显示：
 * - 当前温度 / 湿度 / 光照 数值及状态图标（正常/一般/严重）
 * - 灯光 / 风机的开关按钮
 * - 实时折线图（最近一段时间的传感器曲线）
 * - 最近一周温度柱状图（最高/最低）
 */
class LeftEnvPanel : public QWidget
{
    Q_OBJECT
public:
    explicit LeftEnvPanel(QWidget *parent = nullptr);


    /**
     * @brief updateWeekBarData 外部接口：更新“最近一周温度柱状图”数据
     * @param stats 输入：按日期聚合的每日最高/最低温度统计列表
     */
    void updateWeekBarData(const QList<DailyTempStat> &stats);

private slots:
    /**
     * @brief onEnvDataUpdated 处理来自 SensorController 的实时环境数据
     * @param temperature 输入：当前温度（摄氏度）
     * @param humidity 输入：当前湿度（%RH）
     * @param illumination 输入：当前光照（lx）
     * @param sampleIndex 输入：采样序号（随着采样递增）
     */
    void onEnvDataUpdated(float temperature,
                          float humidity,
                          float illumination,
                          int   sampleIndex);
    /**
     * @brief onLedStateChanged 灯光状态改变槽函数（界面文字和图标联动）
     * @param on 输入：true=灯开，false=灯关
     */
    void onLedStateChanged(bool on);
    //电机改变
    void onFanStateChanged(bool on);

    /**
     * @brief onLedButtonClicked 左侧“灯光 ON/OFF”按钮点击槽函数
     */
    void onLedButtonClicked();

    void onFanButtonClicked();

private:
    // 初始化阶段拆成几步，和整个项目风格统一
    void initWin();
    void initUi();
    void initLayout();
    void initData();
    void initConnect();
    void applyStylesheet(const QString &qssName);

    // 图表相关
    /**
    * @brief initRealtimeChart 初始化实时折线图（温度/湿度/光照）
     */
    void initRealtimeChart();
    /**
     * @brief initWeekBarChart 初始化最近一周温度柱状图
     */
    void initWeekBarChart();
    /**
    * @brief appendRealtimePoint 向折线图追加一个采样点，并维护滑动窗口
    * @param sampleIndex 输入：采样序号
    * @param temperature 输入：当前温度
    * @param humidity 输入：当前湿度
    * @param illumination 输入：当前光照
     */
    void appendRealtimePoint(int sampleIndex,
                             float temperature,
                             float humidity,
                             float illumination);

    // 标签显示
    /**
     * @brief updateEnvLabels 更新顶部温度/湿度/光照文本显示
     * @param temperature 输入：当前温度
     * @param humidity 输入：当前湿度
     * @param illumination 输入：当前光照
     */
    void updateEnvLabels(float temperature,
                         float humidity,
                         float illumination);
    /**
     * @brief reloadWeekBarFromController 从 SensorController / DB 读取最近一周温度统计并刷新柱状图
     */
    void reloadWeekBarFromController();
    /**
     * @brief updateEnvIcons 根据当前数值与阈值关系更新顶部图标（正常/一般/严重）
     * @param temperature 输入：当前温度
     * @param humidity 输入：当前湿度
     * @param illumination 输入：当前光照
     */
    void updateEnvIcons(float temperature,
                            float humidity,
                            float illumination);

private:
    // ====== 三个大区块 ======
    QFrame *m_topInfoPanel      = nullptr;  // 实时温度/湿度/光照 + 图标 + 控制按钮
    QFrame *m_middleChartPanel  = nullptr;  // 实时折线图
    QFrame *m_bottomBarPanel    = nullptr;  // 每日最高/最低温度柱状图

    // ====== 顶部信息区控件 ======

    QLabel      *m_tempIconLabel   = nullptr;
    QLabel      *m_humiIconLabel   = nullptr;
    QLabel      *m_lightIconLabel  = nullptr;

    QLabel      *m_tempTitleLabel   = nullptr;
    QLabel      *m_tempValueLabel   = nullptr;

    QLabel      *m_humiTitleLabel   = nullptr;
    QLabel      *m_humiValueLabel   = nullptr;

    QLabel      *m_lightTitleLabel  = nullptr;
    QLabel      *m_lightValueLabel  = nullptr;

    QToolButton *m_ledToggleButton  = nullptr;   // 灯 ON / OFF
    QToolButton *m_fanToggleButton  = nullptr;   // 风机 ON / OFF

    // ====== 中部实时折线图 ======
    QChartView   *m_realtimeChartView = nullptr;
    QChart       *m_realtimeChart     = nullptr;
    QLineSeries  *m_tempSeries        = nullptr;
    QLineSeries  *m_humiSeries        = nullptr;
    QLineSeries  *m_lightSeries       = nullptr;
    QValueAxis   *m_axisX             = nullptr;
    // 左 Y 轴：温度 + 湿度
    QValueAxis   *m_axisYLeft         = nullptr;
    // 右 Y 轴：光照
    QValueAxis   *m_axisYRight        = nullptr;


    // ====== 底部一周温度柱状图（先搭好框架，后面接数据库） ======
    QChartView        *m_weekBarChartView = nullptr;
    QChart            *m_weekBarChart     = nullptr;
    QStackedBarSeries *m_weekBarSeries    = nullptr;
    QBarSet           *m_weekMaxBarSet    = nullptr;
    QBarSet           *m_weekMinBarSet    = nullptr;
    QBarCategoryAxis  *m_weekAxisX        = nullptr;
    QValueAxis        *m_weekAxisY        = nullptr;

//    QLabel *m_todayMinLabel = nullptr;
//    QLabel *m_todayMaxLabel = nullptr;


    // ====== 控制器指针 ======
    SensorController *m_sensorController   = nullptr;
};

#endif // LEFTENVPANEL_H
