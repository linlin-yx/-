#include "playbackwindow.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDateTime>
#include <QCloseEvent>
#include <QFile>
#include <QFileInfo>
#include <QDebug>
PlaybackWindow::PlaybackWindow(QWidget *parent)
    : QWidget(parent)
{
    this->setObjectName("PlaybackWindow");
    // 和主界面一样大
    resize(1280, 720);

    initUi();
    initLayout();
    initConnect();
    applyStylesheet();

    onSystemTimeTick();
    m_timeTimer->start(1000);

    m_dateEdit->setDate(QDate::currentDate());
    reloadVideoList();
    // 进入页面后，自动播放当前页第一个视频
    playFirstOnCurrentPage();

}

void PlaybackWindow::setCurrentUser(const QString &username,
                                    const QString &nickname)
{
    m_userNameLabel->setText(tr("账号：%1").arg(username));
    m_nickNameLabel->setText(tr("昵称：%1").arg(nickname));
}

void PlaybackWindow::setInitialGeometry(const QRect &rect)
{
    if (!rect.isEmpty()) {
        setGeometry(rect);
        m_geometrySet = true;
    }
}

void PlaybackWindow::initUi()
{
    // ===== 左侧 =====
    m_leftPanel = new QWidget(this);
    m_leftPanel->setObjectName("LeftPanel");

    m_logoLabel = new QLabel(m_leftPanel);
    QPixmap logoPix(":/image/播放-视频.png");
    if (!logoPix.isNull()) {
        m_logoLabel->setPixmap(
            logoPix.scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        m_logoLabel->setText("Logo");
    }

    m_titleLabel = new QLabel(tr("视频回放"), m_leftPanel);
    m_titleLabel->setObjectName("PlaybackTitleLabel");

    m_systemTimeLbl = new QLabel(m_leftPanel);
    m_systemTimeLbl->setObjectName("SystemTimeLabel");

    m_timeTimer = new QTimer(this);

    m_player = new VideoPlayerWidget(m_leftPanel);// 你的播放器控件

    // ===== 右侧 =====
    m_rightPanel = new QWidget(this);
    m_rightPanel->setObjectName("RightPanel");

    m_userIconLabel = new QLabel(m_rightPanel);
    QPixmap userPix(":/image/系统管理员.png");
    if (!userPix.isNull()) {
        m_userIconLabel->setPixmap(
            userPix.scaled(40, 40, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        m_userIconLabel->setText("头像");
    }

    m_userNameLabel = new QLabel(tr("账号：-"), m_rightPanel);
    m_nickNameLabel = new QLabel(tr("昵称：-"), m_rightPanel);

    // 日期 + 查询 + 返回 + 注销
    m_dateLabel = new QLabel(tr("日期："), m_rightPanel);
    m_dateEdit  = new QDateEdit(QDate::currentDate(), m_rightPanel);
    m_dateEdit->setDisplayFormat("yyyy/MM/dd");
    m_dateEdit->setCalendarPopup(true);

    m_queryBtn  = new QPushButton(tr("查询"), m_rightPanel);
    m_backBtn   = new QPushButton(tr("返回主界面"), m_rightPanel);
    m_logoutBtn = new QPushButton(tr("注销"), m_rightPanel);

    // 列表 + 分页
    m_videoList = new QListWidget(m_rightPanel);
    m_videoList->setObjectName("VideoListWidget");
    m_videoList->setSelectionMode(QAbstractItemView::SingleSelection);

    m_prevPageBtn = new QPushButton(tr("<"), m_rightPanel);
    m_nextPageBtn = new QPushButton(tr(">"), m_rightPanel);

    const int pageBtnCount = 5;
    for (int i = 0; i < pageBtnCount; ++i) {
        QToolButton *btn = new QToolButton(m_rightPanel);
        btn->setCheckable(true);
        btn->setObjectName("PageButton");
        m_pageBtns.push_back(btn);
    }
}

void PlaybackWindow::initLayout()
{
    // 左上：logo + 标题 + 系统时间
    QHBoxLayout *leftTopLayout = new QHBoxLayout;
    leftTopLayout->addWidget(m_logoLabel);
    leftTopLayout->addSpacing(12);
    leftTopLayout->addWidget(m_titleLabel);
    leftTopLayout->addStretch();
    leftTopLayout->addWidget(m_systemTimeLbl);

    QVBoxLayout *leftMainLayout = new QVBoxLayout(m_leftPanel);
    leftMainLayout->addLayout(leftTopLayout);
    leftMainLayout->addWidget(m_player, 1);
    leftMainLayout->setSpacing(10);
    leftMainLayout->setContentsMargins(12, 12, 12, 12);

    // 右上：账号信息
    QVBoxLayout *userInfoLayout = new QVBoxLayout;
    userInfoLayout->addWidget(m_userNameLabel);
    userInfoLayout->addWidget(m_nickNameLabel);
    userInfoLayout->setSpacing(2);
    userInfoLayout->setContentsMargins(0, 0, 0, 0);

    QHBoxLayout *rightTopLayout = new QHBoxLayout;
    rightTopLayout->addWidget(m_userIconLabel);
    rightTopLayout->addLayout(userInfoLayout);
    rightTopLayout->addStretch();
    rightTopLayout->setSpacing(8);
    rightTopLayout->setContentsMargins(0, 0, 0, 0);

    // 右中：日期 + 查询 + 返回 + 注销
    QHBoxLayout *filterLayout = new QHBoxLayout;
    filterLayout->addWidget(m_dateLabel);
    filterLayout->addWidget(m_dateEdit);
    filterLayout->addWidget(m_queryBtn);
    filterLayout->addStretch();
    filterLayout->addWidget(m_backBtn);
    filterLayout->addWidget(m_logoutBtn);
    filterLayout->setSpacing(8);
    filterLayout->setContentsMargins(0, 0, 0, 0);

    // 右下：列表 + 分页
    QHBoxLayout *pageLayout = new QHBoxLayout;
    pageLayout->addWidget(m_prevPageBtn);
    for (QToolButton *btn : m_pageBtns) {
        pageLayout->addWidget(btn);
    }
    pageLayout->addWidget(m_nextPageBtn);
    pageLayout->setSpacing(4);
    pageLayout->setContentsMargins(0, 0, 0, 0);

    QVBoxLayout *rightMainLayout = new QVBoxLayout(m_rightPanel);
    rightMainLayout->addLayout(rightTopLayout);
    rightMainLayout->addSpacing(10);
    rightMainLayout->addLayout(filterLayout);
    rightMainLayout->addSpacing(10);
    rightMainLayout->addWidget(m_videoList, 1);
    rightMainLayout->addLayout(pageLayout);
    rightMainLayout->setSpacing(8);
    rightMainLayout->setContentsMargins(12, 12, 12, 12);

    // 整体左右布局
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->addWidget(m_leftPanel,  3);   // 左边宽一点
    mainLayout->addWidget(m_rightPanel, 1);
    mainLayout->setSpacing(8);
    mainLayout->setContentsMargins(8, 8, 8, 8);
}

void PlaybackWindow::initConnect()
{
    //系统时间连接
    connect(m_timeTimer, &QTimer::timeout,
            this, &PlaybackWindow::onSystemTimeTick);
    //查询按钮连接
    connect(m_queryBtn, &QPushButton::clicked,
            this, &PlaybackWindow::onQueryClicked);
    //双击视频打开
    connect(m_videoList, &QListWidget::itemDoubleClicked,
            this, &PlaybackWindow::onVideoItemDoubleClicked);
    //向前分页按钮连接
    connect(m_prevPageBtn, &QPushButton::clicked,
            this, &PlaybackWindow::onPrevPageClicked);
    //向后分页按钮连接
    connect(m_nextPageBtn, &QPushButton::clicked,
            this, &PlaybackWindow::onNextPageClicked);
    //分页按钮具体点击事件绑定
    for (QToolButton *btn : m_pageBtns) {
        connect(btn, &QToolButton::clicked,
                this, &PlaybackWindow::onPageButtonClicked);
    }
    //返回主界面
    connect(m_backBtn,   &QPushButton::clicked,
            this,        &PlaybackWindow::onBackToMainClicked);
    //返回主界面并注销
    connect(m_logoutBtn, &QPushButton::clicked,
            this,        &PlaybackWindow::onLogoutClicked);

    // 播放器相关：自动下一集 / 随机播放 / 导出
    connect(m_player, &VideoPlayerWidget::requestNextAuto,
            this, &PlaybackWindow::onPlayerRequestNextAuto);

    connect(m_player, &VideoPlayerWidget::requestNextRandom,
            this, &PlaybackWindow::onPlayerRequestNextRandom);

    connect(m_player, &VideoPlayerWidget::exportRequested,
            this, &PlaybackWindow::onPlayerExportRequested);
}

void PlaybackWindow::applyStylesheet()
{
    QFile f(":/qss/playbackwindow.qss");
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        setStyleSheet(QString::fromUtf8(f.readAll()));
    }
}

void PlaybackWindow::onSystemTimeTick()
{
    m_systemTimeLbl->setText(
        QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
}

void PlaybackWindow::onQueryClicked()
{
    m_currentPage     = 1;
    m_pageWindowStart = 1;
    reloadVideoList();
}

void PlaybackWindow::onVideoItemDoubleClicked(QListWidgetItem *item)
{
    if (!item) return;
    int row = m_videoList->row(item);
    if (row < 0 || row >= m_currentItems.size()) return;

    m_currentPlayIndex = row;

    //列表高亮同步
    m_videoList->setCurrentRow(row);
    m_videoList->scrollToItem(item, QAbstractItemView::PositionAtCenter);


    const VideoFileEntity &info = m_currentItems[row];
    QString filePath = info.getFilePath();
    QString title    = QFileInfo(filePath).fileName();

    // 左上标题可以顺便显示当前视频名
    m_titleLabel->setText(tr("视频回放 - %1").arg(title));
    //如果是点击的话改成单集播放
    m_player->setPlayModeSingleLoop();

     playVideoAtRow(row);
}


void PlaybackWindow::onPrevPageClicked()
{
    if (m_currentPage <= 1) return;
    m_currentPage--;

    int windowSize = m_pageBtns.size();
    if (m_currentPage < m_pageWindowStart) {
        m_pageWindowStart = m_currentPage;
    }
    reloadVideoList();
}

void PlaybackWindow::onNextPageClicked()
{
    if (m_currentPage >= m_totalPages) return;
    m_currentPage++;

    int windowSize = m_pageBtns.size();
    if (m_currentPage >= m_pageWindowStart + windowSize) {
        m_pageWindowStart = m_currentPage - windowSize + 1;
    }
    reloadVideoList();
}

void PlaybackWindow::onPageButtonClicked()
{
    QToolButton *btn = qobject_cast<QToolButton*>(sender());
    if (!btn) return;

    bool ok = false;
    int page = btn->text().toInt(&ok);
    if (!ok) return;
    if (page < 1 || page > m_totalPages) return;

    m_currentPage = page;
    reloadVideoList();
}

void PlaybackWindow::onBackToMainClicked()
{
    emit backToMainRequested();
}

void PlaybackWindow::onLogoutClicked()
{
    emit logoutRequested();
}

void PlaybackWindow::reloadVideoList()
{
    m_videoList->clear();
    m_currentItems.clear();

    QDate date = m_dateEdit->date();
    QVector<VideoFileEntity> items;
    int totalCount = 0;
    QString err;

    if (!VideoController::instance().queryVideosByDate(
            date, m_currentPage, m_pageSize,
            items, totalCount, &err)) {

        QMessageBox::warning(this,
                             tr("查询失败"),
                             tr("查询视频列表失败：%1").arg(err));
        return;
    }
    m_currentItems = items;
    if(m_currentItems.empty())
    {
        QMessageBox::warning(this,
                             tr("查询成功"),
                             tr("查询视频列表为空"));
    }
    // 填充列表
    for (const VideoFileEntity &info : m_currentItems) {
        QString filePath = info.getFilePath();
        QString name = QFileInfo(filePath).fileName();

        // 可以把开始时间拼在一起显示
        QString startStr = info.getStartTime().toString("HH:mm:ss");
        QString text = QString("%1  [%2]").arg(name, startStr);

        QListWidgetItem *item = new QListWidgetItem(m_videoList);
        item->setText(text);
        item->setData(Qt::UserRole, filePath);
    }

    // 计算总页数、更新分页条
    if (totalCount < 0) totalCount = 0;
    m_totalPages = (totalCount + m_pageSize - 1) / m_pageSize;
    if (m_totalPages < 1) m_totalPages = 1;
    if (m_currentPage > m_totalPages) m_currentPage = m_totalPages;

    updatePagination();
}

void PlaybackWindow::onPlayerRequestNextAuto()
{
    if (m_currentPlayIndex < 0)
        return;

    int nextIndex = m_currentPlayIndex + 1;

    // 只在当前页内移动，不跨页
    if (nextIndex >= m_currentItems.size()) {
        // 已经是本页最后一条，直接停
        return;
    }

    m_currentPlayIndex = nextIndex;
    const VideoFileEntity &info = m_currentItems[nextIndex];
    QString filePath = info.getFilePath();
    QString title    = QFileInfo(filePath).fileName();

    // 列表高亮同步
    m_videoList->setCurrentRow(nextIndex);
    if (QListWidgetItem *item = m_videoList->item(nextIndex)) {
        m_videoList->scrollToItem(item, QAbstractItemView::PositionAtCenter);
    }

    // 标题同步
    m_titleLabel->setText(tr("视频回放 - %1").arg(title));

    // 播放下一集
    playVideoAtRow(nextIndex);
}


void PlaybackWindow::onPlayerRequestNextRandom()
{
    if (m_currentItems.isEmpty())
        return;

    // 在当前页 [0, m_currentItems.size) 范围内随机
    int idx = qrand() % m_currentItems.size();
    m_currentPlayIndex = idx;

    const VideoFileEntity &info = m_currentItems[idx];
    QString filePath = info.getFilePath();
    QString title    = QFileInfo(filePath).fileName();

    // 列表高亮同步
    m_videoList->setCurrentRow(idx);
    if (QListWidgetItem *item = m_videoList->item(idx)) {
        m_videoList->scrollToItem(item, QAbstractItemView::PositionAtCenter);
    }

    // 标题同步
    m_titleLabel->setText(tr("视频回放 - %1").arg(title));

    // 播放随机选中的这一集
     playVideoAtRow(idx);
}


void PlaybackWindow::onPlayerExportRequested(const QString &filePath)
{
    if (filePath.isEmpty())
        return;

    // 1) 让用户选择导出到哪
    QString suggestName = QFileInfo(filePath).completeBaseName();

    DownloadDialog dlg(this);
    dlg.setDefaultFileName(suggestName);
    QString savedPath;

    connect(&dlg, &DownloadDialog::filePathReady,
            this, [&savedPath](const QString &finalPath){
        savedPath = finalPath;
    });

    dlg.exec();
    if (savedPath.isEmpty())
        return;

    // 2) 调用 Transcoder 做转码 / 拷贝
    Transcoder t(filePath, savedPath);
    t.initDecode();
    t.initEncode();
    bool indx=t.transcode();

    // 3) 简单给个提示
    if(!indx)
    {
        QMessageBox::information(this,
                                 tr("导出结果"),
                                 tr("导出失败，请在检查文件是否存在"));
    }else {
        QMessageBox::information(this,
                                 tr("导出结果"),
                                 tr("导出完成，请在指定路径查看视频文件。"));
    }

}


void PlaybackWindow::updatePagination()
{
    int windowSize = m_pageBtns.size();

    if (m_pageWindowStart < 1) m_pageWindowStart = 1;
    if (m_pageWindowStart > m_totalPages)
        m_pageWindowStart = m_totalPages;

    if (m_pageWindowStart + windowSize - 1 > m_totalPages) {
        m_pageWindowStart = qMax(1, m_totalPages - windowSize + 1);
    }

    int page = m_pageWindowStart;
    for (int i = 0; i < windowSize; ++i) {
        QToolButton *btn = m_pageBtns[i];
        if (page <= m_totalPages) {
            btn->setText(QString::number(page));
            btn->setVisible(true);
            btn->setChecked(page == m_currentPage);
        } else {
            btn->setVisible(false);
        }
        page++;
    }

    m_prevPageBtn->setEnabled(m_currentPage > 1);
    m_nextPageBtn->setEnabled(m_currentPage < m_totalPages);
}

void PlaybackWindow::playFirstOnCurrentPage()
{
    if (m_currentItems.isEmpty())
        return;

    // 第一个元素
    m_currentPlayIndex = 0;
    const VideoFileEntity &info = m_currentItems[0];

    QString filePath = info.getFilePath();
    if (filePath.isEmpty())
        return;

    QString title = QFileInfo(filePath).fileName();

    // 列表高亮 + 滚动居中
    m_videoList->setCurrentRow(0);
    if (QListWidgetItem *item = m_videoList->item(0)) {
        m_videoList->scrollToItem(item, QAbstractItemView::PositionAtCenter);
    }

    // 左上标题
    m_titleLabel->setText(tr("视频回放 - %1").arg(title));

    // 播放器打开（注意带 durationSec）
    m_player->setPlayModeSingleLoop();         // 默认单集循环
    playVideoAtRow(0);
}


void PlaybackWindow::playVideoAtRow(int row)
{
    if (row < 0 || row >= m_currentItems.size())
        return;

    const VideoFileEntity &entity = m_currentItems.at(row);
    const QString path = entity.getFilePath();

    QFileInfo fi(path);
    if (!fi.exists() || !fi.isFile() || fi.size() <= 0) {
        // 1) 提示用户
        QMessageBox::warning(
            this,
            tr("文件不存在"),
            tr("录像文件不存在或已被删除：\n%1\n系统将删除该记录。").arg(path)
        );

        // 2) 通过 Controller 删除数据库记录
        QString err;
        if (!VideoController::instance().deleteVideoRecord(entity.getId(), &err)) {
            QMessageBox::warning(
                this,
                tr("删除失败"),
                tr("从数据库删除录像记录失败：%1").arg(err)
            );
        }

        // 3) 刷新当前页列表（可能当前页已没有数据）
        reloadVideoList();
        return;   //禁止继续向下执行播放逻辑
    }

    // 4) 文件存在 → 正常播放
    m_currentPlayIndex = row;

    if (m_player) {
        m_player->openFile(path,entity.getDurationSec());
    }
}


void PlaybackWindow::closeEvent(QCloseEvent *event)
{
    // 关闭时也视为“返回主界面”
    emit backToMainRequested();
    QWidget::closeEvent(event);
}
