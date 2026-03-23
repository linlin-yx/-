#include "videorecordwindow.h"
#include "ui_videorecordwindow.h"
#include "videoplayerdialog.h"
#include "TcpClient/socketconnect.h"
#include "TcpClient/writethread.h"
#include "TcpClient/protocol_decoder.h"
#include "TcpClient/protocol_body.h"
#include <QPainter>
#include <QLinearGradient>
#include <QPushButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPixmap>
#include <QFileInfo>
#include <QDebug>
#include <QMessageBox>
#include <QElapsedTimer>
#include <QCoreApplication>

Q_DECLARE_METATYPE(VideoInfo)

VideoRecordWindow::VideoRecordWindow(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::VideoRecordWindow)
{
    // 明确设置分页参数
    pageSize_ = 6;  // 首次加载 6 条（3 行 × 2 列）

    ui->setupUi(this);

    ui->verticalLayout->setStretch(0, 0);
    ui->verticalLayout->setStretch(1, 1);

    ui->videoListWidget->setSelectionMode(QAbstractItemView::NoSelection);
    ui->videoListWidget->setFocusPolicy(Qt::NoFocus);
    ui->videoListWidget->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    ui->videoListWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->videoListWidget->setSpacing(10);

    initVideoCards();

    // 连接 ProtocolDecoder 信号
    connect(ProtocolDecoder::getInstance(), &ProtocolDecoder::getPlayRecordRespReceived,
            this, &VideoRecordWindow::onPlayRecordRespReceived);
    connect(ProtocolDecoder::getInstance(), &ProtocolDecoder::getVideoListRespReceived,
            this, &VideoRecordWindow::onVideoListRespReceived);
}

VideoRecordWindow::~VideoRecordWindow()
{
    delete ui;
}

void VideoRecordWindow::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);

    QPainter painter(this);

    QLinearGradient gradient(0, 0, width(), height());
    gradient.setColorAt(0, QColor(135, 206, 250));
    gradient.setColorAt(1, QColor(173, 216, 230));

    painter.fillRect(rect(), gradient);
}

void VideoRecordWindow::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);

    // 未登录时提示用户
    if (userId_ <= 0) {
        statusLabel_->setText("请先登录");
        statusLabel_->setVisible(true);
        loadMoreBtn_->setVisible(false);
        return;
    }

    // 窗口显示时，如果列表为空且已登录，则加载第一页数据
    if (ui->videoListWidget->count() == 0 && currentOffset_ == 0) {
        requestVideoList(currentOffset_, pageSize_);
    }
}

void VideoRecordWindow::initVideoCards()
{
    // 加载更多按钮
    loadMoreBtn_ = new QPushButton("加载更多", this);
    loadMoreBtn_->setMinimumHeight(40);
    loadMoreBtn_->setStyleSheet(
        "QPushButton {"
        "   background-color: #5DADE2;"
        "   color: white;"
        "   border: none;"
        "   border-radius: 5px;"
        "   padding: 10px 20px;"
        "   font-size: 14px;"
        "   font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "   background-color: #4AC8E0;"
        "}"
        "QPushButton:pressed {"
        "   background-color: #3BB0C8;"
        "}"
    );
    connect(loadMoreBtn_, &QPushButton::clicked, this, &VideoRecordWindow::onLoadMoreClicked);

    // 创建状态标签
    statusLabel_ = new QLabel("", this);
    statusLabel_->setAlignment(Qt::AlignCenter);
    statusLabel_->setStyleSheet("color: #7F8C8D; font-size: 12px; padding: 5px;");
    statusLabel_->setVisible(false);

    // 将按钮和标签添加到主布局底部（不在 videoListWidget 中）
    // 优势：按钮永远悬浮在列表最下方，不会因为卡片增减导致位置错乱
    QVBoxLayout* mainLayout = qobject_cast<QVBoxLayout*>(this->layout());
    if (mainLayout) {
        mainLayout->insertWidget(mainLayout->count() - 1, statusLabel_);
        mainLayout->addWidget(loadMoreBtn_);
        loadMoreBtn_->setVisible(false);  // 初始隐藏，有数据时才显示
    }
}

