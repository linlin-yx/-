#include "videoplayermanager.h"
#include "videoprocessor.h"
#include "videostoragemanager.h"
#include "TcpClient/socketconnect.h"
#include "TcpClient/writethread.h"
#include "TcpClient/protocol_decoder.h"
#include "TcpClient/protocol_body.h"
#include <QDebug>
#include <QDir>
#include <QFileInfo>

VideoPlayerManager* VideoPlayerManager::instance = nullptr;
VideoPlayerManager::Garbo VideoPlayerManager::garbo;

VideoPlayerManager* VideoPlayerManager::getInstance()
{
    if (instance == nullptr) {
        instance = new VideoPlayerManager();
    }
    return instance;
}

VideoPlayerManager::VideoPlayerManager(QObject *parent)
    : QObject(parent), nextPlayerId(1)
{
    qDebug() << "[视频播放][信息] 视频播放管理器初始化完成";
}

VideoPlayerManager::~VideoPlayerManager()
{
    QMutexLocker locker(&mutex);

    for (auto it = players.begin(); it != players.end(); ++it) {
        VideoPlayer* player = it.value();

        if (player->timer) {
            player->timer->stop();
            delete player->timer;
        }

        if (player->capture && player->capture->isOpened()) {
            player->capture->release();
        }

        if (player->capture2 && player->capture2->isOpened()) {
            player->capture2->release();
        }

        stopRecordingInternal(player);

        delete player->capture;
        delete player;
    }

    players.clear();

    qDebug() << "[视频播放][信息] 视频播放管理器已销毁";
}

int VideoPlayerManager::registerPlayer(const QString& videoPath, bool loop)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = new VideoPlayer();
    player->capture = new cv::VideoCapture();

    if (!player->capture->open(videoPath.toStdString())) {
        qWarning() << "[视频播放][错误] 打开视频文件失败，路径:" << videoPath;
        delete player->capture;
        delete player;
        return -1;
    }

    player->timer = new QTimer();
    player->timer->setProperty("playerId", nextPlayerId);
    connect(player->timer, &QTimer::timeout, this, &VideoPlayerManager::onTimerTimeout);
    player->isLooping = loop;
    player->playbackSpeed = 1.0;

    players.insert(nextPlayerId, player);

    double fps = player->capture->get(cv::CAP_PROP_FPS);
    (void)fps;  // 避免未使用变量警告
    qDebug() << "[视频播放][信息] 成功分配视频资源 (ID:" << nextPlayerId << ", 路径:" << videoPath << ")";

    return nextPlayerId++;
}

int VideoPlayerManager::registerDualPlayer(const QString& path1, const QString& path2, bool loop)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = new VideoPlayer();
    player->capture = new cv::VideoCapture();
    player->capture2 = new cv::VideoCapture();
    player->isStitchingMode = true;

    if (!player->capture->open(path1.toStdString())) {
        qWarning() << "[视频播放][错误] 打开第一路视频失败，路径:" << path1;
        delete player->capture;
        delete player->capture2;
        delete player;
        return -1;
    }

    if (!player->capture2->open(path2.toStdString())) {
        qWarning() << "[视频播放][错误] 打开第二路视频失败，路径:" << path2;
        player->capture->release();
        delete player->capture;
        delete player->capture2;
        delete player;
        return -1;
    }

    player->timer = new QTimer();
    player->timer->setProperty("playerId", nextPlayerId);
    connect(player->timer, &QTimer::timeout, this, &VideoPlayerManager::onTimerTimeout);
    player->isLooping = loop;
    player->playbackSpeed = 1.0;

    players.insert(nextPlayerId, player);

    double fps1 = player->capture->get(cv::CAP_PROP_FPS);
    double fps2 = player->capture2->get(cv::CAP_PROP_FPS);
    (void)fps1;  // 避免未使用变量警告
    (void)fps2;  // 避免未使用变量警告
    qDebug() << "[视频播放][信息] 进入鸟瞰模式：已成功关联左右双路视频流 (ID:" << nextPlayerId << ")";

    return nextPlayerId++;
}

