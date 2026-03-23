#include "reversemodelwindow.h"
#include "ui_reversemodelwindow.h"
#include <QDebug>

ReverseModelWindow::ReverseModelWindow(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ReverseModelWindow)
{
    ui->setupUi(this);

    // 注册倒车视频播放器
    videoPlayerId = VideoPlayerManager::getInstance()->registerPlayer("Video/车库视频.mp4", true);
    if (videoPlayerId == -1) {
        qWarning() << "[系统界面][倒车模式][错误] 倒车视频播放器注册失败";
        return;
    }

    // 设置倒车模式
    VideoPlayerManager::getInstance()->setReverseMode(videoPlayerId, true);

    // 关闭车辆检测和红绿灯检测
    VideoPlayerManager::getInstance()->setCarDetect(videoPlayerId, false);
    VideoPlayerManager::getInstance()->setLightDetect(videoPlayerId, false);

    // 设置录像路径
    VideoPlayerManager::getInstance()->setRecordPath(videoPlayerId, "RecordSave/ReverseModel/");

    // 开启录像
    VideoPlayerManager::getInstance()->setRecording(videoPlayerId, true);

    // 连接帧就绪信号
    connect(VideoPlayerManager::getInstance(), &VideoPlayerManager::frameReady,
            this, &ReverseModelWindow::onFrameReady);

    // 连接显示菜单按钮
    connect(ui->btnShowMenu, &QPushButton::clicked, this, [this]() {
        emit menuVisibilityChanged(true);
    });

    // 连接隐藏菜单按钮
    connect(ui->btnHideMenu, &QPushButton::clicked, this, [this]() {
        emit menuVisibilityChanged(false);
    });

    qDebug() << "[系统界面][倒车模式][信息] 倒车流已注册：倒车辅助 + 障碍物检测 + 自动录像（保存路径：RecordSave/ReverseModel/）";
    qDebug() << "[系统界面][倒车模式][信息] 倒车模式已激活：单视频流模式";
}

ReverseModelWindow::~ReverseModelWindow()
{
    // 停止录像
    VideoPlayerManager::getInstance()->setRecording(videoPlayerId, false);

    // 停止播放器
    VideoPlayerManager::getInstance()->stopPlayer(videoPlayerId);

    // 注销播放器
    VideoPlayerManager::getInstance()->unregisterPlayer(videoPlayerId);

    qDebug() << "[系统界面][倒车模式][信息] 倒车模式已关闭：停止录像、关闭检测、释放资源";
    delete ui;
}

void ReverseModelWindow::onFrameReady(int playerId, const QImage& frame, int currentFrame, int totalFrames)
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

void ReverseModelWindow::setUserId(int32_t userId)
{
    // 设置播放器的 user_id（方案2：在设置userId时立即更新）
    if (videoPlayerId >= 0) {
        VideoPlayerManager::getInstance()->setUserId(videoPlayerId, userId);
    }

    qDebug() << "[系统界面][倒车模式][信息] 倒车模式设置用户 ID:" << userId;
}

void ReverseModelWindow::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);

    // 重新连接帧信号，恢复 UI 渲染
    connect(VideoPlayerManager::getInstance(), &VideoPlayerManager::frameReady,
            this, &ReverseModelWindow::onFrameReady);

    // 启动播放器
    if (videoPlayerId >= 0) {
        VideoPlayerManager::getInstance()->startPlayer(videoPlayerId);
    }

    // 窗口显示时隐藏菜单
    emit menuVisibilityChanged(false);

    qDebug() << "[系统界面][倒车模式][信息] 倒车视频开始播放：单视频流已启动";
}

void ReverseModelWindow::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);

    // 隐藏时不停止播放，视频在后台继续运行
    // 按照行车记录仪逻辑：断开 UI 渲染信号，但保持后台播放和录像
    // 这样即使切换到其他界面，倒车模式仍会在后台持续录像
    disconnect(VideoPlayerManager::getInstance(), &VideoPlayerManager::frameReady,
               this, &ReverseModelWindow::onFrameReady);

    // 窗口隐藏时恢复菜单
    emit menuVisibilityChanged(true);

    qDebug() << "[系统界面][倒车模式][信息] 倒车模式隐藏：后台继续播放和录像";
}
