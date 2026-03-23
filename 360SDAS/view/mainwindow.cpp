#include "mainwindow.h"
#include "settingswindow.h"
#include "videorecordwindow.h"
#include "featurerecordwindow.h"
#include "drivemodelwindow.h"
#include "reversemodelwindow.h"
#include "aerialmodelwindow.h"
#include "loginwindow.h"
#include "ui_mainwindow.h"
#include "TcpClient/socketconnect.h"
#include "TcpClient/readthread.h"
#include "TcpClient/writethread.h"
#include "TcpClient/protocol_decoder.h"
#include <QScreen>
#include <QMessageBox>
#include <QCloseEvent>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    settingsWindow(nullptr),
    videoRecordWindow(nullptr),
    featureRecordWindow(nullptr),
    driveModelWindow(nullptr),
    reverseModelWindow(nullptr),
    aerialModelWindow(nullptr),
    currentUserId(0)
{
    ui->setupUi(this);

    // 设置窗口固定大小
    this->setFixedSize(1366, 768);

    // 窗口居中（在 show 之前设置）
    QScreen* screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->availableGeometry();
    int x = (screenGeometry.width() - this->width()) / 2;
    int y = (screenGeometry.height() - this->height()) / 2;
    this->move(x, y);

    // 初始化页面
    initPages();

    // 设置用户标签为"未登录"
    updateUserLabel("");

    // 设置默认选中项（系统设置）
    ui->navListWidget->setCurrentRow(5);
    ui->stackedWidget->setCurrentIndex(5);

    // 连接信号槽
    setupConnections();
}

MainWindow::~MainWindow()
{
    if (settingsWindow) {
        delete settingsWindow;
    }
    if (videoRecordWindow) {
        delete videoRecordWindow;
    }
    if (featureRecordWindow) {
        delete featureRecordWindow;
    }
    if (driveModelWindow) {
        delete driveModelWindow;
    }
    if (reverseModelWindow) {
        delete reverseModelWindow;
    }
    if (aerialModelWindow) {
        delete aerialModelWindow;
    }
    delete ui;
}

void MainWindow::initPages()
{
    // 创建视频回放页面（第一个界面）
    videoRecordWindow = new VideoRecordWindow(ui->stackedWidget);

    // 删除原来的空页面
    QWidget* oldVideoPage = ui->stackedWidget->widget(0);
    if (oldVideoPage) {
        delete oldVideoPage;
    }

    // 直接添加 VideoRecordWindow 到 stackedWidget
    ui->stackedWidget->insertWidget(0, videoRecordWindow);

    // 创建特征回放页面（第五个界面）
    featureRecordWindow = new FeatureRecordWindow(ui->stackedWidget);

    // 删除原来的空页面
    QWidget* oldFeaturePage = ui->stackedWidget->widget(4);
    if (oldFeaturePage) {
        delete oldFeaturePage;
    }

    // 直接添加 FeatureRecordWindow 到 stackedWidget
    ui->stackedWidget->insertWidget(4, featureRecordWindow);

    // 创建行车模式页面（第二个界面）
    driveModelWindow = new DriveModelWindow(ui->stackedWidget);

    // 删除原来的空页面
    QWidget* oldDrivePage = ui->stackedWidget->widget(1);
    if (oldDrivePage) {
        delete oldDrivePage;
    }

    // 直接添加 DriveModelWindow 到 stackedWidget
    ui->stackedWidget->insertWidget(1, driveModelWindow);

    // 创建倒车模式页面（第三个界面）
    reverseModelWindow = new ReverseModelWindow(ui->stackedWidget);

    // 删除原来的空页面
    QWidget* oldReversePage = ui->stackedWidget->widget(2);
    if (oldReversePage) {
        delete oldReversePage;
    }

    // 直接添加 ReverseModelWindow 到 stackedWidget
    ui->stackedWidget->insertWidget(2, reverseModelWindow);

    // 创建鸟瞰模式页面（第四个界面）
    aerialModelWindow = new AerialModelWindow(ui->stackedWidget);

    // 删除原来的空页面
    QWidget* oldAerialPage = ui->stackedWidget->widget(3);
    if (oldAerialPage) {
        delete oldAerialPage;
    }

    // 直接添加 AerialModelWindow 到 stackedWidget
    ui->stackedWidget->insertWidget(3, aerialModelWindow);

    // 创建系统设置页面（参考 SmartSPS 模式）
    settingsWindow = new SettingsWindow(ui->stackedWidget);

    // 删除原来的空页面
    QWidget* oldPage = ui->stackedWidget->widget(5);
    if (oldPage) {
        delete oldPage;
    }

    // 直接添加 SettingsWindow 到 stackedWidget
    ui->stackedWidget->insertWidget(5, settingsWindow);

    // 连接设置界面保存按钮
    connect(settingsWindow, &SettingsWindow::saveButtonClicked,
            this, &MainWindow::onSettingsSaveClicked);
}

void MainWindow::initTcpThreads()
{
    // 获取读写线程单例
    ReadThread* readThread = ReadThread::getInstance();
    WriteThread* writeThread = WriteThread::getInstance();

    // 设置 socketfd
    readThread->setSocketfd(SocketConnect::getInstance()->getSocketfd());
    writeThread->setSocketfd(SocketConnect::getInstance()->getSocketfd());

    // 连接读线程的数据接收信号到协议解码器
    connect(readThread, &ReadThread::dataReceived, ProtocolDecoder::getInstance(), [](const QByteArray& data) {
        ProtocolShared::DecodedPacket packet;
        // 注意：分片包在未收集齐之前会返回 false，这并非错误
        // ProtocolDecoder 内部已有详细的报错日志
        ProtocolDecoder::getInstance()->decode(data, packet);
    }, Qt::QueuedConnection);

    // 启动读线程
    readThread->startReading();

    // 启动写线程
    writeThread->startWriting();

    qDebug() << "[系统界面][主窗口][信息] TCP 读写线程初始化完成";
}

