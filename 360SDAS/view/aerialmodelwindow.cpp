#include "aerialmodelwindow.h"
#include "ui_aerialmodelwindow.h"
#include <QDebug>
#include <QShowEvent>
#include <QHideEvent>

AerialModelWindow::AerialModelWindow(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::AerialModelWindow)
{
    ui->setupUi(this);

    // 注册双路视频播放器（鸟瞰视角模式）
    videoPlayerId = VideoPlayerManager::getInstance()->registerDualPlayer(
        "Video/模拟鸟瞰左.mp4",
        "Video/模拟鸟瞰右.mp4",
        true
    );

    if (videoPlayerId == -1) {
        qWarning() << "[系统界面][鸟瞰模式][错误] 鸟瞰模式双路视频播放器注册失败";
        return;
    }

    // 设置录像路径
    VideoPlayerManager::getInstance()->setRecordPath(videoPlayerId, "RecordSave/AerialModel/");

    // 开启录像（每300帧约10秒自动保存）
    VideoPlayerManager::getInstance()->setRecording(videoPlayerId, true);

    // 连接帧就绪信号
    connect(VideoPlayerManager::getInstance(), &VideoPlayerManager::frameReady,
            this, &AerialModelWindow::onFrameReady);

    qDebug() << "[系统界面][鸟瞰模式][信息] 鸟瞰流已注册：双路拼接 + 自动录像（保存路径：RecordSave/AerialModel/）";
    qDebug() << "[系统界面][鸟瞰模式][信息] 鸟瞰模式已激活：双视频流模式";
}

AerialModelWindow::~AerialModelWindow()
{
    // 停止录像
    VideoPlayerManager::getInstance()->setRecording(videoPlayerId, false);

    // 停止播放器
    VideoPlayerManager::getInstance()->stopPlayer(videoPlayerId);

    // 注销播放器
    VideoPlayerManager::getInstance()->unregisterPlayer(videoPlayerId);

    qDebug() << "[系统界面][鸟瞰模式][信息] 鸟瞰模式已关闭：停止录像、释放资源";
    delete ui;
}

void AerialModelWindow::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);

    // 重新连接帧信号，恢复 UI 渲染
    connect(VideoPlayerManager::getInstance(), &VideoPlayerManager::frameReady,
            this, &AerialModelWindow::onFrameReady);

    // 启动播放器
    if (videoPlayerId >= 0) {
        VideoPlayerManager::getInstance()->startPlayer(videoPlayerId);
    }

    qDebug() << "[系统界面][鸟瞰模式][信息] 鸟瞰视频开始播放：双视频流已启动";
}

void AerialModelWindow::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);

    // 隐藏时不停止播放，视频在后台继续运行
    // 按照行车记录仪逻辑：断开 UI 渲染信号，但保持后台播放和录像
    // 这样即使切换到其他界面，鸟瞰模式仍会在后台持续录像
    disconnect(VideoPlayerManager::getInstance(), &VideoPlayerManager::frameReady,
               this, &AerialModelWindow::onFrameReady);

    qDebug() << "[系统界面][鸟瞰模式][信息] 鸟瞰模式隐藏：后台继续播放和录像";
}

void AerialModelWindow::onFrameReady(int playerId, const QImage& frame, int currentFrame, int totalFrames)
{
    Q_UNUSED(currentFrame);
    Q_UNUSED(totalFrames);

    if (playerId != videoPlayerId) {
        return;
    }

    if (frame.isNull()) {
        return;
    }

    // 缩放并显示在 videoLabel 上
    ui->videoLabel->setPixmap(QPixmap::fromImage(frame).scaled(
        ui->videoLabel->size(),
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
    ));
}

void AerialModelWindow::setUserId(int32_t userId)
{
    // 设置播放器的 user_id（方案2：在设置userId时立即更新）
    if (videoPlayerId >= 0) {
        VideoPlayerManager::getInstance()->setUserId(videoPlayerId, userId);
    }

    qDebug() << "[系统界面][鸟瞰模式][信息] 鸟瞰模式设置用户 ID:" << userId;
}
