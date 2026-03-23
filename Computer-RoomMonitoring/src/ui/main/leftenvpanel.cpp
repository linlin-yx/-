// leftenvpanel.cpp
#include "leftenvpanel.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFont>
#include <QFile>
#include <QDebug>



LeftEnvPanel::LeftEnvPanel(QWidget *parent)
    : QWidget(parent)
{
    this->setObjectName("LeftEnvPanel");

    initWin();
    initUi();
    initLayout();
    initData();
    initConnect();
    applyStylesheet(":/qss/maindashboard.qss");

}

void LeftEnvPanel::initWin()
{
    // 给一个合理的最小尺寸，避免被压扁
    setMinimumSize(360, 480);
}

void LeftEnvPanel::initUi()
{
    // 三个大的 panel
    m_topInfoPanel     = new QFrame(this);
    m_middleChartPanel = new QFrame(this);
    m_bottomBarPanel   = new QFrame(this);

    m_topInfoPanel->setObjectName("LeftEnvTopPanel");
    m_middleChartPanel->setObjectName("LeftEnvMiddlePanel");
    m_bottomBarPanel->setObjectName("LeftEnvBottomPanel");

    // ================= 顶部：传感器数据模块 =================

    QFont valueFont;
    valueFont.setPointSize(18);
    valueFont.setBold(true);

    // --- 左侧数据显示模块 ---
    QWidget *dataPanel = new QWidget(m_topInfoPanel);
    QVBoxLayout *dataLayout = new QVBoxLayout(dataPanel);
    dataLayout->setContentsMargins(8, 8, 8, 8);
    dataLayout->setSpacing(6);

    auto createRow = [&](const QString &iconPath,
                         const QString &titleText,
                         QLabel *&iconLabelOut,
                         QLabel *&titleLabel,
                         QLabel *&valueLabel,
                         const QString &initValue)
    {
        QWidget *rowWidget = new QWidget(dataPanel);
        QHBoxLayout *rowLayout = new QHBoxLayout(rowWidget);
        rowLayout->setContentsMargins(0, 6, 0, 6);
        rowLayout->setSpacing(6);

        // 图标
        QLabel *iconLabel = new QLabel(rowWidget);
        iconLabel->setFixedSize(36, 36);              // 图标大小可调
        iconLabel->setScaledContents(true);           // 自动缩放填满
        if (!iconPath.isEmpty()) {
            QPixmap pix(iconPath);
            if (!pix.isNull()) {
                iconLabel->setPixmap(pix);
            } else {
                iconLabel->setText("●");
                iconLabel->setAlignment(Qt::AlignCenter);
            }
        }
        // 保存到输出指针
        iconLabelOut = iconLabel;

        // 标题 + 数值
        titleLabel = new QLabel(titleText, rowWidget);
        valueLabel = new QLabel(initValue, rowWidget);
        valueLabel->setFont(valueFont);

        // 布局： [图标][标题] .... [数值]
        rowLayout->addWidget(iconLabel, 0, Qt::AlignLeft);
        rowLayout->addWidget(titleLabel, 0, Qt::AlignLeft);
        rowLayout->addStretch(1);
        rowLayout->addWidget(valueLabel, 0, Qt::AlignRight);

        dataLayout->addWidget(rowWidget);
    };

    createRow(":/image/温度.png",  tr("温度"),
                  m_tempIconLabel, m_tempTitleLabel,  m_tempValueLabel,
                  QStringLiteral("--.- °C"));

    createRow(":/image/湿度.png",  tr("湿度"),
              m_humiIconLabel, m_humiTitleLabel,  m_humiValueLabel,
              QStringLiteral("--.- %RH"));

    createRow(":/image/光照.png", tr("光照"),
              m_lightIconLabel, m_lightTitleLabel, m_lightValueLabel,
              QStringLiteral("--.- lx"));

    dataLayout->addStretch();  // 上下布局，底部留空

    // --- 右侧按钮功能模块 ---
    QWidget *buttonPanel = new QWidget(m_topInfoPanel);
    QVBoxLayout *buttonLayout = new QVBoxLayout(buttonPanel);
    buttonLayout->setContentsMargins(8, 8, 8, 8);
    buttonLayout->setSpacing(8);

    m_ledToggleButton = new QToolButton(buttonPanel);
    m_ledToggleButton->setObjectName("LedToolButton");
    m_ledToggleButton->setText(tr("灯光 OFF"));
    m_ledToggleButton->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    m_ledToggleButton->setIcon(QIcon(":/image/灯光.png"));
    m_ledToggleButton->setIconSize(QSize(30, 30));

    m_fanToggleButton = new QToolButton(buttonPanel);
    m_fanToggleButton->setObjectName("FanToolButton");
    m_fanToggleButton->setText(tr("风机 OFF"));
    m_fanToggleButton->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    m_fanToggleButton->setIcon(QIcon(":/image/空调 1.png"));
    m_fanToggleButton->setIconSize(QSize(30, 30));

    buttonLayout->addWidget(m_ledToggleButton, 0, Qt::AlignHCenter);
    buttonLayout->addWidget(m_fanToggleButton, 0, Qt::AlignHCenter);
    buttonLayout->addStretch();

    // 顶部整体：左右两个子模块
    QHBoxLayout *topLayout = new QHBoxLayout(m_topInfoPanel);
    topLayout->setContentsMargins(4, 4, 4, 4);
    topLayout->setSpacing(16);
    topLayout->addWidget(dataPanel,   3);  // 左：数据显示模块
    topLayout->addWidget(buttonPanel, 1);  // 右：按钮功能模块

    // ===== 中间实时折线图 =====
    initRealtimeChart();
    QVBoxLayout *middleLayout = new QVBoxLayout(m_middleChartPanel);
    middleLayout->setContentsMargins(0, 0, 0, 0);
    middleLayout->addWidget(m_realtimeChartView);

    // ===== 底部一周柱状图 =====
    initWeekBarChart();
    QVBoxLayout *bottomLayout = new QVBoxLayout(m_bottomBarPanel);
    bottomLayout->setContentsMargins(0, 0, 0, 0);
    bottomLayout->addWidget(m_weekBarChartView);

}

