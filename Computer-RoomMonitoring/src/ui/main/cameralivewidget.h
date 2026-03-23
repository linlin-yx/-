#ifndef CAMERALIVEWIDGET_H
#define CAMERALIVEWIDGET_H

#include <QWidget>
#include <QPixmap>
#include <QImage>

/**
 * @brief CameraLiveWidget 实时摄像头画面显示控件
 *
 * 功能：
 * - 提供槽函数 onFrame(const QImage&) 接收实时帧
 * - 内部保存为 QPixmap
 * - 在 paintEvent 中按控件大小缩放绘制
 */
class CameraLiveWidget : public QWidget
{
    Q_OBJECT
public:
    explicit CameraLiveWidget(QWidget *parent = nullptr);

public slots:
    /**
     * @brief onFrame 接收一帧图像并触发重绘
     * @param img 输入：摄像头采集到的图像帧（QImage）
     */
    void onFrame(const QImage &img);

protected:
    /**
    * @brief paintEvent 绘制当前帧
    * @param event 输入：绘图事件
    *
    * 逻辑：
    * - 若当前无 pixmap，则不绘制
    * - 将 pixmap 按控件大小缩放（不保持比例，铺满）
    */
    void paintEvent(QPaintEvent *event) override;

private:
    QPixmap m_pix;
};

#endif // CAMERALIVEWIDGET_H
