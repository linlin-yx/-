#ifndef PLAYBACKWINDOW_H
#define PLAYBACKWINDOW_H

#include <QWidget>
#include <QLabel>
#include <QTimer>
#include <QDateEdit>
#include <QPushButton>
#include <QListWidget>
#include <QToolButton>
#include <QVector>

#include "ui/video/downloaddialog.h"
#include "ui/video/videoplayerwidget.h"
#include "utils/transcoder.h"
#include "model/entity/videofileentity.h"
#include "controller/videocontroller.h"


/**
 * @brief PlaybackWindow 录像回放主界面
 *
 * 功能：
 * - 左侧：播放器（VideoPlayerWidget）
 * - 右侧：日期筛选、分页查询、录像列表显示
 * - 支持：双击播放、下一集、随机播放、导出视频
 * - 显示当前登录用户信息
 */
class PlaybackWindow : public QWidget
{
    Q_OBJECT
public:
    explicit PlaybackWindow(QWidget *parent = nullptr);

    // 设置当前登录用户信息（账号 + 昵称）
    void setCurrentUser(const QString &username,
                        const QString &nickname);

    // 让外部设置初始几何信息（主界面调用时传入自身 geometry）
    void setInitialGeometry(const QRect &rect);

signals:
    // 点击“返回主界面”
    void backToMainRequested();
    // 点击“注销”
    void logoutRequested();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onSystemTimeTick();  // 更新时间显示

    void onQueryClicked();  // 查询录像列表
    void onVideoItemDoubleClicked(QListWidgetItem *item); // 双击播放

    void onPrevPageClicked();   // 上一页
    void onNextPageClicked(); // 下一页
    void onPageButtonClicked();  // 页码点击

    void onPlayerRequestNextAuto(); // 播放器请求自动下一集
    void onPlayerRequestNextRandom(); // 随机下一集
    void onPlayerExportRequested(const QString &filePath); // 用户点击导出

    void onBackToMainClicked();
    void onLogoutClicked();

private:
    void initUi();
    void initLayout();
    void initConnect();
    void applyStylesheet();

    void reloadVideoList();   // 按日期 + 分页从数据库取
    void updatePagination();  // 更新分页按钮状态
    void playFirstOnCurrentPage();
    void playVideoAtRow(int row);
private:
    // ===== 左侧区域 =====
    QWidget     *m_leftPanel      = nullptr;
    QLabel      *m_logoLabel      = nullptr;
    QLabel      *m_titleLabel     = nullptr;
    QLabel      *m_systemTimeLbl  = nullptr;
    QTimer      *m_timeTimer      = nullptr;

    VideoPlayerWidget  *m_player     = nullptr;
    int m_currentPlayIndex = -1;

    // ===== 右侧区域 =====
    QWidget     *m_rightPanel     = nullptr;

    // 顶部账号信息
    QLabel      *m_userIconLabel  = nullptr;
    QLabel      *m_userNameLabel  = nullptr;
    QLabel      *m_nickNameLabel  = nullptr;

    // 中部：日期 + 查询 + 返回 + 注销
    QLabel      *m_dateLabel      = nullptr;
    QDateEdit   *m_dateEdit       = nullptr;
    QPushButton *m_queryBtn       = nullptr;
    QPushButton *m_backBtn        = nullptr;
    QPushButton *m_logoutBtn      = nullptr;

    // 下部：列表 + 分页
    QListWidget *m_videoList      = nullptr;

    QPushButton *m_prevPageBtn    = nullptr;
    QPushButton *m_nextPageBtn    = nullptr;
    QVector<QToolButton*> m_pageBtns;   // 固定显示 5 个页码按钮

    // 分页状态
    int m_currentPage     = 1;   // 当前页（从 1 开始）
    int m_totalPages      = 1;   // 总页数
    int m_pageWindowStart = 1;   // 页码窗口起始，例如显示 2,3,4,5,6 时为 2
    int m_pageSize        = 10;  // 每页多少条

    // 当前页数据：直接用视频实体类
    QVector<VideoFileEntity> m_currentItems;

    bool m_geometrySet = false;
};

#endif // PLAYBACKWINDOW_H