void VideoPlayerManager::unregisterPlayer(int playerId)
{
    QMutexLocker locker(&mutex);

    if (!players.contains(playerId)) {
        return;
    }

    qDebug() << "[视频播放][信息] 正在注销视频播放器 (ID:" << playerId << ")";

    VideoPlayer* player = players.value(playerId);

    if (player->timer) {
        player->timer->stop();
        delete player->timer;
    }

    if (player->capture && player->capture->isOpened()) {
        player->capture->release();
    }

    if (player->capture2 && player->capture2->isOpened()) {
        player->capture2->release();
    }

    stopRecordingInternal(player);

    delete player->capture;
    delete player;

    players.remove(playerId);
}

VideoPlayer* VideoPlayerManager::getPlayer(int playerId)
{
    QMutexLocker locker(&mutex);
    return players.value(playerId, nullptr);
}

void VideoPlayerManager::startPlayer(int playerId, int fps)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player || !player->capture || !player->capture->isOpened()) {
        return;
    }

    if (fps <= 0) {
        fps = calculateInterval(playerId);
    }

    player->timer->start(fps);
    qDebug() << "[视频播放][信息] 启动视频播放任务 (ID:" << playerId << ", 播放间隔:" << fps << "ms)";
}

void VideoPlayerManager::stopPlayer(int playerId)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (player && player->timer && player->timer->isActive()) {
        player->timer->stop();
        qDebug() << "[视频播放][信息] 停止视频播放任务 (ID:" << playerId << ")";
    }
}

bool VideoPlayerManager::getCurrentFrame(int playerId, QImage& image)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player || !player->capture || !player->capture->isOpened()) {
        return false;
    }

    cv::Mat frame;
    if (!player->capture->read(frame)) {
        if (player->isLooping) {
            player->capture->set(cv::CAP_PROP_POS_FRAMES, 0);
            if (!player->capture->read(frame)) {
                return false;
            }
        } else {
            return false;
        }
    }

    image = matToQImage(frame);
    return !image.isNull();
}

void VideoPlayerManager::resetVideo(int playerId)
{
    setPosFrames(playerId, 0);
}

int VideoPlayerManager::getPosFrames(int playerId)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player || !player->capture || !player->capture->isOpened()) {
        return -1;
    }

    return static_cast<int>(player->capture->get(cv::CAP_PROP_POS_FRAMES));
}

int VideoPlayerManager::getTotalFrames(int playerId)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player || !player->capture || !player->capture->isOpened()) {
        return -1;
    }

    return static_cast<int>(player->capture->get(cv::CAP_PROP_FRAME_COUNT));
}

bool VideoPlayerManager::setPosFrames(int playerId, int framePos)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player || !player->capture || !player->capture->isOpened()) {
        return false;
    }

    int totalFrames = static_cast<int>(player->capture->get(cv::CAP_PROP_FRAME_COUNT));
    if (framePos < 0 || framePos >= totalFrames) {
        qWarning() << "[视频播放][错误] 跳转帧位置无效，位置:" << framePos << ", 总帧数:" << totalFrames;
        return false;
    }

    // 执行跳转
    bool success = player->capture->set(cv::CAP_PROP_POS_FRAMES, framePos);

    if (success) {
        // 立即验证跳转是否真正生效（在 grab() 之前验证，避免 grab() 推进位置）
        int actualPos = static_cast<int>(player->capture->get(cv::CAP_PROP_POS_FRAMES));

        if (actualPos == framePos) {
            qDebug() << "[视频播放][信息] 视频跳转成功，位置:" << framePos << "/ 总帧数:" << totalFrames << " (ID:" << playerId << ")";

            // 验证通过后，执行一次 grab() 刷新内部索引（不影响位置验证）
            player->capture->grab();
        } else {
            qWarning() << "[视频播放][警告] 跳转位置不匹配，请求:" << framePos << ", 实际:" << actualPos << " (ID:" << playerId << ")";
        }
    } else {
        qWarning() << "[视频播放][错误] 视频跳转失败，位置:" << framePos << " (ID:" << playerId << ")";
    }

    return success;
}