void VideoRecordWindow::addEmptyRow()
{
    VideoCardRow row;

    row.container = new QWidget(ui->videoListWidget);
    auto *h = new QHBoxLayout(row.container);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(15);

    for (int i = 0; i < 2; ++i) {
        row.cards[i] = new QWidget(row.container);
        row.cards[i]->setMinimumSize(450, 250);
        row.cards[i]->setStyleSheet("QWidget {"
                                    "background-color: white;"
                                    "border-radius: 10px;"
                                    "}"
                                    "QWidget:hover {"
                                    "background-color: #F8F9F9;"
                                    "}");

        // 创建后立即隐藏，有数据时才显示
        row.cards[i]->hide();

        h->addWidget(row.cards[i], 1);
    }

    row.item = new QListWidgetItem(ui->videoListWidget);
    // 显式设置固定高度，避免 sizeHint 为 0 导致界面空白
    row.item->setSizeHint(QSize(ui->videoListWidget->width(), 260));

    ui->videoListWidget->addItem(row.item);
    ui->videoListWidget->setItemWidget(row.item, row.container);
}

void VideoRecordWindow::createVideoCard(const VideoInfo& info, int row, int col)
{
    // 使用 m_dataRowCount 判断是否需要创建新行
    while (row >= m_dataRowCount) {
        addEmptyRow();
        m_dataRowCount++;
    }

    QListWidgetItem *item = ui->videoListWidget->item(row);
    QWidget *container = ui->videoListWidget->itemWidget(item);

    if (!container) return;

    QHBoxLayout *hLayout = qobject_cast<QHBoxLayout*>(container->layout());
    if (!hLayout) return;

    QWidget *card = hLayout->itemAt(col)->widget();
    if (!card) return;

    // 检查卡片是否已有布局，避免重复创建和误删
    QHBoxLayout *cardLayout = qobject_cast<QHBoxLayout*>(card->layout());

    QLabel *iconLabel = nullptr;
    QLabel *nameLabel = nullptr;
    QLabel *progressLabel = nullptr;
    QPushButton *playBtn = nullptr;

    if (!cardLayout) {
        // 首次创建卡片，新建布局
        cardLayout = new QHBoxLayout(card);
        cardLayout->setContentsMargins(15, 15, 15, 15);
        cardLayout->setSpacing(20);

        // 左侧封面图
        iconLabel = new QLabel();
        iconLabel->setObjectName("iconLabel");
        iconLabel->setFixedSize(280, 200);
        iconLabel->setAlignment(Qt::AlignCenter);
        cardLayout->addWidget(iconLabel);

        // 右侧信息区
        QVBoxLayout *textLayout = new QVBoxLayout();
        textLayout->setSpacing(10);

        // 视频名称
        nameLabel = new QLabel(info.videoName);
        nameLabel->setObjectName("nameLabel");
        nameLabel->setFont(QFont("Arial", 11, QFont::Bold));
        nameLabel->setStyleSheet("color: #2C3E50;");
        textLayout->addWidget(nameLabel);

        // 播放进度
        QString progressText;
        if (info.videoDuration > 0) {
            int percent = (info.videoSeek * 100) / info.videoDuration;
            progressText = QString("已观看 %1%").arg(percent);
        } else {
            progressText = "未观看";
        }

        progressLabel = new QLabel(progressText);
        progressLabel->setObjectName(QString("progressLabel_%1").arg(info.videoId));
        progressLabel->setFont(QFont("Arial", 10));
        progressLabel->setStyleSheet("color: #3498DB;");
        textLayout->addWidget(progressLabel);

        textLayout->addStretch();

        // 播放按钮
        playBtn = new QPushButton("播放");
        playBtn->setObjectName("playBtn");
        playBtn->setStyleSheet(
            "QPushButton {"
            "   background-color: #3498DB;"
            "   color: white;"
            "   border: none;"
            "   border-radius: 5px;"
            "   padding: 8px 20px;"
            "   font-size: 12px;"
            "}"
            "QPushButton:hover {"
            "   background-color: #2980B9;"
            "}"
            "QPushButton:disabled {"
            "   background-color: #BDC3C7;"
            "   color: #7F8C8D;"
            "}"
        );
        playBtn->setProperty("videoInfo", QVariant::fromValue(info));
        connect(playBtn, &QPushButton::clicked, [this, info]() {
            onPlayClicked(info);
        });
        textLayout->addWidget(playBtn);

        cardLayout->addLayout(textLayout);
        cardLayout->addStretch();
    } else {
        // 卡片已有布局，通过 findChild 获取已有控件
        iconLabel = card->findChild<QLabel*>("iconLabel");
        nameLabel = card->findChild<QLabel*>("nameLabel");
        progressLabel = card->findChild<QLabel*>(QString("progressLabel_%1").arg(info.videoId));
        playBtn = card->findChild<QPushButton*>("playBtn");

        if (nameLabel) {
            nameLabel->setText(info.videoName);
        }
    }

    // 更新封面图（新增或更新）
    if (iconLabel) {
        // 对封面路径进行 trimmed() 处理，去除可能的空格和特殊字符
        QString trimmedCoverPath = info.coverPath.trimmed();
        QFileInfo coverFi(trimmedCoverPath);
        if (coverFi.exists()) {
            QPixmap pixmap(trimmedCoverPath);
            if (!pixmap.isNull()) {
                QPixmap scaledPixmap = pixmap.scaled(iconLabel->size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
                iconLabel->setPixmap(scaledPixmap);
                iconLabel->setStyleSheet("");
            } else {
                iconLabel->setText("📹");
                iconLabel->setStyleSheet("QLabel {font-size: 60px; background-color: #E8F6F3; border-radius: 8px;}");
            }
        } else {
            iconLabel->setText("📹");
            iconLabel->setStyleSheet("QLabel {font-size: 60px; background-color: #E8F6F3; border-radius: 8px;}");
        }
    }

    // 根据视频文件是否存在，更新播放按钮和进度文字
    if (progressLabel) {
        if (!info.fileExists) {
            // 视频文件不存在
            progressLabel->setText("文件已丢失");
            progressLabel->setStyleSheet("color: #E74C3C; font-weight: bold;");
        } else if (info.videoDuration > 0) {
            int percent = (info.videoSeek * 100) / info.videoDuration;
            progressLabel->setText(QString("已观看 %1%").arg(percent));
            progressLabel->setStyleSheet("color: #3498DB;");
        } else {
            progressLabel->setText("未观看");
            progressLabel->setStyleSheet("color: #3498DB;");
        }
    }

    if (playBtn) {
        if (!info.fileExists) {
            // 视频文件不存在，禁用播放按钮
            playBtn->setEnabled(false);
        } else {
            playBtn->setEnabled(true);
        }
    }

    // 显示卡片（有数据时才显示）
    card->show();
}

void VideoRecordWindow::onLoadMoreClicked()
{
    if (userId_ <= 0) {
        return;
    }

    // 禁用按钮并提供视觉反馈
    loadMoreBtn_->setEnabled(false);
    loadMoreBtn_->setText("正在请求...");

    // 加载更多：每次加载 2 条（1 行）或 4 条（2 行），确保完整行
    // 如果已加载的是 6 的倍数，加载 4 条；否则加载 2 条补齐
    int loadCount = (loadedCount_ % 6 == 0) ? 4 : 2;
    requestVideoList(loadedCount_, loadCount);
}

void VideoRecordWindow::onPlayClicked(const VideoInfo& videoInfo)
{
    // 打开播放窗口前，先请求播放记录以获取断点续播位置
    requestPlayRecord(videoInfo.videoId);

    // 等待一小段时间让播放记录响应到达（同步等待，最多500ms）
    QElapsedTimer timer;
    timer.start();
    while (videoInfoMap_[videoInfo.videoId].videoDuration <= 0 && timer.elapsed() < 500) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    }

    // 使用更新后的 videoSeek 打开播放窗口
    VideoPlayerDialog *dialog = new VideoPlayerDialog(
        videoInfo.videoPath,
        videoInfo.videoId,
        videoInfo.videoName,
        videoInfoMap_[videoInfo.videoId].videoSeek,  // 直接传递秒数
        0, // totalFrames 将在对话框内获取
        userId_,
        this
    );
    dialog->exec();
    delete dialog;

    // 重新请求播放记录以更新进度
    requestPlayRecord(videoInfo.videoId);
}

