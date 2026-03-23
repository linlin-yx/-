#ifndef CENTERVIDEOPANEL_H
#define CENTERVIDEOPANEL_H

#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QResizeEvent>
#include <QIcon>
#include <QSize>
#include <QToolButton>

#include "cameralivewidget.h"
#include "controller/videocontroller.h"
#include "miniplaywidget.h"

/**
 * @brief CenterVideoPanel 主界面中间“多通道视频监控面板”
 *
 * 负责：
 * - 上方标题栏（系统标题、副标题）
 * - 中间 2×2 四通道视频区域（1 路实时 + 3 路 demo）
 * - 下方控制按钮（单通道/多通道切换、视频列表、系统设置）
 *
 * 与外部交互：
 * - 通过 settingsRequested / videoListRequested 信号通知主界面打开对应窗口
 * - 订阅 VideoController::frameReady 信号显示实时画面
 */

class CenterVideoPanel : public QWidget
{
    Q_OBJECT
public:
    explicit CenterVideoPanel(QWidget *parent = nullptr);

    /**
     * @brief startDemoChannels 根据摄像头配置开启/显示 demo 播放器
     *
     * 逻辑：
     * - 有真实摄像头的通道：显示直播控件，隐藏 demo
     * - 无真实摄像头的通道：隐藏直播控件，显示 demo 并播放
     */
    void startDemoChannels();
    void stopDemoChannels();
    ~CenterVideoPanel() override;
private:
    void initUi();
    void initLayout();
    void initConnect();

    /**
     * @brief switchToSingleChannel 切换到单通道放大模式
     * @param channelNo 输入：要放大的通道号（1~4）
     */
    void switchToSingleChannel(int channelNo);

    /**
    * @brief switchToQuadView 切换回 2×2 四画面模式
    */
    void switchToQuadView();
private slots:
    void onSingleChannelClicked();   // 单通道显示
    void onMultiChannelClicked();    // 多通道显示
    /**
     * @brief onVideoListClicked 视频列表按钮槽函数，向外发出 videoListRequested
     */
    void onVideoListClicked();       // 视频列表

    /**
     * @brief onSettingsClicked 设置按钮槽函数，向外发出 settingsRequested
     */
    void onSettingsClicked();        // 设置


protected:
    /**
     * @brief resizeEvent 固定视频区域为 16:9 比例的自适应高度
     * @param event 输入：尺寸改变事件
     */
    void resizeEvent(QResizeEvent *event) override;

    /**
     * @brief eventFilter 过滤 4 个通道的鼠标点击，用于点击切换单/多画面
     * @param watched 输入：被监视的对象
     * @param event 输入：事件对象
     * @return true=事件已处理，false=交由父类继续处理
     */
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void settingsRequested();   // 请求打开系统设置
    void videoListRequested();  // 请求打开视频列表

private:
    QFrame *m_titleBar         = nullptr; // 标题
    QLabel *m_titleLabel       = nullptr;
    QLabel *m_subTitleLabel    = nullptr;

    QFrame *m_videoPanel       = nullptr; // 四通道视频区域
    QGridLayout *m_videoGrid    = nullptr;
    QFrame *m_channel1         = nullptr;
    QFrame *m_channel2         = nullptr;
    QFrame *m_channel3         = nullptr;
    QFrame *m_channel4         = nullptr;

    MiniPlayWidget *m_demoPlayer2 = nullptr;
    MiniPlayWidget *m_demoPlayer3 = nullptr;
    MiniPlayWidget *m_demoPlayer4 = nullptr;

    CameraLiveWidget *m_channel1View = nullptr;
    CameraLiveWidget *m_channel2View = nullptr;
    CameraLiveWidget *m_channel3View = nullptr;
    CameraLiveWidget *m_channel4View = nullptr;


    QFrame *m_controlPanel     = nullptr; // 操作按钮区域
    QToolButton *m_singleChannelBtn   = nullptr;
    QToolButton *m_multiChannelBtn    = nullptr;
    QToolButton *m_videoListBtn       = nullptr;
    QToolButton *m_settingsBtn        = nullptr;

    /**
     * @brief ViewMode 当前视图模式
     */
    enum ViewMode {
        QuadView,// 四通道 2×2 模式
        SingleView // 单通道放大模式
    };
    ViewMode m_viewMode = QuadView; // 当前视图模式
    int      m_activeChannelNo = 1; // 当前放大的通道号（单画面模式）
};

#endif // CENTERVIDEOPANEL_H