bool VideoPlayerManager::setPlaybackSpeed(int playerId, double speed)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player) {
        return false;
    }

    if (speed <= 0.0) {
        qWarning() << "[视频播放][错误] 无效的播放速度:" << speed;
        return false;
    }

    player->playbackSpeed = speed;

    if (player->timer && player->timer->isActive()) {
        int newInterval = calculateInterval(playerId);
        player->timer->setInterval(newInterval);
    }

    qDebug() << "[视频播放][信息] 已调整播放倍速为 " << speed << "x (ID:" << playerId << ")";
    return true;
}

int VideoPlayerManager::calculateInterval(int playerId)
{
    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player || !player->capture || !player->capture->isOpened()) {
        return 33;
    }

    double videoFps = player->capture->get(cv::CAP_PROP_FPS);
    if (videoFps <= 0) {
        videoFps = 30.0;
    }

    int originalInterval = static_cast<int>(1000.0 / videoFps);
    int adjustedInterval = static_cast<int>(originalInterval / player->playbackSpeed);

    if (adjustedInterval < 10) {
        adjustedInterval = 10;
    }

    return adjustedInterval;
}

QImage VideoPlayerManager::matToQImage(const cv::Mat& mat)
{
    if (mat.empty()) {
        return QImage();
    }

    cv::Mat rgbMat;
    cv::cvtColor(mat, rgbMat, cv::COLOR_BGR2RGB);

    QImage image(rgbMat.cols, rgbMat.rows, QImage::Format_RGB888);

    for (int y = 0; y < rgbMat.rows; ++y) {
        const uint8_t* srcRow = rgbMat.ptr<uint8_t>(y);
        uint8_t* dstRow = image.scanLine(y);
        std::memcpy(dstRow, srcRow, static_cast<size_t>(rgbMat.cols * 3));
    }

    return image;
}

void VideoPlayerManager::onTimerTimeout()
{
    QTimer* timer = qobject_cast<QTimer*>(sender());
    if (!timer) {
        return;
    }

    int playerId = timer->property("playerId").toInt();

    VideoPlayer* player = nullptr;
    {
        QMutexLocker locker(&mutex);
        player = players.value(playerId, nullptr);
    }

    if (!player || !player->capture || !player->capture->isOpened()) {
        return;
    }

    // 双路视频拼接模式
    if (player->isStitchingMode) {
        if (!player->capture2 || !player->capture2->isOpened()) {
            return;
        }

        cv::Mat frame1, frame2;
        {
            QMutexLocker locker(&mutex);

            // 读取第一路视频帧
            if (!player->capture->read(frame1)) {
                if (player->isLooping) {
                    player->capture->set(cv::CAP_PROP_POS_FRAMES, 0);
                    player->capture2->set(cv::CAP_PROP_POS_FRAMES, 0);
                    if (!player->capture->read(frame1)) {
                        return;
                    }
                } else {
                    return;
                }
            }

            // 读取第二路视频帧
            if (!player->capture2->read(frame2)) {
                if (player->isLooping) {
                    player->capture2->set(cv::CAP_PROP_POS_FRAMES, 0);
                    if (!player->capture2->read(frame2)) {
                        return;
                    }
                } else {
                    return;
                }
            }
        }

        cv::Mat processedFrame;
        processFrame(playerId, frame1, frame2, processedFrame);

        QImage image = matToQImage(processedFrame);
        if (image.isNull()) {
            return;
        }

        int currentFrame = 0;
        int totalFrames = 0;
        {
            QMutexLocker locker(&mutex);
            currentFrame = static_cast<int>(player->capture->get(cv::CAP_PROP_POS_FRAMES));
            totalFrames = static_cast<int>(player->capture->get(cv::CAP_PROP_FRAME_COUNT));
        }

        emit frameReady(playerId, image, currentFrame, totalFrames);
    } else {
        // 单路视频模式（原有逻辑）
        cv::Mat frame;
        {
            QMutexLocker locker(&mutex);
            if (!player->capture->read(frame)) {
                if (player->isLooping) {
                    player->capture->set(cv::CAP_PROP_POS_FRAMES, 0);
                    if (!player->capture->read(frame)) {
                        return;
                    }
                } else {
                    return;
                }
            }
        }

        cv::Mat processedFrame;
        processFrame(playerId, frame, processedFrame);

        QImage image = matToQImage(processedFrame);
        if (image.isNull()) {
            return;
        }

        int currentFrame = 0;
        int totalFrames = 0;
        {
            QMutexLocker locker(&mutex);
            currentFrame = static_cast<int>(player->capture->get(cv::CAP_PROP_POS_FRAMES));
            totalFrames = static_cast<int>(player->capture->get(cv::CAP_PROP_FRAME_COUNT));
        }

        emit frameReady(playerId, image, currentFrame, totalFrames);
    }
}