void LeftEnvPanel::initLayout()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(8);

    mainLayout->addWidget(m_topInfoPanel,     3);
    mainLayout->addWidget(m_middleChartPanel, 4);
    mainLayout->addWidget(m_bottomBarPanel,   4);

    setLayout(mainLayout);


}

void LeftEnvPanel::initData()
{
    // 拿到控制器单例，并启动读取（内部会按 ini 配置打开串口）
    m_sensorController = &SensorController::instance();
    m_sensorController->start();

    // 根据当前状态先同步一次按钮文字
    onLedStateChanged(m_sensorController->ledOn());
    onFanStateChanged(m_sensorController->fanOn());

    reloadWeekBarFromController();
}

void LeftEnvPanel::initConnect()
{
    if (!m_sensorController)
        return;

    // 环境数据更新
    connect(m_sensorController, &SensorController::envDataUpdated,
            this, &LeftEnvPanel::onEnvDataUpdated);

    // 灯 / 风机状态变更
    connect(m_sensorController, &SensorController::ledStateChanged,
            this, &LeftEnvPanel::onLedStateChanged);
    connect(m_sensorController, &SensorController::fanStateChanged,
            this, &LeftEnvPanel::onFanStateChanged);

    // 按钮点击
    connect(m_ledToggleButton, &QPushButton::clicked,
            this, &LeftEnvPanel::onLedButtonClicked);
    connect(m_fanToggleButton, &QPushButton::clicked,
            this, &LeftEnvPanel::onFanButtonClicked);

}

void LeftEnvPanel::applyStylesheet(const QString &qssName)
{
    QFile f(qssName);
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString qss = QString::fromUtf8(f.readAll());
        this->setStyleSheet(qss);
    }
}

// ===== 图表初始化 =====

