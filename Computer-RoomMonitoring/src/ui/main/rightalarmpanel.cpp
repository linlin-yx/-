#include "rightalarmpanel.h"



RightAlarmPanel::RightAlarmPanel(QWidget *parent)
    : QWidget(parent)
{
    this->setObjectName("RightAlarmPanel");
    initWin();
    initUi();
    initLayout();
    initData();
    initConnect();
    applyStylesheet(":/qss/maindashboard.qss");
    onDetectDevicesClicked();
}

void RightAlarmPanel::initUi()
{
    // ===== 设备列表面板 =====
    m_devicePanel = new QFrame(this);
    m_devicePanel->setObjectName("DevicePanel");

    QLabel *deviceTitle = new QLabel(tr("设备列表"), m_devicePanel);

    m_detectBtn = new QPushButton(tr("检测设备"), m_devicePanel);

    m_deviceTable = new QTableWidget(m_devicePanel);
    m_deviceTable->setColumnCount(4);
    QStringList headers;
    headers << tr("设备名称")   // device_code (串口号)
            << tr("设备类型")   // device_name
            << tr("接入时间")   // connect_time
            << tr("在线");      // is_online
    m_deviceTable->setHorizontalHeaderLabels(headers);
    m_deviceTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_deviceTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_deviceTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_deviceTable->setSelectionMode(QAbstractItemView::SingleSelection);

    QVBoxLayout *devLayout = new QVBoxLayout(m_devicePanel);
    QHBoxLayout *devTopBar = new QHBoxLayout;
    devTopBar->addWidget(deviceTitle);
    devTopBar->addStretch();
    devTopBar->addWidget(m_detectBtn);

    devLayout->addLayout(devTopBar);
    devLayout->addWidget(m_deviceTable);
    devLayout->setContentsMargins(0, 0, 0, 0);

    // ===== 告警信息列表面板 =====
    m_alarmListPanel = new QFrame(this);
    m_alarmListPanel->setObjectName("rightMiddleAlarmListPanel");

    QLabel *alarmTitle = new QLabel(tr("告警记录"), m_alarmListPanel);

    m_alarmTable = new QTableWidget(m_alarmListPanel);
    m_alarmTable->setColumnCount(3);
    QStringList alarmHeaders;
    alarmHeaders << tr("告警类型")
            << tr("告警级别")
            << tr("告警时间");
    m_alarmTable->setHorizontalHeaderLabels(alarmHeaders);
    QHeaderView *header = m_alarmTable->horizontalHeader();
    // 告警类型
    header->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    // 告警级别
    header->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    // 告警时间：拉伸填满
    header->setSectionResizeMode(2, QHeaderView::Stretch);

    m_alarmTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_alarmTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_alarmTable->setFocusPolicy(Qt::NoFocus);

    QVBoxLayout *alarmLayout = new QVBoxLayout(m_alarmListPanel);
    alarmLayout->addWidget(alarmTitle);
    alarmLayout->addWidget(m_alarmTable);
    alarmLayout->setContentsMargins(10, 10, 10, 10);


    // ===== 底部饼图面板 =====
    m_piePanel = new QFrame(this);
    m_piePanel->setObjectName("rightBottomPiePanel");
    m_piePanel->setMinimumHeight(220);

    initPieCharts();

}

void RightAlarmPanel::initLayout()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(m_devicePanel,    2);
    mainLayout->addWidget(m_alarmListPanel, 2);
    mainLayout->addWidget(m_piePanel,       2);
    mainLayout->setSpacing(8);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    setLayout(mainLayout);
}

void RightAlarmPanel::initData()
{
    m_sensorController = &SensorController::instance();

    //告警翻页定时器
    m_alarmPageTimer = new QTimer(this);
    m_alarmPageTimer->setSingleShot(false);
    // 初始化时加载一次设备列表
    reloadDeviceTable();
    // 初始化一次告警数据
    reloadAlarmDataFromController();
    updateAlarmPage();

    // 初始化告警列表 + 饼图
    reloadAlarmDataFromController();
    updateAlarmPage();
    reloadPieChartsFromController();
}

