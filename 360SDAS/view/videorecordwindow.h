#ifndef VIDEORECORDWINDOW_H
#define VIDEORECORDWINDOW_H

#include <QWidget>
#include <QPaintEvent>
#include <QListWidgetItem>
#include <QPushButton>
#include <QLabel>
#include <QVector>
#include <cstdint>
#include "TcpClient/protocol_body.h"

namespace Ui {
class VideoRecordWindow;
}

// 前置声明
struct VideoCardRow
{
    QWidget *container = nullptr;
    QWidget *cards[2] = { nullptr, nullptr };
    QListWidgetItem *item = nullptr;
};

// 视频信息
struct VideoInfo {
    int32_t videoId;
    QString videoName;
    QString videoPath;
    QString coverPath;
    int32_t videoSeek;      // 上次播放到第几秒
    int32_t videoDuration;  // 总时长(秒)
    bool fileExists;        // 视频文件是否存在
};

class VideoRecordWindow : public QWidget
{
    Q_OBJECT

public:
    explicit VideoRecordWindow(QWidget *parent = nullptr);
    ~VideoRecordWindow();

    // 设置用户ID
    void setUserId(int32_t id) { userId_ = id; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;

private slots:
    void onLoadMoreClicked();
    void onPlayClicked(const VideoInfo& videoInfo);
    void onPlayRecordRespReceived(const ProtocolBody::GetPlayRecordResp& resp);
    void onVideoListRespReceived(const ProtocolBody::GetVideoListRespHeader& header,
                                  const std::vector<ProtocolBody::VideoItem>& items);

private:
    void initVideoCards();
    void addEmptyRow();
    void createVideoCard(const VideoInfo& info, int row, int col);
    void requestVideoList(int offset, int limit);
    void requestPlayRecord(int videoId);

private:
    Ui::VideoRecordWindow *ui;

    int32_t userId_ = 0;
    int currentOffset_ = 0;
    int pageSize_ = 6;            // 首次加载 6 条（3 行）
    int loadedCount_ = 0;        // 已加载数量
    int totalRecords_ = 0;       // 总记录数
    int m_dataRowCount = 0;      // 当前已有的数据行数量

    QPushButton *loadMoreBtn_;    // 加载更多按钮
    QLabel *statusLabel_;        // 状态标签

    QVector<VideoInfo> videoList_;
    QMap<int32_t, VideoInfo> videoInfoMap_; // videoId -> VideoInfo
};

#endif // VIDEORECORDWINDOW_H
