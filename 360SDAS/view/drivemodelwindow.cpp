#include "drivemodelwindow.h"
#include "ui_drivemodelwindow.h"
#include "media/videoplayermanager.h"
#include "TcpClient/protocol_decoder.h"
#include "TcpClient/writethread.h"
#include "TcpClient/socketconnect.h"
#include <QPainter>
#include <QLinearGradient>
#include <QBuffer>
#include <QDateTime>
#include <QDebug>
#include <QMessageBox>

DriveModelWindow::DriveModelWindow(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::DriveModelWindow),
    carPlayerId(-1),
    lightPlayerId(-1),
    userId(0),
    uploadTimer(nullptr)
{
    ui->setupUi(this);

    // 创建 15 秒上传定时器
    uploadTimer = new QTimer(this);
    uploadTimer->setInterval(15000);  // 15 秒
    connect(uploadTimer, &QTimer::timeout, this, &DriveModelWindow::onUploadTimer);

    // 连接上传响应信号
    connect(ProtocolDecoder::getInstance(), &ProtocolDecoder::uploadFeatureRespReceived,
            this, &DriveModelWindow::onUploadFeatureResp);

    // 连接按钮信号
    connect(ui->btnCarDetectMode, &QPushButton::clicked, this, &DriveModelWindow::onCarDetectModeClicked);
    connect(ui->btnLightDetectMode, &QPushButton::clicked, this, &DriveModelWindow::onLightDetectModeClicked);

    // 连接帧准备好信号
    connect(VideoPlayerManager::getInstance(), &VideoPlayerManager::frameReady,
            this, &DriveModelWindow::onFrameReady);

    // 注册行车视频播放器（流A：车辆检测 + 自动录像）
    carPlayerId = VideoPlayerManager::getInstance()->registerPlayer("Video/行车视频.mp4", true);
    if (carPlayerId >= 0) {
        // 设置录像存储路径为 RecordSave/DriveModel/
        VideoPlayerManager::getInstance()->setRecordPath(carPlayerId, "RecordSave/DriveModel/");
        VideoPlayerManager::getInstance()->setCarDetect(carPlayerId, true);
        VideoPlayerManager::getInstance()->setRecording(carPlayerId, true);
        qDebug() << "[系统界面][行车模式][信息] 行车流已注册：车辆检测 + 自动录像（保存路径：RecordSave/DriveModel/）";
    }

    // 注册红绿灯视频播放器（流B：红绿灯检测）
    lightPlayerId = VideoPlayerManager::getInstance()->registerPlayer("Video/红绿灯视频.mp4", true);
    if (lightPlayerId >= 0) {
        VideoPlayerManager::getInstance()->setLightDetect(lightPlayerId, true);
        qDebug() << "[系统界面][行车模式][信息] 红绿灯流已注册：红绿灯检测";
    }

    qDebug() << "[系统界面][行车模式][信息] 行车模式已激活：双视频流模式";
}

DriveModelWindow::~DriveModelWindow()
{
    // 停止上传定时器
    if (uploadTimer) {
        uploadTimer->stop();
    }

    // 断开上传响应信号
    disconnect(ProtocolDecoder::getInstance(), &ProtocolDecoder::uploadFeatureRespReceived,
               this, &DriveModelWindow::onUploadFeatureResp);

    // 清理行车视频播放器
    if (carPlayerId >= 0) {
        VideoPlayerManager::getInstance()->setRecording(carPlayerId, false);
        VideoPlayerManager::getInstance()->setCarDetect(carPlayerId, false);
        VideoPlayerManager::getInstance()->stopPlayer(carPlayerId);
        VideoPlayerManager::getInstance()->unregisterPlayer(carPlayerId);
    }

    // 清理红绿灯视频播放器
    if (lightPlayerId >= 0) {
        VideoPlayerManager::getInstance()->setLightDetect(lightPlayerId, false);
        VideoPlayerManager::getInstance()->stopPlayer(lightPlayerId);
        VideoPlayerManager::getInstance()->unregisterPlayer(lightPlayerId);
    }

    qDebug() << "[系统界面][行车模式][信息] 行车模式已关闭：停止录像、关闭检测、释放资源";
    delete ui;
}