void RightAlarmPanel::initConnect()
{
    //连接告警翻页定时器
    connect(m_alarmPageTimer, &QTimer::timeout,
            this, &RightAlarmPanel::onAlarmPageTimeout);

    // 信号连接：扫描按钮
    connect(m_detectBtn, &QPushButton::clicked,
                this, &RightAlarmPanel::onDetectDevicesClicked);

    connect(m_sensorController, &SensorController::alarmRaised,
                this, &RightAlarmPanel::onAlarmRaised);

   connect(m_pieToggleBtn, &QPushButton::clicked,
           this, &RightAlarmPanel::onPieToggleClicked);
    // 启动 5 秒自动翻页
    if (m_alarmPageTimer)
        m_alarmPageTimer->start(5000);

}

void RightAlarmPanel::applyStylesheet(const QString &qssName)
{
    QFile f(qssName);
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString qss = QString::fromUtf8(f.readAll());
        this->setStyleSheet(qss);
    }

}

void RightAlarmPanel::onDetectDevicesClicked()
{
    QString err;
    // STEP 1: 清空数据库中的设备表（始终从零开始扫描）
    if (!m_deviceDao.clearAllDevices(&err)) {
        qDebug() << "[RightAlarmPanel] clearAllDevices failed:" << err;
    }
    const SettingsEntity s = ConfigManager::instance().settings();
    m_sensorController = &SensorController::instance();

    // STEP 2: 写入串口传感器设备
    // 条件：启用串口 + 串口名称非空
    if (s.useSerialPort && !s.serialPortName.isEmpty()) {
        DeviceEntity dev;
        dev.setDeviceType(3);
        dev.setDeviceCode(QStringLiteral("SENSOR_%1").arg(s.serialPortName));
        dev.setDeviceName(tr("机房环境传感器"));
        dev.setChannelNo(0);
        dev.setConnectTime(QDateTime::currentDateTime());
        dev.setIsOnline(m_sensorController->isSerialOpen());
        dev.setRemark(s.serialPortName);

        QString err;
        if (!m_deviceDao.insertOrUpdateByCode(dev, &err)) {
            qDebug() << "[RightAlarmPanel] upsert sensor device failed:" << err;
        }
    }

    // STEP 3: 摄像头通道扫描（真实摄像头 or 模拟通道）
    // 最多 4 通道，不够的补模拟
#if QT_VERSION >= QT_VERSION_CHECK(5, 5, 0)
    QList<QCameraInfo> cameras = QCameraInfo::availableCameras();

    // 把 selectedCameraIndexes 截断到最多 4 个
    QVector<int> selected = s.selectedCameraIndexes;
    while (selected.size() > 4) {
        selected.pop_back();
    }

    // 通道 1~4
    for (int ch = 1; ch <= 4; ++ch) {
        DeviceEntity dev;
        dev.setChannelNo(ch);
        dev.setConnectTime(QDateTime::currentDateTime());
        dev.setIsOnline(true);   // 对应通道启用时显示“在线”

        if (ch <= selected.size()) {
            // 该通道使用真实摄像头
            int camIndex = selected[ch - 1];
            if (camIndex >= 0 && camIndex < cameras.size()) {
                const QCameraInfo &info = cameras.at(camIndex);

                dev.setDeviceType(1);  // 实际摄像头
                dev.setDeviceCode(QStringLiteral("CAM_CH%1_IDX%2")
                                  .arg(ch).arg(camIndex));

                QString name = info.description().isEmpty()
                        ? info.deviceName()
                        : info.description();
                if (name.isEmpty())
                    name = tr("摄像头%1").arg(camIndex);

                dev.setDeviceName(name);
                dev.setRemark(info.deviceName());
            } else {
                // 索引无效时回退成模拟通道
                dev.setDeviceType(2);
                dev.setDeviceCode(QStringLiteral("SIM_CH%1").arg(ch));
                dev.setDeviceName(tr("模拟摄像头%1").arg(ch));
                dev.setRemark(QString());
            }
        } else {
            // 没有真实摄像头 → 模拟通道
            dev.setDeviceType(2); // 模拟视频通道
            dev.setDeviceCode(QStringLiteral("SIM_CH%1").arg(ch));
            dev.setDeviceName(tr("模拟摄像头%1").arg(ch));
            dev.setRemark(QString());
        }

        QString err;
        if (!m_deviceDao.insertOrUpdateByCode(dev, &err)) {
            qDebug() << "[RightAlarmPanel] upsert channel device failed:" << err;
        }
    }
#endif

    // 3) 扫描结束，刷新表格
    reloadDeviceTable();
}