void LeftEnvPanel::initRealtimeChart()
{
    m_tempSeries  = new QLineSeries(this);
    m_humiSeries  = new QLineSeries(this);
    m_lightSeries = new QLineSeries(this);

    m_tempSeries->setName(tr("温度(°C)"));
    m_humiSeries->setName(tr("湿度(%RH)"));
    m_lightSeries->setName(tr("光照(lx)"));

    m_realtimeChart = new QChart();
    m_realtimeChart->setTitle(tr("传感器实时曲线"));
    m_realtimeChart->legend()->setVisible(true);
    m_realtimeChart->legend()->setAlignment(Qt::AlignBottom);
    m_realtimeChart->setMargins(QMargins(5,5,5,5));

    m_realtimeChart->addSeries(m_tempSeries);
    m_realtimeChart->addSeries(m_humiSeries);
    m_realtimeChart->addSeries(m_lightSeries);

    // X 轴：采样序号
    m_axisX = new QValueAxis();
    m_axisX->setTitleText(tr("采样序号"));
    m_axisX->setLabelFormat("%d");
    m_axisX->setRange(0, 60);

    // 左 Y 轴：温度/湿度（0~100 可调）
    m_axisYLeft = new QValueAxis();
    m_axisYLeft->setTitleText(tr("温度/湿度"));
    m_axisYLeft->setLabelFormat("%.1f");
    m_axisYLeft->setRange(0, 100);

    // 右 Y 轴：光照（这里假定 0~1000，可以根据你实际光照范围调）
    m_axisYRight = new QValueAxis();
    m_axisYRight->setTitleText(tr("光照(lx)"));
    m_axisYRight->setLabelFormat("%.0f");
    m_axisYRight->setRange(0, 1000);

    m_realtimeChart->addAxis(m_axisX,     Qt::AlignBottom);
    m_realtimeChart->addAxis(m_axisYLeft, Qt::AlignLeft);
    m_realtimeChart->addAxis(m_axisYRight,Qt::AlignRight);

    // 温度 + 湿度 走左 Y 轴
    m_tempSeries->attachAxis(m_axisX);
    m_tempSeries->attachAxis(m_axisYLeft);

    m_humiSeries->attachAxis(m_axisX);
    m_humiSeries->attachAxis(m_axisYLeft);

    // 光照走右 Y 轴
    m_lightSeries->attachAxis(m_axisX);
    m_lightSeries->attachAxis(m_axisYRight);

    m_realtimeChartView = new QChartView(m_realtimeChart, m_middleChartPanel);
    m_realtimeChartView->setRenderHint(QPainter::Antialiasing);
    m_realtimeChartView->setMinimumHeight(200);
}

void LeftEnvPanel::initWeekBarChart()
{
    m_weekBarChart = new QChart();
    m_weekBarChart->setTitle(tr("最近一周温度统计"));
    m_weekBarChart->setMargins(QMargins(5,5,5,5));

    m_weekMaxBarSet = new QBarSet(tr("最高温度"), m_weekBarChart);
    m_weekMinBarSet = new QBarSet(tr("最低温度"), m_weekBarChart);

    m_weekMaxBarSet = new QBarSet(tr("最高温度"), m_weekBarChart);
    m_weekMinBarSet = new QBarSet(tr("最低温度"), m_weekBarChart);

    // 使用堆叠柱状图：同一天只有一根柱子，上下两段颜色
    m_weekBarSeries = new QStackedBarSeries(m_weekBarChart);
    m_weekBarSeries->append(m_weekMinBarSet);  // 下半段：最低温
    m_weekBarSeries->append(m_weekMaxBarSet);  // 上半段：最高温 - 最低温

    m_weekBarChart->addSeries(m_weekBarSeries);

    m_weekAxisX = new QBarCategoryAxis(m_weekBarChart);
    m_weekAxisY = new QValueAxis(m_weekBarChart);

    m_weekAxisX->setTitleText(tr("日期"));
    m_weekAxisY->setTitleText(tr("温度(°C)"));
    m_weekAxisY->setRange(0, 60);

    m_weekBarChart->addAxis(m_weekAxisX, Qt::AlignBottom);
    m_weekBarChart->addAxis(m_weekAxisY, Qt::AlignLeft);

    m_weekBarSeries->attachAxis(m_weekAxisX);
    m_weekBarSeries->attachAxis(m_weekAxisY);

    m_weekBarChartView = new QChartView(m_weekBarChart, m_bottomBarPanel);
    m_weekBarChartView->setRenderHint(QPainter::Antialiasing);
    m_weekBarChartView->setMinimumHeight(160);
}

// ===== 公共接口：一周温度数据 =====