void DriveModelWindow::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);

    QPainter painter(this);

    // 绘制浅蓝色渐变背景
    QLinearGradient gradient(0, 0, width(), height());
    gradient.setColorAt(0, QColor(135, 206, 250));
    gradient.setColorAt(1, QColor(173, 216, 230));

    painter.fillRect(rect(), gradient);
}

void DriveModelWindow::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);

    // 未登录时延迟提示用户（让窗口先显示）
    if (userId <= 0) {
        QTimer::singleShot(100, this, [this]() {
            QMessageBox::warning(this, "提示", "请先登录，否则无法上传特征截图");
        });
    }

    // 重新连接帧信号，恢复 UI 渲染
    connect(VideoPlayerManager::getInstance(), &VideoPlayerManager::frameReady,
            this, &DriveModelWindow::onFrameReady);

    // 启动两个播放器
    if (carPlayerId >= 0) {
        VideoPlayerManager::getInstance()->startPlayer(carPlayerId);
    }
    if (lightPlayerId >= 0) {
        VideoPlayerManager::getInstance()->startPlayer(lightPlayerId);
    }

    // 启动上传定时器
    if (uploadTimer) {
        uploadTimer->start();
        qDebug() << "[系统界面][行车模式][信息] 上传定时器已启动（15秒间隔）";
    }

    // 默认显示车辆检测模式
    ui->videoLabel->setVisible(true);
    ui->trafficLabel->setVisible(false);

    qDebug() << "[系统界面][行车模式][信息] 行车视频开始播放：双视频流已启动";
}

void DriveModelWindow::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);

    // 按照行车记录仪逻辑：断开 UI 渲染信号，但保持后台播放、录像和截图上传
    // 这样即使切换到其他界面，行车模式仍会在后台持续录像并上传截图
    disconnect(VideoPlayerManager::getInstance(), &VideoPlayerManager::frameReady,
               this, &DriveModelWindow::onFrameReady);

    qDebug() << "[系统界面][行车模式][信息] 行车模式隐藏：后台继续播放、录像和截图上传";
}

void DriveModelWindow::onFrameReady(int playerId, const QImage& frame, int currentFrame, int totalFrames)
{
    Q_UNUSED(currentFrame);
    Q_UNUSED(totalFrames);

    // 根据播放器ID判断数据来源，更新对应的Label
    if (playerId == carPlayerId) {
        ui->videoLabel->setPixmap(QPixmap::fromImage(frame));

        // 保存最新车辆检测帧（用于截图上传）
        QMutexLocker locker(&frameMutex);
        lastCarFrame = frame.copy();
    } else if (playerId == lightPlayerId) {
        ui->trafficLabel->setPixmap(QPixmap::fromImage(frame));

        // 保存最新红绿灯检测帧（用于截图上传）
        QMutexLocker locker(&frameMutex);
        lastLightFrame = frame.copy();
    }
}

void DriveModelWindow::onCarDetectModeClicked()
{
    ui->videoLabel->setVisible(true);
    ui->trafficLabel->setVisible(false);
    qDebug() << "[系统界面][行车模式][信息] 切换到车辆检测模式（红绿灯流后台继续运行）";
}

void DriveModelWindow::onLightDetectModeClicked()
{
    ui->videoLabel->setVisible(false);
    ui->trafficLabel->setVisible(true);
    qDebug() << "[系统界面][行车模式][信息] 切换到红绿灯检测模式（行车流后台继续录像）";
}

void DriveModelWindow::setUserId(int32_t id)
{
    userId = id;

    // 设置播放器的 user_id（方案2：在设置userId时立即更新）
    if (carPlayerId >= 0) {
        VideoPlayerManager::getInstance()->setUserId(carPlayerId, id);
    }
    if (lightPlayerId >= 0) {
        VideoPlayerManager::getInstance()->setUserId(lightPlayerId, id);
    }

    qDebug() << "[系统界面][行车模式][信息] 行车模式设置用户 ID:" << userId;
}