void RightAlarmPanel::reloadDeviceTable()
{
    if (!m_deviceTable)
        return;

    QList<DeviceEntity> devices;
    QString err;
    if (!m_deviceDao.listAllDevices(devices, &err)) {
        qDebug() << "[RightAlarmPanel] list devices failed:" << err;
        return;
    }

    m_deviceTable->setRowCount(devices.size());
    for (int row = 0; row < devices.size(); ++row) {
        const DeviceEntity &d = devices.at(row);

        QString typeText;
        switch (d.getDeviceType()) {
        case 1: typeText = tr("摄像头"); break;
        case 2: typeText = tr("模拟通道"); break;
        case 3: typeText = tr("传感器节点"); break;
        default: typeText = QString::number(d.getDeviceType()); break;
        }

        auto mkItem = [](const QString &txt){
            QTableWidgetItem *it = new QTableWidgetItem(txt);
            it->setTextAlignment(Qt::AlignCenter);
            return it;
        };

//        m_deviceTable->setItem(row, 0, mkItem(d.getDeviceCode()));
        m_deviceTable->setItem(row, 0, mkItem(d.getDeviceName()));
        m_deviceTable->setItem(row, 1, mkItem(typeText));
        m_deviceTable->setItem(row, 2, mkItem(
            d.getConnectTime().toString("yyyy-MM-dd HH:mm:ss")));
        m_deviceTable->setItem(row, 3, mkItem(
            d.getIsOnline() ? tr("在线") : tr("离线")));
    }
}


void RightAlarmPanel::reloadAlarmDataFromController()
{
    m_alarmCache.clear();

    SensorController &ctrl = SensorController::instance();
    QString err;
    // 例如最多缓存最近 50 条告警
    if (!ctrl.queryLatestAlarms(50, m_alarmCache, &err)) {
        qDebug() << "[RightAlarmPanel] queryLatestAlarms failed:" << err;
    }

    // 新数据来了，从第一页开始翻
    m_alarmPageIndex = 0;
}

static QString alarmTypeToText(int t)
{
    switch (t) {
    case 1: return QObject::tr("温度");
    case 2: return QObject::tr("湿度");
    case 3: return QObject::tr("光照");
    default: return QObject::tr("未知");
    }
}

static QString alarmLevelToText(int lv)
{
    switch (lv) {
    case 1: return QObject::tr("一般告警");
    case 2: return QObject::tr("严重告警");
    default: return QObject::tr("未知");
    }
}


