#include "maindashboardwidget.h"


#include <QHBoxLayout>
#include <QFile>

MainDashboardWidget::MainDashboardWidget(QWidget *parent)
    : QWidget(parent)
{
    this->setObjectName("MainDashboardWidget");
    setAttribute(Qt::WA_DeleteOnClose,true);
    initUi();
    initLayout();
    applyStyle();
    initConnect();
    QPixmap pix(":/image/background.png");
    pix = pix.scaled(this->size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

    QPalette pal = this->palette();
    pal.setBrush(QPalette::Window, QBrush(pix));
    this->setPalette(pal);

    this->setAutoFillBackground(true);
    setWindowTitle(tr("智能机房环境监测系统 - 主界面"));
    resize(1280, 720);

    SensorController::instance().start();

    //启动主摄像头通道
    VideoController::instance().startMainChannel();
     m_centerPanel->startDemoChannels();

}

void MainDashboardWidget::initUi()
{
    m_leftPanel   = new LeftEnvPanel(this);
    m_centerPanel = new CenterVideoPanel(this);
    m_rightPanel  = new RightAlarmPanel(this);
}

void MainDashboardWidget::initLayout()
{

    QHBoxLayout *mainLayout = new QHBoxLayout(this);

   // 左 2 ： 中 5 ： 右 2
   mainLayout->addWidget(m_leftPanel,   3);
   mainLayout->addWidget(m_centerPanel,10);

   mainLayout->addWidget(m_rightPanel, 3);

   mainLayout->setSpacing(12);
   mainLayout->setContentsMargins(16, 12, 16, 12);

   setLayout(mainLayout);
}

void MainDashboardWidget::applyStyle()
{
    QFile f(":/qss/maindashboard.qss");
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString qss = QString::fromUtf8(f.readAll());
        this->setStyleSheet(qss);
    }
}

void MainDashboardWidget::initConnect()
{
    connect(m_centerPanel, &CenterVideoPanel::settingsRequested,
            this, &MainDashboardWidget::onSettingsRequested);
    // 视频列表按钮 -> 先做登录验证
   connect(m_centerPanel, &CenterVideoPanel::videoListRequested,
           this, &MainDashboardWidget::onVideoListRequested);

}

void MainDashboardWidget::onSettingsRequested()
{
    SettingsController &ctrl = SettingsController::instance();

    // 先加载当前配置
    SettingsEntity current = ctrl.loadSettings();

    SettingsDialog dlg(this);
    dlg.setSettings(current);

    qDebug() << "Config loaded:" << ctrl.isConfigLoaded()
             << ", configured:" << ctrl.isConfigured();


    // 建立信号连接
    QObject::connect(&dlg, &SettingsDialog::saveRequested,
                     &ctrl, &SettingsController::handleSaveRequested);

    QObject::connect(&ctrl, &SettingsController::settingsSaveFailed,
                     &dlg, [&dlg](const QString &msg){
        dlg.showErrorMessage(msg);
    });
    QObject::connect(&ctrl, &SettingsController::settingsSaved,
                     &dlg, [this, &dlg, current](){
        SensorController::instance().reloadFromConfig();

        dlg.accept();
        // 1. 读最新配置
        const SettingsEntity &newSettings = ConfigManager::instance().settings();

        // 2. 判断摄像头是否有变化
        bool cameraChanged = (newSettings.mainCameraIndex != current.mainCameraIndex
                           || newSettings.selectedCameraIndexes != current.selectedCameraIndexes);

        if (cameraChanged) {
            // === 摄像头配置变了：提示 + 延时自动重启 ===
            QMessageBox::information(
                this,
                tr("设置已保存"),
                tr("摄像头配置已更新，程序将在短暂延时后自动重启以使设置生效。")
            );

            // 延时 1.5 秒自动重启
            QTimer::singleShot(1500, this, [](){
                QString appPath = QCoreApplication::applicationFilePath();
                QStringList args = QCoreApplication::arguments();

                QProcess::startDetached(appPath, args);

                // 再退出当前进程（
                qApp->quit();
            });
        } else {
            // === 摄像头没变：其他配置实时生效，不重启 ===
            QMessageBox::information(
                this,
                tr("设置已保存"),
                tr("设置已保存并立即生效（无需重启程序）。")
            );
        }
    });


    dlg.exec();


}

void MainDashboardWidget::onVideoListRequested()
{
    AuthController &auth = AuthController::instance();

    // 第一次要循环进入登录界面（例如注册完要重新登录）
    while (!auth.isLoggedIn())
    {
        // 1) 打开登录界面
        LoginWidget loginDlg(this);
        int ret = loginDlg.exec();

        if (ret == QDialog::Accepted) {
            // --- 登录成功 ---
            qDebug() << "登录成功";
            break;
        }
        else {
            if (!loginDlg.wantRegister()) {
                return;   // 直接返回主界面，不打开注册、不再弹登录
            }
            // --- 用户没有登录 ---
            // ret == QDialog::Rejected：用户点击注册
            // 打开注册界面：
            RegisterWidget regDlg(this);
            int regRet = regDlg.exec();

            if (regRet == QDialog::Accepted) {
                // 注册成功 → 再回到登录界面继续 while 循环
                continue;
            } else if(regDlg.wantLogin()){
                // 取消注册 → 回到登录界面继续 while 循环
                continue;
            }else {
                return;
            }
        }
    }

    QString userName = auth.currentUserName();   // 假设你有这两个接口
    QString nickName = auth.currentNickname();   // 没有就先写死或留空
    if (!m_playbackWindow) {
       m_playbackWindow = new PlaybackWindow(nullptr); // 顶级窗口
       // 连接信号：回放页 → 主界面
       connect(m_playbackWindow, &PlaybackWindow::backToMainRequested,
               this, &MainDashboardWidget::onPlaybackBackToMain);
       connect(m_playbackWindow, &PlaybackWindow::logoutRequested,
               this, &MainDashboardWidget::onPlaybackLogout);
    }

    // 和主界面同样大小/位置
    m_playbackWindow->setInitialGeometry(this->geometry());
    m_playbackWindow->setCurrentUser(userName, nickName);

    // 显示回放窗口，隐藏主界面（但不停止任何线程）
    m_playbackWindow->show();
    m_playbackWindow->raise();
    m_playbackWindow->activateWindow();
    this->hide();
}


void MainDashboardWidget::onPlaybackBackToMain()
{
    // 只显示主界面，不动任何控制器线程
    this->show();
    this->raise();
    this->activateWindow();

    if (m_playbackWindow) {
        m_playbackWindow->hide();
    }
}

void MainDashboardWidget::onPlaybackLogout()
{
    AuthController &auth = AuthController::instance();
    auth.logout();  // 清空当前登录用户

    if (m_playbackWindow) {
        // 先关，再让 Qt 异步删除，指针置空
        m_playbackWindow->close();
        m_playbackWindow->deleteLater();
        m_playbackWindow = nullptr;
    }

    // 回到主界面
    this->show();
    this->raise();
    this->activateWindow();
}


void MainDashboardWidget::closeEvent(QCloseEvent *event)
{


//    qDebug()<<"关闭窗口";
//    // 先停摄像头和录像线程
//    VideoController::instance().stopMainChannel();
//    SensorController::instance().stop();
    event->accept();
    //QWidget::closeEvent(event);
}


