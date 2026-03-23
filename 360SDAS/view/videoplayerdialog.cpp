#include "videoplayerdialog.h"
#include "ui_videoplayerdialog.h"
#include "../media/videoplayermanager.h"
#include "TcpClient/socketconnect.h"
#include "TcpClient/writethread.h"
#include "TcpClient/protocol_decoder.h"
#include "TcpClient/protocol_body.h"
#include <QMessageBox>
#include <QBuffer>
#include <QDateTime>
#include <QTimer>

VideoPlayerDialog::VideoPlayerDialog(const QString& videoPath, int videoId, const QString& videoName,
                                       double startSeconds, int totalFrames, int32_t userId, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::VideoPlayerDialog)
    , videoPath_(videoPath)
    , videoId_(videoId)
    , videoName_(videoName)
    , startSeconds_(startSeconds)
    , startFrame_(0)
    , totalFrames_(totalFrames)
    , currentFrame_(0)
    , playerId_(-1)
    , isPlaying_(false)
    , isSeeking_(false)
    , fps_(30.0)
    , userId_(userId)
{
    ui->setupUi(this);
    initUI();

    setWindowTitle("播放: " + videoName_);
    setStyleSheet("QDialog { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #87CEEB, stop:1 #ADD8E6); }");

    // 注册播放器
    playerId_ = VideoPlayerManager::getInstance()->registerPlayer(videoPath_, false);
    if (playerId_ < 0) {
        QMessageBox::critical(this, "错误", "无法打开视频文件");
        return;
    }

    // 获取视频信息
    if (totalFrames_ <= 0) {
        totalFrames_ = VideoPlayerManager::getInstance()->getTotalFrames(playerId_);
    }

    // 获取帧率
    if (playerId_ >= 0) {
        VideoPlayer* player = VideoPlayerManager::getInstance()->getPlayer(playerId_);
        if (player && player->capture) {
            fps_ = player->capture->get(cv::CAP_PROP_FPS);
            if (fps_ <= 0) fps_ = 30.0;
        }
    }

    // 设置进度条范围
    ui->progressSlider->setRange(0, totalFrames_);

    // 连接信号
    connect(VideoPlayerManager::getInstance(), &VideoPlayerManager::frameReady,
            this, &VideoPlayerDialog::onFrameReady);

    connect(ui->playPauseBtn, &QPushButton::clicked, this, &VideoPlayerDialog::onPlayPauseClicked);
    connect(ui->speedCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &VideoPlayerDialog::onSpeedChanged);
    connect(ui->screenshotBtn, &QPushButton::clicked, this, &VideoPlayerDialog::onScreenshotClicked);
    connect(ui->progressSlider, &QSlider::sliderPressed, this, &VideoPlayerDialog::onSliderPressed);
    connect(ui->progressSlider, &QSlider::sliderReleased, this, &VideoPlayerDialog::onSliderReleased);
    connect(ui->progressSlider, &QSlider::valueChanged, this, &VideoPlayerDialog::onSliderValueChanged);

    // 更新时间标签
    updateTimeLabels(currentFrame_, totalFrames_);
}

VideoPlayerDialog::~VideoPlayerDialog()
{
    if (playerId_ >= 0) {
        VideoPlayerManager::getInstance()->unregisterPlayer(playerId_);
    }
    delete ui;
}

void VideoPlayerDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);

    // 使用异步寻帧机制：延迟 300ms 后执行跳转
    // 给窗口布局计算和视频解码器留出足够的响应时间
    QTimer::singleShot(300, this, [this]() {
        // 保护：如果 totalFrames_ 为 0（刚写完的文件），尝试读取一帧激活解码器
        if (totalFrames_ <= 0) {
            VideoPlayer* player = VideoPlayerManager::getInstance()->getPlayer(playerId_);
            if (player && player->capture && player->capture->isOpened()) {
                // 通过 Manager 接口读取一帧（确保互斥锁生效）
                QImage tempFrame;
                VideoPlayerManager::getInstance()->getCurrentFrame(playerId_, tempFrame);
                // 重新获取总帧数
                totalFrames_ = VideoPlayerManager::getInstance()->getTotalFrames(playerId_);
                if (totalFrames_ > 0) {
                    ui->progressSlider->setRange(0, totalFrames_);
                    qDebug() << "[视频播放] 激活解码器后获取总帧数:" << totalFrames_;
                }
            }
        }

        // 根据真实的 fps_ 计算起始帧
        if (startSeconds_ > 0) {
            qDebug() << "[视频播放] 断点续播开始: startSeconds_=" << startSeconds_
                     << ", fps_=" << fps_ << ", totalFrames_=" << totalFrames_;

            startFrame_ = static_cast<int>(startSeconds_ * fps_);

            qDebug() << "[视频播放] 计算得到 startFrame_=" << startFrame_;

            // 确保帧数在有效范围内
            if (totalFrames_ > 0 && startFrame_ >= totalFrames_) {
                startFrame_ = 0;
                qDebug() << "[视频播放] startFrame_ 超出范围，重置为 0";
            }

            if (startFrame_ > 0) {
                qDebug() << "[视频播放] 准备跳转到帧:" << startFrame_;

                // 规范化跳转：统一使用 Manager 接口
                bool seekSuccess = VideoPlayerManager::getInstance()->setPosFrames(playerId_, startFrame_);

                qDebug() << "[视频播放] setPosFrames 返回:" << seekSuccess;

                if (seekSuccess) {
                    // 立即同步变量
                    currentFrame_ = startFrame_;
                    ui->progressSlider->setValue(currentFrame_);

                    qDebug() << "[视频播放] 同步变量: currentFrame_=" << currentFrame_;

                    // 捕获首帧：复用 Manager 现有的 getCurrentFrame 接口
                    QImage frame;
                    if (VideoPlayerManager::getInstance()->getCurrentFrame(playerId_, frame)) {
                        qDebug() << "[视频播放] getCurrentFrame 成功，frame size=" << frame.size();

                        // 解决 0 尺寸缩放：如果宽度 < 100，使用默认尺寸
                        QSize displaySize = ui->videoLabel->size();
                        if (displaySize.width() < 100) {
                            displaySize = QSize(880, 500);
                            qDebug() << "[视频播放] 使用默认缩放尺寸 880x500";
                        }

                        QPixmap pixmap = QPixmap::fromImage(frame).scaled(
                            displaySize, Qt::KeepAspectRatio, Qt::SmoothTransformation
                        );
                        ui->videoLabel->setPixmap(pixmap);

                        updateTimeLabels(currentFrame_, totalFrames_);

                        qDebug() << "[视频播放] 断点续播成功: 目标秒数" << startSeconds_
                                 << ", 换算帧数" << startFrame_
                                 << ", 总帧数" << totalFrames_;
                    } else {
                        qWarning() << "[视频播放] 跳转后无法读取当前帧";
                    }
                } else {
                    qWarning() << "[视频播放] 跳转完全失败，将从视频开头播放";
                }
            } else {
                qDebug() << "[视频播放] startFrame_ 为 0，跳过断点续播，从头开始播放";
            }
        } else {
            qDebug() << "[视频播放] startSeconds_ 为 0，从头开始播放";
        }
    });
}

void VideoPlayerDialog::closeEvent(QCloseEvent *event)
{
    // 保存播放进度
    if (playerId_ >= 0) {
        uploadPlayRecord(currentFrame_, totalFrames_);
    }

    QDialog::closeEvent(event);
}

void VideoPlayerDialog::initUI()
{
    // 设置视频标签显示
    ui->videoLabel->setScaledContents(false);
    ui->videoLabel->setAlignment(Qt::AlignCenter);

    // 手型光标
    ui->videoLabel->setCursor(Qt::PointingHandCursor);
}

