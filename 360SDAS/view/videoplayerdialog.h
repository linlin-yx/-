#ifndef VIDEOPLAYERDIALOG_H
#define VIDEOPLAYERDIALOG_H

#include <QDialog>
#include <QImage>
#include <QTimer>
#include <cstdint>

namespace Ui {
class VideoPlayerDialog;
}

// 前置声明
struct VideoPlayer;

class VideoPlayerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit VideoPlayerDialog(const QString& videoPath, int videoId, const QString& videoName,
                               double startSeconds = 0, int totalFrames = 0, int32_t userId = 0, QWidget *parent = nullptr);
    ~VideoPlayerDialog();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onPlayPauseClicked();
    void onSpeedChanged(int index);
    void onScreenshotClicked();
    void onSliderPressed();
    void onSliderReleased();
    void onSliderValueChanged(int value);

    // 播放器信号处理
    void onFrameReady(int playerId, const QImage& frame, int currentFrame, int totalFrames);

private:
    void initUI();
    void updateTimeLabels(int currentFrame, int totalFrames);
    void uploadPlayRecord(int currentFrame, int totalFrames);
    QString formatTime(int seconds);
    void showEvent(QShowEvent *event) override;

    Ui::VideoPlayerDialog *ui;

    QString videoPath_;
    int videoId_;
    QString videoName_;
    double startSeconds_;   // 断点续播起始时间（秒）
    int startFrame_;       // 断点续播起始帧
    int totalFrames_;      // 总帧数
    int currentFrame_;     // 当前帧

    int playerId_;        // VideoPlayerManager 播放器ID
    bool isPlaying_;
    bool isSeeking_;     // 是否正在拖动进度条
    double fps_;
    int32_t userId_;     // 用户ID
};

#endif // VIDEOPLAYERDIALOG_H