void RightAlarmPanel::initPieCharts()
{
    // 饼图 1：告警类型
    m_typePieSeries = new QPieSeries(this);
    m_typePieSeries->setLabelsVisible(true);
    m_typePieSeries->setLabelsPosition(QPieSlice::LabelOutside);

    QChart *typeChart = new QChart();
    typeChart->addSeries(m_typePieSeries);
    typeChart->setTitle(tr("告警类型"));
    typeChart->legend()->setVisible(true);
    typeChart->legend()->setAlignment(Qt::AlignBottom);
    typeChart->setTheme(QChart::ChartThemeLight);

    m_typeChartView = new QChartView(typeChart, m_piePanel);

    // 饼图 2：告警等级
    m_levelPieSeries = new QPieSeries(this);
    m_levelPieSeries->setLabelsVisible(true);
    m_levelPieSeries->setLabelsPosition(QPieSlice::LabelOutside);

    QChart *levelChart = new QChart();
    levelChart->addSeries(m_levelPieSeries);
    levelChart->setTitle(tr("告警等级"));
    levelChart->legend()->setVisible(true);
    levelChart->legend()->setAlignment(Qt::AlignBottom);
    levelChart->setTheme(QChart::ChartThemeLight);

    m_levelChartView = new QChartView(levelChart, m_piePanel);

    // 中间区域：一个堆叠控件，装两个饼图
    m_pieStack = new QStackedWidget(m_piePanel);
    m_pieStack->addWidget(m_typeChartView);   // index 0：按类型
    m_pieStack->addWidget(m_levelChartView);  // index 1：按等级
    m_pieStack->setCurrentIndex(0);

    // 顶部一行：左边标题，右边切换按钮
    QLabel *pieTitle = new QLabel(tr("告警饼状图"), m_piePanel);
    m_pieToggleBtn = new QPushButton(tr("按告警等级显示"), m_piePanel);
    m_pieToggleBtn->setObjectName("pieToggleButton");

    QHBoxLayout *topLayout = new QHBoxLayout();
    topLayout->addWidget(pieTitle);
    topLayout->addStretch();
    topLayout->addWidget(m_pieToggleBtn);

    // 整个 m_piePanel 的布局：标题+按钮 在上，饼图堆叠在下
    QVBoxLayout *mainLayout = new QVBoxLayout(m_piePanel);
    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_pieStack, 1);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(6);
}


void RightAlarmPanel::updateAlarmPage()
{
    if (!m_alarmTable)
        return;

    // 始终显示 5 行（不足用空行填充）
    const int pageSize = 5;
    m_alarmTable->setRowCount(pageSize);

    int total = m_alarmCache.size();
    if (total == 0) {
        for (int r = 0; r < pageSize; ++r) {
            for (int c = 0; c < 3; ++c) {
                m_alarmTable->setItem(r, c, new QTableWidgetItem(QString()));
            }
        }
        return;
    }

    int totalPages = (total + pageSize - 1) / pageSize;
    if (m_alarmPageIndex >= totalPages)
        m_alarmPageIndex = 0;

    int startIndex = m_alarmPageIndex * pageSize;

    for (int r = 0; r < pageSize; ++r) {
        int idx = startIndex + r;
        QTableWidgetItem *typeItem  = new QTableWidgetItem;
        QTableWidgetItem *levelItem = new QTableWidgetItem;
        QTableWidgetItem *timeItem  = new QTableWidgetItem;

        typeItem->setTextAlignment(Qt::AlignCenter);
        levelItem->setTextAlignment(Qt::AlignCenter);
        timeItem->setTextAlignment(Qt::AlignCenter);

        if (idx < total) {
            const AlarmEntity &e = m_alarmCache.at(idx);
            typeItem->setText(alarmTypeToText(e.getAlarmType()));
            levelItem->setText(alarmLevelToText(e.getAlarmLevel()));
            timeItem->setText(e.getAlarmTime().toString("yyyy-MM-dd HH:mm:ss"));
        } else {
            typeItem->setText(QString());
            levelItem->setText(QString());
            timeItem->setText(QString());
        }

        m_alarmTable->setItem(r, 0, typeItem);
        m_alarmTable->setItem(r, 1, levelItem);
        m_alarmTable->setItem(r, 2, timeItem);
    }
}

void RightAlarmPanel::onAlarmPageTimeout()
{
    if (m_alarmCache.isEmpty())
        return;

    const int pageSize = 5;
    int total = m_alarmCache.size();
    int totalPages = (total + pageSize - 1) / pageSize;
    if (totalPages <= 0) totalPages = 1;

    m_alarmPageIndex = (m_alarmPageIndex + 1) % totalPages;
    updateAlarmPage();
}

void RightAlarmPanel::initWin()
{

}