void VideoPlayerManager::setRecording(int playerId, bool enable)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player) {
        return;
    }

    player->isRecording = enable;

    if (!enable && player->writer) {
        stopRecordingInternal(player);
        qDebug() << "[视频播放][信息] 录像已停止 (ID:" << playerId << ")";
    }
}

void VideoPlayerManager::setRecordPath(int playerId, const QString& path)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player) {
        return;
    }

    player->recordPath = path;
    qDebug() << "[视频播放][信息] 已设置录像存储路径:" << path << " (ID:" << playerId << ")";
}

void VideoPlayerManager::setCarDetect(int playerId, bool enable)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player) {
        return;
    }

    player->isCarDetectOn = enable;

    if (enable) {
        if (!player->carCascade.load("HCC_xml/cars.xml")) {
            qWarning() << "[视频播放][错误] 加载车辆检测模型失败 (ID:" << playerId << ")";
        }
    }

    qDebug() << "[图像算法][信息] 车辆检测算法已" << (enable ? "开启" : "关闭") << " (Player ID:" << playerId << ")";
}

void VideoPlayerManager::setLightDetect(int playerId, bool enable)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player) {
        return;
    }

    player->isLightDetectOn = enable;
    qDebug() << "[图像算法][信息] 红绿灯检测算法已" << (enable ? "开启" : "关闭") << " (Player ID:" << playerId << ")";
}

void VideoPlayerManager::setObstacleDetect(int playerId, bool enable)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player) {
        return;
    }

    player->isObstacleDetectOn = enable;
    qDebug() << "[图像算法][信息] 障碍物检测算法已" << (enable ? "开启" : "关闭") << " (Player ID:" << playerId << ")";
}

void VideoPlayerManager::setReverseMode(int playerId, bool enable)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player) {
        return;
    }

    player->isReverseMode = enable;
    qDebug() << "[图像算法][信息] 倒车辅助模式已" << (enable ? "开启" : "关闭") << " (Player ID:" << playerId << ")";
}

void VideoPlayerManager::setUserId(int playerId, int32_t userId)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player) {
        return;
    }

    player->userId = userId;
    qDebug() << "[视频播放][信息] 已设置用户ID:" << userId << " (Player ID:" << playerId << ")";
}