void VideoRecordWindow::onPlayRecordRespReceived(const ProtocolBody::GetPlayRecordResp& resp)
{
    int videoId = resp.video_id;
    int seekSec = resp.video_seek;
    int durationSec = resp.video_duration;

    qDebug() << "[视频回放][播放记录] 收到播放记录响应 - videoId:" << videoId
             << ", seek:" << seekSec << "秒, duration:" << durationSec << "秒";

    if (videoInfoMap_.contains(videoId)) {
        VideoInfo &info = videoInfoMap_[videoId];
        info.videoSeek = seekSec;
        info.videoDuration = durationSec;

        qDebug() << "[视频回放][播放记录] 更新视频信息 - videoId:" << videoId
                 << ", videoSeek:" << info.videoSeek << ", videoDuration:" << info.videoDuration;

        // 直接通过 findChild 查找并更新进度标签，避免重绘闪烁
        QString progressObjectName = QString("progressLabel_%1").arg(videoId);
        QLabel *progressLabel = findChild<QLabel*>(progressObjectName);
        if (progressLabel) {
            QString progressText;
            if (info.videoDuration > 0) {
                int percent = (info.videoSeek * 100) / info.videoDuration;
                progressText = QString("已观看 %1%").arg(percent);
            } else {
                progressText = "未观看";
            }
            progressLabel->setText(progressText);
        }
    } else {
        qDebug() << "[视频回放][警告] 未找到视频信息 - videoId:" << videoId;
    }
}

