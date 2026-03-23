#ifndef VIDEOPLAYERWIDGET_H
#define VIDEOPLAYERWIDGET_H

#include <QWidget>
#include <QPixmap>
#include <QSlider>
#include <QToolButton>
#include <QComboBox>
#include <QPushButton>
#include <QMutex>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QFileInfo>
#include <QDebug>
#include <QLabel>
#include "playthread.h"

/**
 * @brief VideoPlayerWidget 录像播放控件
 *
 * 功能：
 * - 使用 PlayThread 解码视频（H264 等）
 * - 显示实时图像帧
 * - 提供进度条拖动、倍速、播放模式等功能
 * - 支持：单集循环 / 自动下一集 / 随机播放
 * - 可发出“导出视频”请求
 */

class VideoPlayerWidget : public QWidget
{
    Q_OBJECT
public:
    explicit VideoPlayerWidget(QWidget *parent = nullptr);
    ~VideoPlayerWidget() override;

    /**
    * @brief openFile 打开一个视频并开始播放
    * @param filePath 输入：视频路径
    * @param durationSec 输入：数据库中的记录时长（用于进度显示）
    */
    void openFile(const QString &filePath,qint64 durationSec = -1);

    // 当前播放的文件路径
    QString currentFile() const;
    void initUI();
    void initConnect();

    /**
     * @brief setPlayModeSingleLoop 设置播放模式为单集循环
     */
    void setPlayModeSingleLoop();

signals:
    // 当前视频播放完后，根据播放模式通知外层处理
    void requestNextAuto();      // 自动播放“下一集”
    void requestNextRandom();    // 随机播放下一条

    // 导出当前视频
    void exportRequested(const QString &filePath);

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onFrame(const QImage &img); // 收到视频帧绘制
    void onProgressUpdated(int percent); // 收到播放进度
    void onThreadFinished();   // 当前视频播放结束

    void onPlayPauseClicked();
    void onSpeedChanged(int index);
    void onSliderPressed();
    void onSliderReleased();

    void onExportClicked();

private:
    void startThread();
    void stopThread();
    void releaseThread();
    void updatePlayPauseText();
    void updateVideoLabelPixmap();
private:
    // 显示区域 + 控件
    QLabel      *m_videoLabel      = nullptr; // 视频画面
    QPixmap     m_pix;
    QSlider    *m_progressSlider = nullptr;
    QToolButton *m_playPauseBtn  = nullptr;
    QComboBox  *m_modeBox        = nullptr;   // 播放模式
    QComboBox  *m_speedBox       = nullptr;   // 倍速
    QPushButton *m_exportBtn     = nullptr;

    // 播放线程
    PlayThread *m_thread         = nullptr;
    QString     m_currentFile;
    bool        m_isPlaying      = false;     // 我们自己维护的“正在播放”状态
    bool        m_sliderPressed  = false;
    qint64      m_totalDurationFromDbSec = -1;

    enum PlayMode {
        SingleLoop = 0,   // 单集循环（播放完重头再来）
        AutoNext,         // 播完自动下一集
        RandomPlay        // 播完随机选一集
    };
};

#endif // VIDEOPLAYERWIDGET_H