void VideoPlayerManager::stopRecordingInternal(VideoPlayer* player)
{
    if (player->writer) {
        player->writer->release();

        if (!player->currentRecordingPath.isEmpty()) {
            VideoStorageManager::getInstance()->addRecordedFile(player->currentRecordingPath);

            // 自动入库：使用内存预存的第一帧生成封面
            QString videoPath = player->currentRecordingPath;

            // 生成封面路径：RecordSave/xxx.avi -> RecordCovers/xxx.jpg
            QString coverPath = videoPath;
            coverPath.replace("RecordSave", "RecordCovers");
            QFileInfo fi(coverPath);
            coverPath = fi.path() + "/" + fi.completeBaseName() + ".jpg";

            // 确保封面目录存在
            QDir().mkpath(fi.path());

            // 使用内存中预存的第一帧生成封面（避免磁盘文件未完全释放的问题）
            if (!player->firstFrameOfSegment.empty()) {
                cv::imwrite(coverPath.toStdString(), player->firstFrameOfSegment);
                qDebug() << "[视频播放][信息] 已生成封面（内存预存法）:" << coverPath;

                // 上报视频元信息（协议2021）
                if (player->userId > 0) {
                    ProtocolBody::UploadVideoMetaReq req;
                    req.user_id = ProtocolDecoder::hostToNetwork32(player->userId);

                    QString videoName = fi.fileName();
                    ProtocolBody::FillFixed(req.video_name, 64, videoName.toUtf8().constData());
                    ProtocolBody::FillFixed(req.video_path, 256, videoPath.toUtf8().constData());
                    ProtocolBody::FillFixed(req.cover_path, 256, coverPath.toUtf8().constData());
                    ProtocolBody::FillFixed(req.cover_fmt, 4, "JPG");

                    QVector<QByteArray> packets = ProtocolDecoder::getInstance()->encode(
                        ProtocolBody::kFuncUploadVideoMeta, &req, sizeof(req)
                    );

                    WriteThread::getInstance()->sendData(packets);
                    qDebug() << "[视频播放][信息] 已上报视频元信息:" << videoName;
                }

                // 清空内存中的第一帧
                player->firstFrameOfSegment.release();
            } else {
                qWarning() << "[视频播放][警告] 内存中无预存的第一帧，无法生成封面:" << videoPath;
            }

            player->currentRecordingPath.clear();
        }

        delete player->writer;
        player->writer = nullptr;
    }

    player->recordCounter = 0;
}

void VideoPlayerManager::processFrame(int playerId, const cv::Mat& frame, cv::Mat& processedFrame)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player) {
        processedFrame = frame.clone();
        return;
    }

    processedFrame = frame.clone();

    if (player->isReverseMode) {
        VideoProcessor::drawReverseGuides(processedFrame);
        VideoProcessor::processReverseLogic(processedFrame, player->obstacleTracker);
    } else {
        if (player->isCarDetectOn) {
            VideoProcessor::detectCars(processedFrame, player->carCascade);
        }

        if (player->isLightDetectOn) {
            VideoProcessor::detectTrafficLights(processedFrame, player->trafficLightTracker);
        }

        if (player->isObstacleDetectOn) {
            std::vector<cv::Point> roiPoints = {
                cv::Point(140, 400),
                cv::Point(400, 400),
                cv::Point(540, 700),
                cv::Point(0, 700)
            };
            VideoProcessor::detectObstacles(processedFrame, roiPoints);
        }
    }

    VideoProcessor::drawWatermark(processedFrame);

    if (player->isRecording) {
        if (!player->writer || player->recordCounter >= 300) {
            if (player->writer) {
                stopRecordingInternal(player);
            }

            quint64 requiredSpace = 50 * 1024 * 1024;
            if (!VideoStorageManager::getInstance()->ensureFreeSpace(requiredSpace)) {
                qWarning() << "[视频播放][警告] 存储空间不足，无法创建新的录像文件";
                return;
            }

            QDir recordDir;
            if (!recordDir.exists(player->recordPath)) {
                if (recordDir.mkpath(player->recordPath)) {
                    qDebug() << "[视频播放][信息] 已创建录像存储目录:" << player->recordPath;
                } else {
                    qWarning() << "[视频播放][错误] 创建录像目录失败:" << player->recordPath;
                }
            }

            QString fileName = VideoProcessor::generateVideoFileName(player->recordPath, player->isReverseMode ? "reverse_" : "drive_");
            double fps = player->capture->get(cv::CAP_PROP_FPS);
            cv::Size frameSize = processedFrame.size();

            player->currentRecordingPath = fileName;

            player->writer = new cv::VideoWriter(
                fileName.toStdString(),
                cv::VideoWriter::fourcc('M', 'J', 'P', 'G'),
                fps > 0 ? fps : 30.0,
                frameSize
            );

            player->recordCounter = 0;

            if (player->writer->isOpened()) {
                qDebug() << "[视频播放][信息] 当前分段录制完成，正在开启下一段自动录像:" << fileName;
                // 立即备份当前分段的第一帧到内存（用于生成封面）
                player->firstFrameOfSegment = processedFrame.clone();
            } else {
                qWarning() << "[视频播放][错误] 创建录像文件失败:" << fileName;
                delete player->writer;
                player->writer = nullptr;
                player->currentRecordingPath.clear();
            }
        }

        if (player->writer && player->writer->isOpened()) {
            player->writer->write(processedFrame);
            player->recordCounter++;
        }
    }
}

