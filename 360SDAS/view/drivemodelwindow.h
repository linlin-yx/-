#ifndef DRIVEMODELWINDOW_H
#define DRIVEMODELWINDOW_H

#include <QWidget>
#include <QPaintEvent>
#include <QShowEvent>
#include <QHideEvent>
#include <QImage>
#include <QTimer>
#include <QMutex>
#include "TcpClient/protocol_body.h"

namespace Ui {
class DriveModelWindow;
}

class DriveModelWindow : public QWidget
{
    Q_OBJECT

public:
    explicit DriveModelWindow(QWidget *parent = nullptr);
    ~DriveModelWindow();

    // 设置当前登录用户的 ID
    void setUserId(int32_t userId);

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private slots:
    void onFrameReady(int playerId, const QImage& frame, int currentFrame, int totalFrames);
    void onCarDetectModeClicked();
    void onLightDetectModeClicked();
    void onUploadTimer();  // 15秒定时器槽函数
    void onUploadFeatureResp(const ProtocolBody::UploadFeatureResp& resp);  // 上传响应

private:
    Ui::DriveModelWindow *ui;
    int carPlayerId;
    int lightPlayerId;
    int32_t userId;  // 登录用户 ID

    // 定时器
    QTimer* uploadTimer;

    // 保存最新帧（用于截图上传）
    QImage lastCarFrame;
    QImage lastLightFrame;
    QMutex frameMutex;  // 帧数据互斥锁
};

#endif // DRIVEMODELWINDOW_H