void VideoPlayerDialog::onPlayPauseClicked()
{
    if (playerId_ < 0) return;

    if (isPlaying_) {
        VideoPlayerManager::getInstance()->stopPlayer(playerId_);
        ui->playPauseBtn->setText("播放");
        isPlaying_ = false;
    } else {
        // 如果当前已经处于视频末尾，自动重置到起始位置（或上次记录的位置）
        if (currentFrame_ >= totalFrames_ - 1) {
            if (startFrame_ > 0 && startFrame_ < totalFrames_) {
                VideoPlayerManager::getInstance()->setPosFrames(playerId_, startFrame_);
                currentFrame_ = startFrame_;
            } else {
                VideoPlayerManager::getInstance()->setPosFrames(playerId_, 0);
                currentFrame_ = 0;
            }
            ui->progressSlider->setValue(currentFrame_);
            updateTimeLabels(currentFrame_, totalFrames_);

            // 立即读取并显示该帧
            QImage frame;
            if (VideoPlayerManager::getInstance()->getCurrentFrame(playerId_, frame)) {
                QPixmap pixmap;
                QSize displaySize = ui->videoLabel->size();

                if (displaySize.width() < 10 || displaySize.height() < 10) {
                    displaySize = QSize(1280, 720);
                    pixmap = QPixmap::fromImage(frame).scaled(
                        displaySize, Qt::KeepAspectRatio, Qt::SmoothTransformation
                    );
                } else {
                    pixmap = QPixmap::fromImage(frame).scaled(
                        displaySize, Qt::KeepAspectRatio, Qt::SmoothTransformation
                    );
                }
                ui->videoLabel->setPixmap(pixmap);
            }
        }

        // 启动保护：在调用 startPlayer 之前，强制执行一次跳转对齐
        // 确保定时器开始跑的第一帧，就是进度条当前停留的那一帧
        qDebug() << "[视频播放] 点击播放前，强制跳转到当前帧:" << currentFrame_;
        VideoPlayerManager::getInstance()->setPosFrames(playerId_, currentFrame_);

        VideoPlayerManager::getInstance()->startPlayer(playerId_, static_cast<int>(1000 / fps_));
        ui->playPauseBtn->setText("暂停");
        isPlaying_ = true;
    }
}

void VideoPlayerDialog::onSpeedChanged(int index)
{
    if (playerId_ < 0) return;

    double speed = 1.0;
    switch (index) {
    case 0: speed = 1.0; break;
    case 1: speed = 2.0; break;
    case 2: speed = 4.0; break;
    }

    VideoPlayerManager::getInstance()->setPlaybackSpeed(playerId_, speed);
}

void VideoPlayerDialog::onScreenshotClicked()
{
    if (playerId_ < 0) return;

    // 检查登录状态
    if (userId_ <= 0) {
        QMessageBox::warning(this, "提示", "请先登录后再上传截图");
        return;
    }

    // 确认是否上传
    auto reply = QMessageBox::question(this, "截图上传", "是否将当前截图上传到服务器？",
                                       QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::No) {
        return;
    }

    // 获取当前帧
    QImage frame;
    if (!VideoPlayerManager::getInstance()->getCurrentFrame(playerId_, frame)) {
        QMessageBox::warning(this, "错误", "获取当前帧失败");
        return;
    }

    // 转换为JPG字节流
    QByteArray imageData;
    QBuffer buffer(&imageData);
    buffer.open(QIODevice::WriteOnly);
    frame.save(&buffer, "JPG");
    buffer.close();

    // 构造上传请求（协议2001）
    ProtocolBody::UploadFeatureReqFixed req;
    req.user_id = ProtocolDecoder::hostToNetwork32(userId_);
    req.video_id = ProtocolDecoder::hostToNetwork32(videoId_);

    // 时间戳23字节：YYYYMMDDHHmmss + 000000000
    QString timeStr = QDateTime::currentDateTime().toString("yyyyMMddHHmmss") + "000000000";
    ProtocolBody::FillFixed(req.now_time, 23, timeStr.toUtf8().constData());
    ProtocolBody::FillFixed(req.img_fmt, 4, "JPG");
    req.img_len = ProtocolDecoder::hostToNetwork32(imageData.size());

    // 构造完整包（固定头 + 图片数据）
    QByteArray bodyData;
    bodyData.append(reinterpret_cast<const char*>(&req), sizeof(req));
    bodyData.append(imageData);

    // 发送请求
    QVector<QByteArray> packets = ProtocolDecoder::getInstance()->encode(
        ProtocolBody::kFuncUploadFeature, bodyData.data(), bodyData.size()
    );

    WriteThread::getInstance()->sendData(packets);
    QMessageBox::information(this, "成功", "截图已上传");
}