void VideoPlayerManager::processFrame(int playerId, const cv::Mat& frame1, const cv::Mat& frame2, cv::Mat& processedFrame)
{
    QMutexLocker locker(&mutex);

    VideoPlayer* player = players.value(playerId, nullptr);
    if (!player) {
        processedFrame = cv::Mat();
        return;
    }

    // 拼接两路视频帧
    VideoProcessor::stitchReverseFrames(frame1, frame2, processedFrame);

    if (processedFrame.empty()) {
        return;
    }

    // 拼接模式不应用算法检测，直接绘制水印
    VideoProcessor::drawWatermark(processedFrame);

    // 录像逻辑
    if (player->isRecording) {
        if (!player->writer || player->recordCounter >= 300) {
            if (player->writer) {
                stopRecordingInternal(player);
            }

            quint64 requiredSpace = 50 * 1024 * 1024;
            if (!VideoStorageManager::getInstance()->ensureFreeSpace(requiredSpace)) {
                qWarning() << "[视频播放][警告] 存储空间不足，无法创建新的录像文件";
                return;
            }

            QDir recordDir;
            if (!recordDir.exists(player->recordPath)) {
                if (recordDir.mkpath(player->recordPath)) {
                    qDebug() << "[视频播放][信息] 已创建录像存储目录:" << player->recordPath;
                } else {
                    qWarning() << "[视频播放][错误] 创建录像目录失败:" << player->recordPath;
                }
            }

            QString fileName = VideoProcessor::generateVideoFileName(player->recordPath, "aerial_");
            double fps = player->capture->get(cv::CAP_PROP_FPS);
            cv::Size frameSize = processedFrame.size();

            player->currentRecordingPath = fileName;

            player->writer = new cv::VideoWriter(
                fileName.toStdString(),
                cv::VideoWriter::fourcc('M', 'J', 'P', 'G'),
                fps > 0 ? fps : 30.0,
                frameSize
            );

            player->recordCounter = 0;

            if (player->writer->isOpened()) {
                qDebug() << "[视频播放][信息] 当前分段录制完成，正在开启下一段自动录像:" << fileName;
                // 立即备份当前分段的第一帧到内存（用于生成封面）
                player->firstFrameOfSegment = processedFrame.clone();
            } else {
                qWarning() << "[视频播放][错误] 创建录像文件失败:" << fileName;
                delete player->writer;
                player->writer = nullptr;
                player->currentRecordingPath.clear();
            }
        }

        if (player->writer && player->writer->isOpened()) {
            player->writer->write(processedFrame);
            player->recordCounter++;
        }
    }
}
