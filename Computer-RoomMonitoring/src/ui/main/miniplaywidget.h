#ifndef MINIPLAYWIDGET_H
#define MINIPLAYWIDGET_H

#include <QWidget>
#include <QPixmap>
#include <QMutex>
#include "thread/playthread.h"


/**
 * @brief MiniPlayWidget 小型视频循环播放控件
 *
 * 功能：
 * - 启动 PlayThread 解码本地视频文件
 * - 通过 onFrame() 接收图像并绘制
 * - 支持循环播放、随控件大小缩放显示
 *
 * 用于多通道摄像头中无真实摄像头时展示“模拟 Demo 视频”。
 */
class MiniPlayWidget : public QWidget
{
    Q_OBJECT
public:
    /**
     * @brief MiniPlayWidget 构造函数
     * @param videoPath 输入：要播放的视频文件路径
     * @param parent 输入：父对象
     */
    explicit MiniPlayWidget(const QString &videoPath,
                            QWidget *parent = nullptr);
    ~MiniPlayWidget() override;

    // 启动/停止播放（循环播放）
    void start();
    void stop();

    /**
     * @brief setLoopEnabled 设置是否循环播放
     * @param enabled 输入：true=循环，false=只播放一次
     */

    void setLoopEnabled(bool enabled) { m_loop = enabled; }

protected:
    /**
     * @brief paintEvent 重绘事件，根据控件大小缩放当前帧
     */
    void paintEvent(QPaintEvent *event) override;

private slots:
    void onFrame(const QImage &img);
    void onThreadFinished();

private:
    /**
     * @brief releaseThread 停止并销毁内部播放线程
     */
    void releaseThread();

private:
    QString    m_videoPath;
    PlayThread *m_thread   = nullptr;
    QPixmap    m_pix;
    bool       m_loop      = true;   // 默认开启循环
};

#endif // MINIPLAYWIDGET_H