void LeftEnvPanel::updateWeekBarData(const QList<DailyTempStat> &stats)
{
    if (!m_weekBarSeries || !m_weekMaxBarSet || !m_weekMinBarSet || !m_weekAxisX || !m_weekAxisY)
        return;

    m_weekMaxBarSet->remove(0, m_weekMaxBarSet->count());
    m_weekMinBarSet->remove(0, m_weekMinBarSet->count());

    QStringList categories;
    double yMax = 0.0;

    for (const DailyTempStat &st : stats) {
        categories << st.date.toString("dd");

        double minT = st.minTemp;
        double maxT = st.maxTemp;

        // 处理 NaN 和 max < min 的情况，尽量保证图能画出来
        bool hasMin = !std::isnan(minT);
        bool hasMax = !std::isnan(maxT);

        if (hasMin && hasMax && maxT < minT) {
            std::swap(maxT, minT);
        }

        double base = 0.0;   // 底部那一段（最低温）
        double diff = 0.0;   // 上面那一段（最高温 - 最低温）

        if (hasMin && hasMax) {
            base = minT;
            diff = maxT - minT;
            if (maxT > yMax) yMax = maxT;
        } else if (hasMax) {
            // 只有最高温，就画成一整根柱子
            base = maxT;
            diff = 0.0;
            if (maxT > yMax) yMax = maxT;
        } else if (hasMin) {
            // 只有最低温，同上
            base = minT;
            diff = 0.0;
            if (minT > yMax) yMax = minT;
        } else {
            base = 0.0;
            diff = 0.0;
        }

        *m_weekMinBarSet << base;
        *m_weekMaxBarSet << diff;
    }

    m_weekAxisX->clear();
    m_weekAxisX->append(categories);

    if (yMax <= 0.0) {
        yMax = 60.0;   // 没有数据时，保留原来的 0~60
    }
    m_weekAxisY->setRange(0.0, yMax + 5.0);  // 顶部留一点空隙
}



// ===== 标签刷新 & 曲线追加 =====

void LeftEnvPanel::updateEnvLabels(float temperature,
                                   float humidity,
                                   float illumination)
{
    if (!std::isnan(temperature)) {
        m_tempValueLabel->setText(QString::number(temperature, 'f', 1) + QStringLiteral(" °C"));
    }
    if (!std::isnan(humidity)) {
        m_humiValueLabel->setText(QString::number(humidity, 'f', 1) + QStringLiteral(" %RH"));
    }
    if (!std::isnan(illumination)) {
        m_lightValueLabel->setText(QString::number(illumination, 'f', 1) + QStringLiteral(" lx"));
    }
    updateEnvIcons(temperature, humidity, illumination);
}

void LeftEnvPanel::appendRealtimePoint(int sampleIndex,
                                       float temperature,
                                       float humidity,
                                       float illumination)
{
    if (sampleIndex < 0 || !m_axisX)
        return;

    const int maxPoints = 60;  // 最多保存 60 个采样点

    auto appendOne = [maxPoints](QLineSeries *series, int x, float value) {
        if (!series || std::isnan(value))
            return;

        // 直接追加一个点
        series->append(x, value);

        // 如果点数超了，就从前面删掉多余的
        int count = series->count();
        if (count > maxPoints) {
            int extra = count - maxPoints;
            series->removePoints(0, extra);
        }
    };

    appendOne(m_tempSeries,  sampleIndex, temperature);
    appendOne(m_humiSeries,  sampleIndex, humidity);
    appendOne(m_lightSeries, sampleIndex, illumination);

    // 只显示最近 maxPoints 个点
    int xMin = (sampleIndex > maxPoints - 1)
                ? (sampleIndex - maxPoints + 1)
                : 0;
    int xMax = sampleIndex;
    m_axisX->setRange(xMin, xMax);
}

// ===== 槽函数实现 =====

void LeftEnvPanel::onEnvDataUpdated(float temperature,
                                    float humidity,
                                    float illumination,
                                    int   sampleIndex)
{
    updateEnvLabels(temperature, humidity, illumination);
    appendRealtimePoint(sampleIndex, temperature, humidity, illumination);
}

