#include "centervideopanel.h"

#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QDebug>
#include <QEvent>
#include <QMouseEvent>

CenterVideoPanel::CenterVideoPanel(QWidget *parent)
    : QWidget(parent)
{
    this->setObjectName("CenterVideoPanel");
    initUi();
    initLayout();
    initConnect();

}

void CenterVideoPanel::initUi()
{
    // 标题栏
    m_titleBar = new QFrame(this);
    m_titleBar->setObjectName("centerTitleBar");

    m_titleLabel = new QLabel(tr("智能机房环境监测系统"), m_titleBar);
    m_titleLabel->setObjectName("titleLabel");

    m_subTitleLabel = new QLabel(
                tr("实时监控 · 多通道视频 · 智能告警"),
                m_titleBar);
    m_subTitleLabel->setObjectName("subTitleLabel");

    QFont titleFont;
    titleFont.setFamily("Microsoft YaHei");
    titleFont.setPointSize(20);      // 标题字号
    titleFont.setBold(true);
    m_titleLabel->setFont(titleFont);

    QFont subFont;
    subFont.setFamily("Microsoft YaHei");
    subFont.setPointSize(11);        // 副标题字号略小
    m_subTitleLabel->setFont(subFont);

    // 视频 4 通道
    m_videoPanel = new QFrame(this);
    m_videoPanel->setObjectName("centerVideo");
    m_videoPanel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    m_channel1 = new QFrame(m_videoPanel);
    m_channel2 = new QFrame(m_videoPanel);
    m_channel3 = new QFrame(m_videoPanel);
    m_channel4 = new QFrame(m_videoPanel);

    m_channel1->setObjectName("videoChannel1");
    m_channel2->setObjectName("videoChannel2");
    m_channel3->setObjectName("videoChannel3");
    m_channel4->setObjectName("videoChannel4");

    m_channel1->installEventFilter(this);
    m_channel2->installEventFilter(this);
    m_channel3->installEventFilter(this);
    m_channel4->installEventFilter(this);

    QLabel *ch1Label = new QLabel(tr("通道 1"), m_channel1);
    QLabel *ch2Label = new QLabel(tr("通道 2"), m_channel2);
    QLabel *ch3Label = new QLabel(tr("通道 3"), m_channel3);
    QLabel *ch4Label = new QLabel(tr("通道 4"), m_channel4);
    ch1Label->setAlignment(Qt::AlignCenter);
    ch2Label->setAlignment(Qt::AlignCenter);
    ch3Label->setAlignment(Qt::AlignCenter);
    ch4Label->setAlignment(Qt::AlignCenter);

    // 在通道中创建视频显示控件
    m_channel1View = new CameraLiveWidget(m_channel1);
    m_channel2View = new CameraLiveWidget(m_channel2);
    m_channel3View = new CameraLiveWidget(m_channel3);
    m_channel4View = new CameraLiveWidget(m_channel4);

    QVBoxLayout *ch1Layout = new QVBoxLayout(m_channel1);
    QVBoxLayout *ch2Layout = new QVBoxLayout(m_channel2);
    QVBoxLayout *ch3Layout = new QVBoxLayout(m_channel3);
    QVBoxLayout *ch4Layout = new QVBoxLayout(m_channel4);

    // 通道1：上面标题，下面预览画面
    ch1Layout->addWidget(ch1Label);
    ch2Layout->addWidget(ch2Label);
    ch3Layout->addWidget(ch3Label);
    ch4Layout->addWidget(ch4Label);
    ch1Layout->addWidget(m_channel1View);
    ch1Layout->setContentsMargins(0,0,0,0);

    QString baseDir = QCoreApplication::applicationDirPath() + "/demovideo";
    QString ch2Video = baseDir + "/save.h264";
    QString ch3Video = baseDir + "/save.h264";
    QString ch4Video = baseDir + "/save.h264";

    m_demoPlayer2 = new MiniPlayWidget(ch2Video, m_channel2);
    m_demoPlayer3 = new MiniPlayWidget(ch3Video, m_channel3);
    m_demoPlayer4 = new MiniPlayWidget(ch4Video, m_channel4);

    // 在2/3/4通道里：上面放摄像头画面，下面放 demo 播放器，
    // 后续也可以用 QStackedLayout 控制谁显示。
    ch2Layout->addWidget(m_channel2View);
    ch2Layout->addWidget(m_demoPlayer2);

    ch3Layout->addWidget(m_channel3View);
    ch3Layout->addWidget(m_demoPlayer3);

    ch4Layout->addWidget(m_channel4View);
    ch4Layout->addWidget(m_demoPlayer4);

    ch1Layout->setContentsMargins(0,0,0,0);
    ch2Layout->setContentsMargins(0,0,0,0);
    ch3Layout->setContentsMargins(0,0,0,0);
    ch4Layout->setContentsMargins(0,0,0,0);

    m_videoGrid = new QGridLayout(m_videoPanel);
    m_videoGrid->setSpacing(8);
    m_videoGrid->setContentsMargins(10, 10, 10, 10);
    m_videoGrid->addWidget(m_channel1, 0, 0);
    m_videoGrid->addWidget(m_channel2, 0, 1);
    m_videoGrid->addWidget(m_channel3, 1, 0);
    m_videoGrid->addWidget(m_channel4, 1, 1);

    m_videoGrid->setRowStretch(0, 1);
    m_videoGrid->setRowStretch(1, 1);
    m_videoGrid->setColumnStretch(0, 1);
    m_videoGrid->setColumnStretch(1, 1);

    m_videoPanel->setMinimumSize(949, 710);

    // ---------- 底部操作按钮区域 ----------
   m_controlPanel = new QFrame(this);
   m_controlPanel->setObjectName("centerControlPanel");

   m_singleChannelBtn = new QToolButton(m_controlPanel);
   m_singleChannelBtn->setObjectName("btnSingleChannel");
//   m_singleChannelBtn->setText(tr("单通道"));
   m_singleChannelBtn->setIcon(QIcon(":/image/icon_single_channel.png"));
   m_singleChannelBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
   m_singleChannelBtn->setAutoRaise(true);

   m_multiChannelBtn = new QToolButton(m_controlPanel);
   m_multiChannelBtn->setObjectName("btnMultiChannel");
//   m_multiChannelBtn->setText(tr("多通道"));
   m_multiChannelBtn->setIcon(QIcon(":/image/icon_multi_channel.png"));
   m_multiChannelBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
   m_multiChannelBtn->setAutoRaise(true);

   m_videoListBtn = new QToolButton(m_controlPanel);
   m_videoListBtn->setObjectName("btnVideoList");
//   m_videoListBtn->setText(tr("单通道"));
   m_videoListBtn->setIcon(QIcon(":/image/icon_video_list.png"));
   m_videoListBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
   m_videoListBtn->setAutoRaise(true);

   m_settingsBtn = new QToolButton(m_controlPanel);
   m_settingsBtn->setObjectName("btnSettings");
//   m_settingsBtn->setText(tr("多通道"));
   m_settingsBtn->setIcon(QIcon(":/image/icon_settings.png"));
   m_settingsBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
   m_settingsBtn->setAutoRaise(true);

   m_singleChannelBtn->setIconSize(QSize(36, 36));
   m_multiChannelBtn->setIconSize(QSize(36, 36));
   m_videoListBtn->setIconSize(QSize(36, 36));
   m_settingsBtn->setIconSize(QSize(36, 36));
}