void VideoPlayerDialog::onSliderPressed()
{
    isSeeking_ = true;
}

void VideoPlayerDialog::onSliderReleased()
{
    isSeeking_ = false;

    if (playerId_ >= 0) {
        int targetFrame = ui->progressSlider->value();
        VideoPlayerManager::getInstance()->setPosFrames(playerId_, targetFrame);
        currentFrame_ = targetFrame;
        updateTimeLabels(currentFrame_, totalFrames_);
    }
}

void VideoPlayerDialog::onSliderValueChanged(int value)
{
    if (!isSeeking_) return;

    currentFrame_ = value;
    updateTimeLabels(currentFrame_, totalFrames_);
}

void VideoPlayerDialog::onFrameReady(int playerId, const QImage& frame, int currentFrame, int totalFrames)
{
    if (playerId != playerId_) return;

    // 只在播放状态下更新 currentFrame_，避免覆盖断点续播设置的值
    if (isPlaying_) {
        currentFrame_ = currentFrame;
    }
    totalFrames_ = totalFrames;

    // 更新视频显示
    QPixmap pixmap;

    // 保护：如果 UI 尺寸未确定，使用默认尺寸
    if (ui->videoLabel->width() < 10 || ui->videoLabel->height() < 10) {
        pixmap = QPixmap::fromImage(frame).scaled(800, 600, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    } else {
        pixmap = QPixmap::fromImage(frame).scaled(
            ui->videoLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation
        );
    }
    ui->videoLabel->setPixmap(pixmap);

    // 更新进度条（非拖动状态）
    if (!isSeeking_) {
        ui->progressSlider->setValue(currentFrame_);
    }

    // 更新时间标签
    updateTimeLabels(currentFrame, totalFrames);

    // 播放结束
    if (currentFrame >= totalFrames - 1) {
        if (isPlaying_) {
            onPlayPauseClicked(); // 暂停
        }

        // 上传播放记录
        uploadPlayRecord(currentFrame, totalFrames);

        QMessageBox::information(this, "提示", "视频播放结束");
    }
}

void VideoPlayerDialog::updateTimeLabels(int currentFrame, int totalFrames)
{
    int currentSec = static_cast<int>(currentFrame / fps_);
    int totalSec = static_cast<int>(totalFrames / fps_);

    ui->currentTimeLabel->setText(formatTime(currentSec));
    ui->totalTimeLabel->setText(formatTime(totalSec));
}

void VideoPlayerDialog::uploadPlayRecord(int currentFrame, int totalFrames)
{
    if (videoId_ <= 0 || userId_ <= 0) return;

    int seekSec = static_cast<int>(currentFrame / fps_);
    int durationSec = static_cast<int>(totalFrames / fps_);

    // 构造上传请求（协议2010）
    ProtocolBody::UploadPlayInfoReq req;
    req.user_id = ProtocolDecoder::hostToNetwork32(userId_);
    req.video_id = ProtocolDecoder::hostToNetwork32(videoId_);
    ProtocolBody::FillFixed(req.video_name, 64, videoName_.toUtf8().constData());
    req.seek_sec = ProtocolDecoder::hostToNetwork32(seekSec);
    req.duration_sec = ProtocolDecoder::hostToNetwork32(durationSec);

    QString playTime = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    ProtocolBody::FillFixed(req.play_time, 19, playTime.toUtf8().constData());
    ProtocolBody::FillFixed(req.location, 64, "Xiamen, China");

    // 发送请求
    QVector<QByteArray> packets = ProtocolDecoder::getInstance()->encode(
        ProtocolBody::kFuncUploadPlayInfo, &req, sizeof(req)
    );

    WriteThread::getInstance()->sendData(packets);
}

QString VideoPlayerDialog::formatTime(int seconds)
{
    int hours = seconds / 3600;
    int minutes = (seconds % 3600) / 60;
    int secs = seconds % 60;
    return QString("%1:%2:%3")
        .arg(hours, 2, 10, QChar('0'))
        .arg(minutes, 2, 10, QChar('0'))
        .arg(secs, 2, 10, QChar('0'));
}