void MainWindow::setupConnections()
{
    // 导航列表项改变时切换右侧内容
    connect(ui->navListWidget, &QListWidget::currentRowChanged,
            this, &MainWindow::onNavItemChanged);

    // 退出按钮
    connect(ui->exitButton, &QPushButton::clicked,
            this, &MainWindow::onExitButtonClicked);

    // 连接倒车模式窗口的菜单显示/隐藏信号
    if (reverseModelWindow) {
        connect(reverseModelWindow, &ReverseModelWindow::menuVisibilityChanged,
                this, [this](bool visible) {
            if (ui->leftNavContainer) {
                ui->leftNavContainer->setVisible(visible);
            }
        });
    }
}

void MainWindow::onNavItemChanged(int currentRow)
{
    // 切换到对应的页面
    if (currentRow >= 0 && currentRow < ui->stackedWidget->count()) {
        ui->stackedWidget->setCurrentIndex(currentRow);
    }
}

void MainWindow::onExitButtonClicked()
{
    // 显示确认退出弹窗
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "退出确认",
        "确定要退出系统吗？",
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply == QMessageBox::Yes) {
        // 用户选择确定，关闭窗口
        this->close();
    }
    // 用户选择取消，不做任何操作，留在主界面
}

void MainWindow::onSettingsSaveClicked()
{
    // 通过 get 接口从设置界面获取配置
    QString serverIP = settingsWindow->getServerIP();
    int serverPort = settingsWindow->getServerPort();

    // 设置服务器 IP 和端口
    SocketConnect::getInstance()->setServerIP(serverIP.toStdString());
    SocketConnect::getInstance()->setServerPort(serverPort);

    // 尝试连接到服务器
    SocketConnect::getInstance()->createConnect();

    // 检查连接结果
    if (SocketConnect::getInstance()->isConnected()) {
        // 连接成功
        QMessageBox::information(this, "连接状态", "连接成功");

        // 初始化 TCP 读写线程
        initTcpThreads();

        // 保存配置到文件（只有连接成功才保存）
        settingsWindow->saveSettingsToFile();

        // 继续执行原有逻辑
        // 隐藏主窗口
        this->hide();

        // 创建并显示独立的登录窗口（不使用父窗口）
        LoginWindow *loginWindow = new LoginWindow();
        loginWindow->setAttribute(Qt::WA_DeleteOnClose);
        loginWindow->resize(500, 450);

        // 连接返回主窗口信号
        connect(loginWindow, &LoginWindow::backToMainWindow, this, [this](const QString& phoneNumber, int32_t userId) {
            this->show();
            if (!phoneNumber.isEmpty()) {
                // 登录成功，保存 user_id
                currentUserId = userId;
                // 更新用户标签为手机号后四位
                updateUserLabel(phoneNumber);
                // 设置行车模式的 user_id
                if (driveModelWindow) {
                    driveModelWindow->setUserId(userId);
                }
                // 设置倒车模式的 user_id
                if (reverseModelWindow) {
                    reverseModelWindow->setUserId(userId);
                }
                // 设置鸟瞰模式的 user_id
                if (aerialModelWindow) {
                    aerialModelWindow->setUserId(userId);
                }
                // 设置特征回放模式的 user_id
                if (featureRecordWindow) {
                    featureRecordWindow->setUserId(userId);
                }
                // 设置视频回放模式的 user_id
                if (videoRecordWindow) {
                    videoRecordWindow->setUserId(userId);
                }
            }
        });

        loginWindow->show();
    } else {
        // 连接失败
        QMessageBox::critical(this, "连接状态", "连接失败");
        // 不保存配置，不继续后续逻辑
    }
}

void MainWindow::cleanup()
{
    qDebug() << "[系统界面][主窗口][信息] 正在启动程序退出清理程序...";

    // 强制停止所有录像任务并保存文件
    qDebug() << "[视频播放][信息] 正在强制停止所有录像任务并保存文件...";

    // 停止读线程（会关闭 socket，让 read() 返回并退出）
    ReadThread::getInstance()->stopReading();

    // 停止写线程
    WriteThread::getInstance()->stopWriting();

    // 关闭 socket 连接
    SocketConnect::getInstance()->Close();

    qDebug() << "[网络通信][信息] 正在断开服务器连接并回收线程资源...";

    qDebug() << "[系统界面][主窗口][信息] 资源回收完毕，程序安全退出。";
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    qDebug() << "[系统界面][主窗口][信息] 收到关闭窗口请求";

    // 清理资源
    cleanup();

    // 接受关闭事件
    event->accept();

    qDebug() << "[系统界面][主窗口][信息] 主窗口已关闭";
}

void MainWindow::updateUserLabel(const QString& phoneNumber)
{
    if (phoneNumber.isEmpty()) {
        // 未登录状态
        ui->userLabel->setText("未登录");
    } else {
        // 登录状态，显示手机号后四位
        QString lastFourDigits = phoneNumber.right(4);
        ui->userLabel->setText(lastFourDigits);
    }
}