void CenterVideoPanel::initLayout()
{
    QVBoxLayout *titleLayout = new QVBoxLayout(m_titleBar);
    titleLayout->addWidget(m_titleLabel, 0, Qt::AlignHCenter);
    titleLayout->addWidget(m_subTitleLabel, 0, Qt::AlignHCenter);
    titleLayout->setContentsMargins(16, 8, 16, 8);
    titleLayout->setSpacing(2);

    // 操作区：左侧单/多通道，右侧视频列表/设置
    QHBoxLayout *ctrlLayout = new QHBoxLayout(m_controlPanel);

    QHBoxLayout *leftBtnLayout = new QHBoxLayout;
    leftBtnLayout->addWidget(m_singleChannelBtn);
    leftBtnLayout->addWidget(m_multiChannelBtn);
    leftBtnLayout->setSpacing(8);

    QHBoxLayout *rightBtnLayout = new QHBoxLayout;
    rightBtnLayout->addWidget(m_videoListBtn);
    rightBtnLayout->addWidget(m_settingsBtn);
    rightBtnLayout->setSpacing(8);

    ctrlLayout->addLayout(leftBtnLayout);
    ctrlLayout->addStretch();
    ctrlLayout->addLayout(rightBtnLayout);
    ctrlLayout->setContentsMargins(10, 5, 10, 5);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(m_titleBar,    4 );
    mainLayout->addWidget(m_videoPanel,   16);
    mainLayout->addWidget(m_controlPanel, 4);
    mainLayout->setStretch(0, 0); // m_titleBar
    mainLayout->setStretch(1, 1); // m_videoPanel
    mainLayout->setStretch(2, 0); // m_controlPanel
    mainLayout->setSpacing(8);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    setLayout(mainLayout);
}