void RightAlarmPanel::onAlarmRaised(int alarmType,
                                    int alarmLevel,
                                    const QString &timeText,
                                    const QString &message)
{
    // 1) 从 Controller 重新拉一遍最新告警，更新分页缓存
    reloadAlarmDataFromController();
    updateAlarmPage();

    // 2) 更新饼图
    reloadPieChartsFromController();

    // 2) 弹出提示框
//    QMessageBox::warning(this,tr("告警"),QStringLiteral("[%1] %2\n%3")
//                             .arg(timeText,
//                              alarmTypeToText(alarmType) + alarmLevelToText(alarmLevel),
//                              message));
    auto *box = new QMessageBox(QMessageBox::Warning,
                                    tr("告警"),
                                QStringLiteral("[%1] %2\n%3")
                                 .arg(timeText,
                                  alarmTypeToText(alarmType) + alarmLevelToText(alarmLevel),
                                  message),
                                  QMessageBox::NoButton,this);
    box->setAttribute(Qt::WA_DeleteOnClose);  // 关闭后自动 delete
    box->setWindowFlag(Qt::Tool);
    box->show();

    QTimer::singleShot(3000, box, &QDialog::accept);
}



void RightAlarmPanel::reloadPieChartsFromController()
{
    if (!m_typePieSeries || !m_levelPieSeries)
        return;

    QMap<int,int> typeCounts;
    QMap<int,int> levelCounts;

    SensorController &ctrl = SensorController::instance();
    QString err;
    if (!ctrl.queryAlarmPieStats(typeCounts, levelCounts, &err)) {
        qDebug() << "[RightAlarmPanel] queryAlarmPieStats failed:" << err;
        return;
    }

    // ===== 饼图 1：告警类型 =====
    m_typePieSeries->clear();
    int totalType = 0;
    for (auto it = typeCounts.cbegin(); it != typeCounts.cend(); ++it) {
        totalType += it.value();
    }

    if (totalType == 0) {
        m_typePieSeries->append(tr("无告警"), 1);
    } else {
        // 固定顺序：1 温度、2 湿度、3 光照，其它归为“其他”
        for (int t : {1, 2, 3}) {
            int cnt = typeCounts.value(t, 0);
            if (cnt > 0) {
//                qDebug()<<alarmTypeToText(t);
                m_typePieSeries->append(alarmTypeToText(t), cnt);
            }
        }
        // 处理可能的“其他类型”
        int otherCnt = 0;
        for (auto it = typeCounts.cbegin(); it != typeCounts.cend(); ++it) {
            if (it.key() != 1 && it.key() != 2 && it.key() != 3) {
                otherCnt += it.value();
            }
        }
        if (otherCnt > 0) {
            m_typePieSeries->append(alarmTypeToText(0), otherCnt);
        }
    }

    // ===== 饼图 2：告警等级 =====
    m_levelPieSeries->clear();
    int totalLevel = 0;
    for (auto it = levelCounts.cbegin(); it != levelCounts.cend(); ++it) {
        totalLevel += it.value();
    }

    if (totalLevel == 0) {
        m_levelPieSeries->append(tr("无告警"), 1);
    } else {
        // 固定顺序：1 一般、2 严重
        for (int lv : {1, 2}) {
            int cnt = levelCounts.value(lv, 0);
            if (cnt > 0&&lv==1) {
//                qDebug()<<alarmLevelToText(lv);
                m_levelPieSeries->append("一般", cnt);
            }else if (cnt > 0&&lv==2) {
                m_levelPieSeries->append("严重", cnt);
            }
        }
    }
    m_typePieSeries->setLabelsVisible(true);
    m_levelPieSeries->setLabelsVisible(true);
}


void RightAlarmPanel::onPieToggleClicked()
{
    if (!m_pieStack || !m_pieToggleBtn)
        return;

    int current = m_pieStack->currentIndex();
    int next = (current == 0) ? 1 : 0;
    m_pieStack->setCurrentIndex(next);

    if (next == 0) {
        // 切回“按类型”
        m_pieToggleBtn->setText(tr("切换显示：按告警等级"));
    } else {
        // 切到“按等级”
        m_pieToggleBtn->setText(tr("切换显示：按告警类型"));
    }
}



