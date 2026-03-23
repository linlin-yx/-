#include "controller/videocontroller.h"


VideoController& VideoController::instance()
{
    static VideoController inst;
    return inst;
}

VideoController::VideoController(QObject *parent)
    : QObject(parent)
{
}

VideoController::~VideoController()
{
    stopMainChannel();
}

void VideoController::startMainChannel()
{
    // 现在视为“按配置启动所有摄像头通道”
    for (int ch = 1; ch <= 4; ++ch) {
        startChannelInternal(ch);
    }
}

void VideoController::stopMainChannel()
{
    // 停掉所有通道
    for (int ch = 1; ch <= 4; ++ch) {
        stopChannelInternal(ch);
    }
}

bool VideoController::deleteVideoRecord(int id, QString *outError)
{
    VideoFileDao dao;
    return dao.deleteById(id, outError);
}



VideoChannelContext* VideoController::contextFor(int channelNo)
{
    if (channelNo < 1 || channelNo > 4)
        return nullptr;
    return &m_channels[channelNo - 1];
}


void VideoController::onMainFrame(const QImage &img)
{
    // 所有 UI 只关心信号，不关心线程细节
    emit frameReady(1, img);
}


void VideoController::startChannelInternal(int channelNo)
{
    VideoChannelContext *ctx = contextFor(channelNo);
    if (!ctx)
        return;

    // 先保证旧线程停掉
    stopChannelInternal(channelNo);

    ConfigManager &cfg = ConfigManager::instance();
    const SettingsEntity &s = cfg.settings();

    int intervalSec = s.captureIntervalSec;
    if (intervalSec <= 0) intervalSec = 60;
    const double fps = 25.0;
    qint64 maxFrames = static_cast<qint64>(intervalSec * fps);

    // 取已选择的摄像头列表
    QVector<int> camList = s.selectedCameraIndexes;
    if (camList.isEmpty() && s.mainCameraIndex >= 0) {
        camList.push_back(s.mainCameraIndex);
    }
    // 当前通道没有对应摄像头，说明是模拟通道，不需要采集和录制，直接返回
    if (channelNo > camList.size()) {
        qDebug() << "[VideoController] channel" << channelNo
                 << "no real camera, treat as demo channel.";
        return;
    }

    int cameraIndex = camList[channelNo - 1];

    auto cameras = QCameraInfo::availableCameras();
    if (cameras.isEmpty()) {
        qWarning() << "[VideoController] No camera devices found";
        return;
    }
    if (cameraIndex < 0 || cameraIndex >= cameras.size()) {
        qWarning() << "[VideoController] cameraIndex out of range, channel="
                   << channelNo << ", index=" << cameraIndex;
        return;
    }

    const QCameraInfo &info = cameras.at(cameraIndex);
    QString deviceName = info.description();
    if (deviceName.isEmpty()) {
        deviceName = QStringLiteral("摄像头 %1").arg(cameraIndex);
    }
    qDebug() << "[VideoController] channel" << channelNo
             << "use camera:" << deviceName;

    // 2. 队列 + 录像线程
    ctx->yuvQueue = new YuvFrameQueue(1000);

    ctx->recordThread = new RecordThread(ctx->yuvQueue);
    QString dirPath = s.videoStoragePath.trimmed();
    if (dirPath.isEmpty()) {
        dirPath = QCoreApplication::applicationDirPath() + "/videos";
    }
    QDir dir(dirPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    ctx->startTime = QDateTime::currentDateTime();
    QString baseName = ctx->startTime.toString("yyyyMMddhhmmss");
    QString filePath = dir.absoluteFilePath(
                baseName + QString("_ch%1.h264").arg(channelNo));

    ctx->currentFilePath = filePath;
    ctx->deviceId        = -1; // 暂时不关联设备表
    ctx->recording       = true;

    ctx->recordThread->setOutputFilePath(filePath);
    ctx->recordThread->setMaxFrames(maxFrames);
    ctx->recordThread->setDeviceId(ctx->deviceId);

    connect(ctx->recordThread, &RecordThread::segmentFinished,
            this, &VideoController::onSegmentFinished);

    ctx->recordThread->start();

    // 3. 摄像头采集线程
    ctx->cameraThread = new CameraThread();
    ctx->cameraThread->setDeviceName(deviceName);
    ctx->cameraThread->setYuvQueue(ctx->yuvQueue);

    connect(ctx->cameraThread, &CameraThread::frameRead,
            this, [this, channelNo](const QImage &img){
        emit frameReady(channelNo, img);
    });

    ctx->cameraThread->start();
}


void VideoController::stopChannelInternal(int channelNo)
{
    VideoChannelContext *ctx = contextFor(channelNo);
    if (!ctx)
        return;

    qDebug() << "进入停止" << channelNo;

    qint64 frameCount = 0;
    double fps = 25.0;

    // 1) 停采集线程
    if (ctx->cameraThread) {
//        ctx->cameraThread
        ctx->cameraThread->stop();
        qDebug() << "停采集线程成功 ch" << channelNo;
    }

    // 2) 通知队列停止
    if (ctx->yuvQueue) {
        ctx->yuvQueue->stop();
        qDebug() << "队列停止成功 ch" << channelNo;
    }

    // 3) 停录像线程
    if (ctx->recordThread) {
        ctx->recordThread->stop();
//        ctx->recordThread->wait();

        frameCount = ctx->recordThread->frameCount();
        fps        = ctx->recordThread->fps();
//        delete ctx->recordThread;
//        ctx->recordThread = nullptr;
        qDebug() << "录像线程停止成功 ch" << channelNo;
    }

    // 4) 计算时长
    qint64 durationSec = 0;
    if (frameCount > 0 && fps > 0.1) {
        durationSec = static_cast<qint64>((frameCount + fps/2) / fps);
    } else if (ctx->startTime.isValid()) {
        QDateTime endTime = QDateTime::currentDateTime();
        durationSec = ctx->startTime.secsTo(endTime);
        if (durationSec < 0) durationSec = 0;
    }

    // 5) 写入 t_video_file
    if (!ctx->currentFilePath.isEmpty() && ctx->startTime.isValid()) {
        QFileInfo fi(ctx->currentFilePath);
        if (fi.exists() && fi.size() > 0) {
            VideoFileEntity entity;
            entity.setFilePath(ctx->currentFilePath);
            entity.setStartTime(ctx->startTime);
            entity.setEndTime(QDateTime::currentDateTime());
            entity.setDurationSec(durationSec);
            entity.setFileSizeBytes(fi.size());
            entity.setDeviceId(ctx->deviceId);
            entity.setCreateTime(QDateTime::currentDateTime());

            VideoFileDao dao;
            QString err;
            if (!dao.insert(entity, &err)) {
                qDebug() << "[VideoController] insert t_video_file failed:" << err;
            } else {
                qDebug() << "[VideoController] t_video_file inserted ch" << channelNo
                         << ctx->currentFilePath
                         << "durationSec =" << durationSec
                         << "size =" << fi.size();
            }
        } else {
            qDebug() << "[VideoController] file not exist or size=0, skip insert ch"
                     << channelNo << ctx->currentFilePath;
        }
    }

    // 6) 释放队列
    if (ctx->yuvQueue) {
        delete ctx->yuvQueue;
        ctx->yuvQueue = nullptr;
        qDebug() << "资源释放成功 ch" << channelNo;
    }

    ctx->recording      = false;
    ctx->currentFilePath.clear();
}


//void VideoController::stopChannelInternal(int channelNo)
//{
//    qDebug() << "进入停止" << channelNo;
//    if (channelNo != 1)
//        return;

//    // 先标记录制停止，避免 onSegmentFinished 再开新段
//    m_mainChannel.recording = false;

//    // 1) 停采集线程
//    if (m_mainChannel.cameraThread) {
//        m_mainChannel.cameraThread->stop();   // 设置 m_stop = true + requestInterruption()
////        m_mainChannel.cameraThread->wait();
////        delete m_mainChannel.cameraThread;
////        m_mainChannel.cameraThread = nullptr;
//        qDebug() << "停采集线程成功";
//    }

//    // 2) 通知队列停止，让 RecordThread 不再阻塞
//    if (m_mainChannel.yuvQueue) {
//        m_mainChannel.yuvQueue->stop();
//        qDebug() << "队列停止成功";
//    }

//    // 3) 停录像线程
//    if (m_mainChannel.recordThread) {
//        m_mainChannel.recordThread->requestInterruption();
//        m_mainChannel.recordThread->wait();
//        // 不在这里 delete，由 onSegmentFinished 里 deleteLater 统一回收
//        m_mainChannel.recordThread = nullptr;
//        qDebug() << "录像线程停止成功";
//    }

//    // 4) 释放队列
//    if (m_mainChannel.yuvQueue) {
//        delete m_mainChannel.yuvQueue;
//        m_mainChannel.yuvQueue = nullptr;
//        qDebug() << "资源释放成功";
//    }

//    m_mainChannel.currentFilePath.clear();
//}


void VideoController::onSegmentFinished(const QString &filePath,
                                        qint64 frameCount,
                                        int deviceId)
{
    auto *t = qobject_cast<RecordThread*>(sender());
    if (!t) return;

    VideoChannelContext *ctx = nullptr;
    int chNo = 0;
    for (int ch = 1; ch <= 4; ++ch) {
        VideoChannelContext *c = contextFor(ch);
        if (c && c->recordThread == t) {
            ctx  = c;
            chNo = ch;
            break;
        }
    }

    if (ctx) {
        ctx->recordThread = nullptr;
    }
    t->deleteLater();

    if (filePath.isEmpty() || frameCount <= 0 || !ctx) {
        qWarning() << "[VideoController] segmentFinished invalid, ch=" << chNo;
        return;
    }

    QFileInfo fi(filePath);
    if (!fi.exists() || fi.size() <= 0) {
        qWarning() << "[VideoController] segmentFinished but file not exist or size=0";
        return;
    }

    const double fps = 25.0;
    qint64 durationSec = 0;
    if (fps > 0.1) {
        durationSec = static_cast<qint64>((frameCount + fps / 2) / fps);
    }

    QDateTime segStart = ctx->startTime.isValid()
                         ? ctx->startTime
                         : QDateTime::currentDateTime().addSecs(-durationSec);
    QDateTime segEnd   = segStart.addSecs(durationSec);

    VideoFileEntity entity;
    entity.setFilePath(filePath);
    entity.setStartTime(segStart);
    entity.setEndTime(segEnd);
    entity.setDurationSec(durationSec);
    entity.setFileSizeBytes(fi.size());
    entity.setDeviceId(deviceId);
    entity.setCreateTime(QDateTime::currentDateTime());

    VideoFileDao dao;
    QString err;
    if (!dao.insert(entity, &err)) {
        qWarning() << "[VideoController] insert t_video_file failed:" << err;
    } else {
        qDebug() << "[VideoController] segment inserted ch" << chNo << filePath
                 << "durationSec =" << durationSec
                 << "size =" << fi.size();
    }

    // 更新下一段的起点
    ctx->startTime = segEnd;

    if (!ctx->recording || !ctx->yuvQueue) {
        qDebug() << "[VideoController] recording stopped, not start new segment ch" << chNo;
        return;
    }

    // 新开下一段
    ConfigManager &cfg = ConfigManager::instance();
    const SettingsEntity &s = cfg.settings();

    int intervalSec = s.captureIntervalSec;
    if (intervalSec <= 0) intervalSec = 60;
    qint64 maxFrames = static_cast<qint64>(intervalSec * fps);

    QString dirPath = s.videoStoragePath.trimmed();
    if (dirPath.isEmpty()) {
        dirPath = QCoreApplication::applicationDirPath() + "/videos";
    }
    QDir dir(dirPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QString baseName = QDateTime::currentDateTime().toString("yyyyMMddhhmmss");
    QString nextPath = dir.absoluteFilePath(
                baseName + QString("_ch%1.h264").arg(chNo));

    auto *nextThread = new RecordThread(ctx->yuvQueue);
    nextThread->setOutputFilePath(nextPath);
    nextThread->setMaxFrames(maxFrames);
    nextThread->setDeviceId(deviceId);

    connect(nextThread, &RecordThread::segmentFinished,
            this, &VideoController::onSegmentFinished);

    ctx->currentFilePath = nextPath;
    ctx->recordThread    = nextThread;

    nextThread->start();

    qDebug() << "[VideoController] next segment started ch" << chNo << nextPath;
}




void VideoController::reloadFromConfig()
{
    qDebug() << "[VideoController] reloadFromConfig: stop + start main channel";

    // 1) 先停掉当前主通道（内部会优雅停线程 + 写入录像记录）
    stopMainChannel();

    // 2) 再按最新的配置重新启动主通道
    startMainChannel();
}


bool VideoController::queryVideosByDate(const QDate &date,
                                        int page,
                                        int pageSize,
                                        QVector<VideoFileEntity> &outList,
                                        int &outTotalCount,
                                        QString *outError)
{
    VideoFileDao dao;
    return dao.queryByDate(date, page, pageSize, outList, outTotalCount, outError);
}