void CenterVideoPanel::initConnect()
{
    connect(m_singleChannelBtn,&QToolButton::clicked,
            this,&CenterVideoPanel::onSingleChannelClicked);
    connect(m_multiChannelBtn,&QToolButton::clicked,
            this,&CenterVideoPanel::onMultiChannelClicked);
    connect(m_videoListBtn,&QToolButton::clicked,
            this,&CenterVideoPanel::onVideoListClicked);
    connect(m_settingsBtn,&QToolButton::clicked,
            this,&CenterVideoPanel::onSettingsClicked);
    // 订阅 VideoController 的帧信号
    connect(&VideoController::instance(), &VideoController::frameReady,
            this, [this](int channelNo, const QImage &img){
        switch (channelNo) {
        case 1:
            if (m_channel1View) m_channel1View->onFrame(img);
            break;
        case 2:
            if (m_channel2View) m_channel2View->onFrame(img);
            break;
        case 3:
            if (m_channel3View) m_channel3View->onFrame(img);
            break;
        case 4:
            if (m_channel4View) m_channel4View->onFrame(img);
            break;
        default:
            break;
        }
    });
}

void CenterVideoPanel::onSingleChannelClicked()
{
//    if (m_viewMode == QuadView) {
        switchToSingleChannel(1);  // 默认放大主通道1
//    } else {
//        switchToQuadView();
//    }
}

void CenterVideoPanel::onMultiChannelClicked()
{
    switchToQuadView();
}


void CenterVideoPanel::onVideoListClicked()
{
    emit videoListRequested();
}

void CenterVideoPanel::onSettingsClicked()
{
    qDebug()<<"点击了设置";
    emit settingsRequested();
}



void CenterVideoPanel::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);

    if (!m_videoPanel)
        return;

    int w = m_videoPanel->width();
    if (w <= 0)
        return;

    int targetHeight = static_cast<int>(w * 9.0 / 16.0);
    m_videoPanel->setMinimumHeight(targetHeight);
    m_videoPanel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}


void CenterVideoPanel::startDemoChannels()
{
    const SettingsEntity &s = ConfigManager::instance().settings();
    QVector<int> camList = s.selectedCameraIndexes;
    if (camList.isEmpty() && s.mainCameraIndex >= 0) {
        camList.push_back(s.mainCameraIndex);
    }

    auto updateChannel = [&](int ch,
                             CameraLiveWidget *live,
                             MiniPlayWidget   *demo)
    {
        bool hasRealCam = (ch <= camList.size());

        if (hasRealCam) {
            // 有真实摄像头：只显示直播窗口，隐藏 demo
            if (live) live->setVisible(true);
            if (demo) {
                demo->stop();
                demo->setVisible(false);
            }
        } else {
            // 没摄像头：隐藏直播窗口，只显示 demo
            if (live) live->setVisible(false);
            if (demo) {
                demo->setVisible(true);
                demo->start();
            }
        }
    };

    updateChannel(1, m_channel1View, nullptr);
    updateChannel(2, m_channel2View, m_demoPlayer2);
    updateChannel(3, m_channel3View, m_demoPlayer3);
    updateChannel(4, m_channel4View, m_demoPlayer4);
}


