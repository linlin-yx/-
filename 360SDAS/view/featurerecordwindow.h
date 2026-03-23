#ifndef FEATURERECORDWINDOW_H
#define FEATURERECORDWINDOW_H

#include <QWidget>
#include <QPaintEvent>
#include <QListWidgetItem>
#include <QImage>
#include <QShowEvent>
#include <QPushButton>
#include <QLabel>
#include <vector>
#include <QString>
#include <QMap>
#include "TcpClient/protocol_body.h"

namespace Ui {
class FeatureRecordWindow;
}

class ProtocolDecoder;

// 前置声明：特征记录卡片数据结构
struct FeatureCardRow
{
    QWidget *container = nullptr;
    QWidget *cards[3] = { nullptr, nullptr, nullptr };
    QListWidgetItem *item = nullptr;
};

class FeatureRecordWindow : public QWidget
{
    Q_OBJECT

public:
    explicit FeatureRecordWindow(QWidget *parent = nullptr);
    ~FeatureRecordWindow();

    // 设置用户ID
    void setUserId(int32_t id) { userId_ = id; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;  // 窗口显示时加载数据
    bool eventFilter(QObject *obj, QEvent *event) override;  // 事件过滤器，处理双击

private slots:
    void onBackToListClicked();  // 返回按钮槽函数
    void onLoadMoreClicked();     // 加载更多槽函数

    // 2003 响应：特征图片列表
    void onFeatureImageListRespReceived(const ProtocolBody::GetFeatureImageListRespHeader& header,
                                      const std::vector<ProtocolBody::FeatureImageItem>& items);

    // 2004 响应：图片数据
    void onFeatureImageRespReceived(uint32_t transId, const ProtocolBody::GetFeatureImageRespFixed& header,
                                   const std::vector<uint8_t>& imageData);

private:
    void addEmptyRow();
    void createPlaceholderCard(const QString& flowId, const QString& time, int row, int col);  // 创建占位卡片

    void showDetailPage(const QImage& img, const QString& time);  // 显示详情页

    // 发送 2003 请求：获取特征图片列表
    void requestFeatureImageList(int offset, int limit);

    // 发送 2004 请求：获取单张图片数据
    void requestFeatureImage(const QString& flowId);

    // 更新卡片图片（根据 update_flowid 匹配）
    void updateCardImage(const QString& flowId, const QImage& image);

    // 获取占位图
    QImage getPlaceholderImage();

private:
    Ui::FeatureRecordWindow *ui;

    // 分页变量
    int32_t userId_ = 0;           // 用户ID
    int currentOffset_ = 0;       // 当前偏移量
    int pageSize_ = 9;            // 每页显示数量
    int totalRecords_ = 0;        // 总记录数
    int loadedCount_ = 0;         // 已加载数量
    bool isLoading_ = false;      // 加载状态锁，防止重复请求

    // UI 控件
    QPushButton* btnLoadMore_ = nullptr;  // 加载更多按钮
    QLabel* statusLabel_ = nullptr;       // 状态提示标签

    // 2004 请求映射表（trans_id -> flowId）
    QMap<uint32_t, QString> m_transToFlowId;  // 交易序号与图片ID的对应关系
};

#endif // FEATURERECORDWINDOW_H