void DriveModelWindow::onUploadTimer()
{
    // 检查是否已登录
    if (userId <= 0) {
        qWarning() << "[系统界面][行车模式][警告] 用户未登录，跳过截图上传";
        return;
    }

    // 检查网络连接
    if (!SocketConnect::getInstance()->isConnected()) {
        qWarning() << "[系统界面][行车模式][警告] 网络未连接，跳过截图上传";
        return;
    }

    // 时间格式：YYYYMMDDHHmmSS
    QString timeStr = QDateTime::currentDateTime().toString("yyyyMMddHHmmss");

    // 上传行车车辆检测截图
    if (carPlayerId >= 0) {
        QImage carFrame;
        {
            QMutexLocker locker(&frameMutex);
            carFrame = lastCarFrame.copy();
        }

        if (!carFrame.isNull()) {
            QByteArray imgBytes;
            QBuffer buffer(&imgBytes);
            buffer.open(QIODevice::WriteOnly);
            if (carFrame.save(&buffer, "JPG")) {
                buffer.close();

                ProtocolBody::UploadFeatureReqFixed req;
                req.user_id = ProtocolDecoder::hostToNetwork32(static_cast<uint32_t>(userId));
                req.video_id = ProtocolDecoder::hostToNetwork32(static_cast<uint32_t>(carPlayerId));
                ProtocolBody::FillFixed(req.now_time, 23, timeStr.toUtf8().constData());
                ProtocolBody::FillFixed(req.img_fmt, 4, "JPG");
                req.img_len = ProtocolDecoder::hostToNetwork32(static_cast<uint32_t>(imgBytes.size()));

                QByteArray body;
                body.append(reinterpret_cast<char*>(&req), sizeof(req));
                body.append(imgBytes);

                // encode() 现在返回 QVector<QByteArray>，可能包含多个分片包
                QVector<QByteArray> packets = ProtocolDecoder::getInstance()->encode(
                    ProtocolBody::kFuncUploadFeature, body.constData(), body.size()
                );

                WriteThread::getInstance()->sendData(packets);
                qDebug() << "[系统界面][行车模式][信息] 行车车辆检测截图已上传，分片数:" << packets.size() << "，大小:" << imgBytes.size() << "字节";
            }
        }
    }

    // 上传红绿灯检测截图
    if (lightPlayerId >= 0) {
        QImage lightFrame;
        {
            QMutexLocker locker(&frameMutex);
            lightFrame = lastLightFrame.copy();
        }

        if (!lightFrame.isNull()) {
            QByteArray imgBytes;
            QBuffer buffer(&imgBytes);
            buffer.open(QIODevice::WriteOnly);
            if (lightFrame.save(&buffer, "JPG")) {
                buffer.close();

                ProtocolBody::UploadFeatureReqFixed req;
                req.user_id = ProtocolDecoder::hostToNetwork32(static_cast<uint32_t>(userId));
                req.video_id = ProtocolDecoder::hostToNetwork32(static_cast<uint32_t>(lightPlayerId));
                ProtocolBody::FillFixed(req.now_time, 23, timeStr.toUtf8().constData());
                ProtocolBody::FillFixed(req.img_fmt, 4, "JPG");
                req.img_len = ProtocolDecoder::hostToNetwork32(static_cast<uint32_t>(imgBytes.size()));

                QByteArray body;
                body.append(reinterpret_cast<char*>(&req), sizeof(req));
                body.append(imgBytes);

                // encode() 现在返回 QVector<QByteArray>，可能包含多个分片包
                QVector<QByteArray> packets = ProtocolDecoder::getInstance()->encode(
                    ProtocolBody::kFuncUploadFeature, body.constData(), body.size()
                );

                WriteThread::getInstance()->sendData(packets);
                qDebug() << "[系统界面][行车模式][信息] 红绿灯检测截图已上传，分片数:" << packets.size() << "，大小:" << imgBytes.size() << "字节";
            }
        }
    }
}

void DriveModelWindow::onUploadFeatureResp(const ProtocolBody::UploadFeatureResp& resp)
{
    // parseBody 中已经做了网络字节序转换，这里直接使用
    int result = resp.result;

    if (result == 1) {
        qDebug() << "[系统界面][行车模式][信息] 特征截图上传成功";
    } else {
        qWarning() << "[系统界面][行车模式][警告] 特征截图上传失败，result:" << result;
    }
}





