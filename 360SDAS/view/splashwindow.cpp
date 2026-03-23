#include "splashwindow.h"
#include "ui_splashwindow.h"
#include "media/videoplayermanager.h"
#include <QMessageBox>
#include <QScreen>

SplashWindow::SplashWindow(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::SplashWindow),
    videoPlayerId(-1),
    frameCount(0)
{
    ui->setupUi(this);

    // 设置窗口固定大小
    this->setFixedSize(1024, 576);

    // 设置无边框窗口
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);

    // 窗口居中（在 show 之前设置）
    QScreen* screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->availableGeometry();
    int x = (screenGeometry.width() - this->width()) / 2;
    int y = (screenGeometry.height() - this->height()) / 2;
    this->move(x, y);

    // 注册视频播放器（使用开机动画）
    videoPlayerId = VideoPlayerManager::getInstance()->registerPlayer("Video/开机动画.mp4", false);

    if (videoPlayerId < 0) {
        QMessageBox::critical(this, "错误", "无法打开开机动画视频文件！");
        return;
    }

    // 连接帧准备好信号
    connect(VideoPlayerManager::getInstance(), &VideoPlayerManager::frameReady,
            this, &SplashWindow::onFrameReady);

    // 开始播放
    VideoPlayerManager::getInstance()->startPlayer(videoPlayerId);
}

SplashWindow::~SplashWindow()
{
    if (videoPlayerId >= 0) {
        VideoPlayerManager::getInstance()->stopPlayer(videoPlayerId);
        VideoPlayerManager::getInstance()->unregisterPlayer(videoPlayerId);
    }
    delete ui;
}

void SplashWindow::onFrameReady(int playerId, const QImage& frame, int currentFrame, int totalFrames)
{
    Q_UNUSED(currentFrame);
    Q_UNUSED(totalFrames);

    // 只处理自己播放器的帧
    if (playerId == videoPlayerId) {
        // 显示在标签上
        ui->videoLabel->setPixmap(QPixmap::fromImage(frame));

        // 帧计数器递增
        frameCount++;

        // 达到50帧后自动结束
        if (frameCount >= MAX_FRAMES) {
            VideoPlayerManager::getInstance()->stopPlayer(videoPlayerId);

            // 发射完成信号，通知主程序
            emit finished();

            // 关闭启动窗口
            this->close();
        }
    }
}