void LeftEnvPanel::onLedStateChanged(bool on)
{
    if (!m_ledToggleButton)
        return;
    m_ledToggleButton->setText(on ? tr("ON") : tr("OFF"));
    m_ledToggleButton->setIcon(
                    QIcon(on
                          ? QStringLiteral(":/image/灯光1.png")
                          : QStringLiteral(":/image/灯光.png")));
}

void LeftEnvPanel::onFanStateChanged(bool on)
{
    if (!m_fanToggleButton)
        return;
    m_fanToggleButton->setText(on ? tr("ON") : tr("OFF"));
    m_fanToggleButton->setIcon(
                    QIcon(on
                          ? QStringLiteral(":/image/空调.png")
                          : QStringLiteral(":/image/空调 1.png")));
}

void LeftEnvPanel::onLedButtonClicked()
{
    if (!m_sensorController)
        return;
    m_sensorController->setLedOn(!m_sensorController->ledOn());
}

void LeftEnvPanel::onFanButtonClicked()
{
    if (!m_sensorController)
        return;
    m_sensorController->setFanOn(!m_sensorController->fanOn());
}


void LeftEnvPanel::reloadWeekBarFromController()
{
    if (!m_sensorController)
        return;

    QList<DailyTempStat> stats;
    QString err;
    if (!m_sensorController->queryLastNDaysTempStats(7, stats, &err)) {
        qDebug() << "[LeftEnvPanel] queryLastNDaysTempStats failed:" << err;
        return;
    }

    updateWeekBarData(stats);  // 这里画柱状图的函数
}



void LeftEnvPanel::updateEnvIcons(float temperature,
                                  float humidity,
                                  float illumination)
{
    const SettingsEntity &s = ConfigManager::instance().settings();

    // 0 = 正常，1 = 一般告警，2 = 严重告警
    int tempState  = 0;
    int humiState  = 0;
    int lightState = 0;

    // 1) 温度： >= level1 一般， >= level2 严重
    if (!std::isnan(temperature)) {
        if (s.tempLevel2 > 0 && temperature >= s.tempLevel2) {
            tempState = 2;
        } else if (s.tempLevel1 > 0 && temperature >= s.tempLevel1) {
            tempState = 1;
        }
    }

    // 2) 湿度： >= level1 一般， >= level2 严重
    if (!std::isnan(humidity)) {
        if (s.humidityLevel2 > 0 && humidity >= s.humidityLevel2) {
            humiState = 2;
        } else if (s.humidityLevel1 > 0 && humidity >= s.humidityLevel1) {
            humiState = 1;
        }
    }

    // 3) 光照：和 SensorController 中逻辑保持一致
    //   - 严重：light <= lightLevel2
    //   - 一般：lightLevel2 <= light <= lightLevel1
    if (!std::isnan(illumination)) {
        double light = illumination;
        if (s.lightLevel2 > 0 && light <= s.lightLevel2) {
            lightState = 2;
        } else if (light >= s.lightLevel2 && light <= s.lightLevel1) {
            lightState = 1;
        }
    }

    auto setIconForState = [](QLabel *iconLabel,
                              const QString &normal,
                              const QString &lvl1,
                              const QString &lvl2,
                              int state)
    {
        if (!iconLabel)
            return;

        QString path;
        switch (state) {
        case 2: path = lvl2;  break;
        case 1: path = lvl1;  break;
        default: path = normal; break;
        }

        if (!path.isEmpty()) {
            QPixmap pix(path);
            if (!pix.isNull()) {
                iconLabel->setPixmap(pix);
            }
        }
    };

    setIconForState(m_tempIconLabel,
                    QStringLiteral(":/image/温度.png"),
                    QStringLiteral(":/image/温度2.png"),
                    QStringLiteral(":/image/温度3.png"),
                    tempState);

    setIconForState(m_humiIconLabel,
                    QStringLiteral(":/image/湿度.png"),
                    QStringLiteral(":/image/湿度2.png"),
                    QStringLiteral(":/image/湿度3.png"),
                    humiState);

    setIconForState(m_lightIconLabel,
                    QStringLiteral(":/image/光照.png"),
                    QStringLiteral(":/image/光照2.png"),
                    QStringLiteral(":/image/光照3.png"),
                    lightState);
}