void VideoRecordWindow::onVideoListRespReceived(const ProtocolBody::GetVideoListRespHeader& header,
                                                  const std::vector<ProtocolBody::VideoItem>& items)
{
    if (header.result != 1) {
        statusLabel_->setText("获取视频列表失败");
        statusLabel_->setVisible(true);
        qDebug() << "[视频回放][错误] 获取视频列表失败";
        return;
    }

    if (header.count == 0) {
        statusLabel_->setText("暂无视频");
        statusLabel_->setVisible(true);
        loadMoreBtn_->setVisible(false);
        return;
    }

    // 计算本次添加的起始索引
    int startIndex = loadedCount_;

    // 如果是第一页数据（startIndex == 0），清空列表并重置计数
    if (startIndex == 0) {
        ui->videoListWidget->clear();
        m_dataRowCount = 0;
        videoList_.clear();
        videoInfoMap_.clear();
        loadedCount_ = 0;
    }

    // 更新已加载数量
    loadedCount_ += header.count;

    // 清空状态提示
    statusLabel_->setVisible(false);

    // 为每个 item 创建视频卡片
    for (size_t i = 0; i < items.size(); ++i) {
        // 边界检查保护
        if (i >= items.size()) break;

        const auto& item = items[i];

        VideoInfo info;
        info.videoId = item.video_id;
        info.videoName = QString::fromUtf8(item.video_name);
        info.videoPath = QString::fromUtf8(item.video_path).trimmed();
        info.coverPath = QString::fromUtf8(item.cover_path).trimmed();
        info.videoSeek = 0;
        info.videoDuration = 0;

        // 检查视频文件是否存在
        QFileInfo videoFi(info.videoPath);
        info.fileExists = videoFi.exists();

        videoList_.append(info);
        videoInfoMap_[info.videoId] = info;

        // 两列布局：行 = 索引 / 2，列 = 索引 % 2
        int row = (startIndex + static_cast<int>(i)) / 2;
        int col = (startIndex + static_cast<int>(i)) % 2;
        createVideoCard(info, row, col);

        // 请求播放记录
        requestPlayRecord(info.videoId);
    }

    // 更新"加载更多"按钮状态
    loadMoreBtn_->setEnabled(true);  // 恢复按钮可用状态

    if (header.count < 2) {
        // 返回数量少于请求量，说明没有更多数据了
        statusLabel_->setText("已加载全部数据");
        statusLabel_->setVisible(true);
        loadMoreBtn_->hide();
    } else {
        // 还有更多数据
        loadMoreBtn_->show();
        loadMoreBtn_->setText("加载更多");  // 恢复按钮文字
        statusLabel_->setText(QString("已加载 %1 条").arg(loadedCount_));
        statusLabel_->setVisible(true);
    }

    qDebug() << "[视频回放][信息] 收到视频列表，本次" << header.count << "条，总计" << loadedCount_ << "条";
}

void VideoRecordWindow::requestVideoList(int offset, int limit)
{
    if (userId_ <= 0) return;

    ProtocolBody::GetVideoListReq req;
    req.user_id = ProtocolDecoder::hostToNetwork32(userId_);
    req.offset = ProtocolDecoder::hostToNetwork32(offset);
    req.limit = ProtocolDecoder::hostToNetwork32(limit);

    QVector<QByteArray> packets = ProtocolDecoder::getInstance()->encode(
        ProtocolBody::kFuncGetVideoList, &req, sizeof(req)
    );

    WriteThread::getInstance()->sendData(packets);
    qDebug() << "[视频回放][信息] 已请求视频列表，offset:" << offset << "limit:" << limit;
}

void VideoRecordWindow::requestPlayRecord(int videoId)
{
    if (userId_ <= 0) return;

    ProtocolBody::GetPlayRecordReq req;
    req.user_id = ProtocolDecoder::hostToNetwork32(userId_);
    req.video_id = ProtocolDecoder::hostToNetwork32(videoId);

    QVector<QByteArray> packets = ProtocolDecoder::getInstance()->encode(
        ProtocolBody::kFuncGetPlayRecord, &req, sizeof(req)
    );

    // 统一使用 WriteThread 发送数据
    WriteThread::getInstance()->sendData(packets);
}