void CenterVideoPanel::stopDemoChannels()
{
    if (m_demoPlayer2) m_demoPlayer2->stop();
    if (m_demoPlayer3) m_demoPlayer3->stop();
    if (m_demoPlayer4) m_demoPlayer4->stop();
}


bool CenterVideoPanel::eventFilter(QObject *watched, QEvent *event)
{
    // 只关心鼠标按下
    if (event->type() == QEvent::MouseButtonPress) {
        auto *me = static_cast<QMouseEvent*>(event);
        if (me->button() != Qt::LeftButton)
            return QWidget::eventFilter(watched, event);

        int channelNo = -1;
        if (watched == m_channel1) channelNo = 1;
        else if (watched == m_channel2) channelNo = 2;
        else if (watched == m_channel3) channelNo = 3;
        else if (watched == m_channel4) channelNo = 4;

        if (channelNo != -1) {
            // 点击通道时的逻辑：
            if (m_viewMode == QuadView) {
                // 四画面 → 切到该通道的单画面
                switchToSingleChannel(channelNo);
            } else {
                // 单画面模式：
                if (channelNo == m_activeChannelNo) {
                    // 点的是当前放大的通道 → 还原成四画面
                    switchToQuadView();
                } else {
                    // 点的是另外一个通道→ 换另一个放大
                    switchToSingleChannel(channelNo);
                }
            }
            return true;
        }
    }

    return QWidget::eventFilter(watched, event);
}

void CenterVideoPanel::switchToSingleChannel(int channelNo)
{
    if (!m_videoGrid)
        return;

    QWidget *target = nullptr;
    switch (channelNo) {
    case 1: target = m_channel1; break;
    case 2: target = m_channel2; break;
    case 3: target = m_channel3; break;
    case 4: target = m_channel4; break;
    default: return;
    }

    // 先把四个都从布局里移除
    m_videoGrid->removeWidget(m_channel1);
    m_videoGrid->removeWidget(m_channel2);
    m_videoGrid->removeWidget(m_channel3);
    m_videoGrid->removeWidget(m_channel4);

    // 其它三个隐藏
    if (m_channel1) m_channel1->setVisible(channelNo == 1);
    if (m_channel2) m_channel2->setVisible(channelNo == 2);
    if (m_channel3) m_channel3->setVisible(channelNo == 3);
    if (m_channel4) m_channel4->setVisible(channelNo == 4);

    // 让目标通道占满整个网格（跨 2 行 2 列）
    m_videoGrid->addWidget(target, 0, 0, 2, 2);

    m_viewMode        = SingleView;
    m_activeChannelNo = channelNo;

    qDebug() << "[CenterVideoPanel] switchToSingleChannel" << channelNo;
}


void CenterVideoPanel::switchToQuadView()
{
    if (!m_videoGrid)
        return;

    // 先把四个通道从布局移除
    m_videoGrid->removeWidget(m_channel1);
    m_videoGrid->removeWidget(m_channel2);
    m_videoGrid->removeWidget(m_channel3);
    m_videoGrid->removeWidget(m_channel4);

    // 再按 2x2 的方式加回去，并确保全部可见
    if (m_channel1) {
        m_videoGrid->addWidget(m_channel1, 0, 0);
        m_channel1->setVisible(true);
    }
    if (m_channel2) {
        m_videoGrid->addWidget(m_channel2, 0, 1);
        m_channel2->setVisible(true);
    }
    if (m_channel3) {
        m_videoGrid->addWidget(m_channel3, 1, 0);
        m_channel3->setVisible(true);
    }
    if (m_channel4) {
        m_videoGrid->addWidget(m_channel4, 1, 1);
        m_channel4->setVisible(true);
    }

    m_viewMode        = QuadView;
    m_activeChannelNo = 1;

    qDebug() << "[CenterVideoPanel] switchToQuadView";
}


CenterVideoPanel::~CenterVideoPanel()
{
    stopDemoChannels();
}

