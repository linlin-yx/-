#include "videoplayerwidget.h"


VideoPlayerWidget::VideoPlayerWidget(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("VideoPlayerWidget");
    setMinimumSize(800, 450);
    initUI();
    initConnect();
}

VideoPlayerWidget::~VideoPlayerWidget()
{
    stopThread();
}

void VideoPlayerWidget::openFile(const QString &filePath, qint64 durationSec)
{
    if (filePath.isEmpty())
        return;

    m_currentFile = filePath;
    stopThread();
    m_totalDurationFromDbSec = durationSec;
    m_progressSlider->setValue(0);

    m_isPlaying = true;
    updatePlayPauseText();
    startThread();
}


QString VideoPlayerWidget::currentFile() const { return m_currentFile; }

void VideoPlayerWidget::initUI()
{
    // ===== 视频显示区域 =====
    m_videoLabel = new QLabel(this);
    m_videoLabel->setMinimumHeight(300);
    m_videoLabel->setAlignment(Qt::AlignCenter);
    m_videoLabel->setObjectName("VideoLabel");
    m_videoLabel->setStyleSheet("background-color:#000000;");

    // ===== 进度条 =====
    m_progressSlider = new QSlider(Qt::Horizontal, this);
    m_progressSlider->setRange(0, 100);
    m_progressSlider->setSingleStep(1);

    // ===== 控制栏 =====
    m_playPauseBtn = new QToolButton(this);
    m_playPauseBtn->setText(tr("播放"));

    m_modeBox = new QComboBox(this);
    m_modeBox->addItem(tr("默认播放"));   // SingleLoop
    m_modeBox->addItem(tr("自动下一集")); // AutoNext
    m_modeBox->addItem(tr("随机播放"));   // RandomPlay
    m_modeBox->setCurrentIndex(SingleLoop);

    m_speedBox = new QComboBox(this);
    m_speedBox->addItem("0.5x");
    m_speedBox->addItem("1.0x");
    m_speedBox->addItem("1.5x");
    m_speedBox->addItem("2.0x");
    m_speedBox->setCurrentIndex(1);

    m_exportBtn = new QPushButton(tr("导出"), this);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(6);

    mainLayout->addWidget(m_videoLabel, 1);
    mainLayout->addWidget(m_progressSlider);

    QHBoxLayout *ctrlLayout = new QHBoxLayout;
    ctrlLayout->setSpacing(8);
    ctrlLayout->setContentsMargins(8, 0, 8, 0);

    ctrlLayout->addWidget(m_playPauseBtn);
    ctrlLayout->addSpacing(12);
    ctrlLayout->addWidget(new QLabel(tr("播放模式："), this));
    ctrlLayout->addWidget(m_modeBox);
    ctrlLayout->addSpacing(12);
    ctrlLayout->addWidget(new QLabel(tr("倍速："), this));
    ctrlLayout->addWidget(m_speedBox);
    ctrlLayout->addStretch();
    ctrlLayout->addWidget(m_exportBtn);

    mainLayout->addLayout(ctrlLayout);
}

void VideoPlayerWidget::initConnect()
{
    // 信号连接
    connect(m_playPauseBtn, &QToolButton::clicked,
            this, &VideoPlayerWidget::onPlayPauseClicked);

    connect(m_speedBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &VideoPlayerWidget::onSpeedChanged);

    connect(m_progressSlider, &QSlider::sliderPressed,
            this, &VideoPlayerWidget::onSliderPressed);
    connect(m_progressSlider, &QSlider::sliderReleased,
            this, &VideoPlayerWidget::onSliderReleased);

    connect(m_exportBtn, &QPushButton::clicked,
            this, &VideoPlayerWidget::onExportClicked);
}

void VideoPlayerWidget::setPlayModeSingleLoop()
{
    if (m_modeBox) {
        m_modeBox->setCurrentIndex(SingleLoop);
    }
}

void VideoPlayerWidget::startThread()
{
    if (m_currentFile.isEmpty())
        return;
    // 先把之前的线程停掉并置空
    releaseThread();

    m_thread = new PlayThread(m_currentFile, m_totalDurationFromDbSec);
    m_thread->setParent(this);

    // PlayThread 里的 paused 语义是：true=播放，false=暂停（你原来的写法）
    m_thread->setPaused(true);  // 开始播放

    // 默认 1.0x 倍速
    m_thread->setSpeed(1.0);

    connect(m_thread, &PlayThread::frameRead,
            this, &VideoPlayerWidget::onFrame);
    connect(m_thread, &PlayThread::updateProgress,
            this, &VideoPlayerWidget::onProgressUpdated);
    // 线程结束 → 处理逻辑，再由 Qt 帮忙 deleteLater
    connect(m_thread, &QThread::finished,
            this, &VideoPlayerWidget::onThreadFinished);
    connect(m_thread, &QThread::finished,
            m_thread, &QObject::deleteLater);

    m_thread->start();
}

void VideoPlayerWidget::stopThread()
{
    releaseThread();
    m_pix = QPixmap();
    m_videoLabel->clear();
}

void VideoPlayerWidget::releaseThread()
{
    if (m_thread) {
        m_thread->requestInterruption();
        m_thread->wait();        // 等线程自己跑完
//         不 delete，这个交给 finished->deleteLater()
        m_thread = nullptr;
    }
}

void VideoPlayerWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateVideoLabelPixmap();
}

void VideoPlayerWidget::updateVideoLabelPixmap()
{
    if (m_pix.isNull())
        return;

    if (!m_videoLabel)
        return;

    QPixmap scaled = m_pix.scaled(m_videoLabel->size(),
                                  Qt::KeepAspectRatio,
                                  Qt::SmoothTransformation);
    m_videoLabel->setPixmap(scaled);
}

void VideoPlayerWidget::onFrame(const QImage &img)
{
    if (img.isNull())
       return;

   m_pix = QPixmap::fromImage(img);
   updateVideoLabelPixmap();
}

void VideoPlayerWidget::onProgressUpdated(int percent)
{
    if (m_sliderPressed)
        return;
    if (percent < 0)   percent = 0;
    if (percent > 100) percent = 100;
    m_progressSlider->setValue(percent);
}

void VideoPlayerWidget::onThreadFinished()
{
    qDebug() << "[VideoPlayerWidget] play finished, mode index =" << m_modeBox->currentIndex();

    // 播完了，不再认为处于“播放中”

    releaseThread();

    m_isPlaying = false;
    updatePlayPauseText();

    PlayMode mode = static_cast<PlayMode>(m_modeBox->currentIndex());
    if (mode == SingleLoop) {
        return;
    } else if (mode == AutoNext) {
        emit requestNextAuto();
    } else if (mode == RandomPlay) {
        emit requestNextRandom();
    }
}

void VideoPlayerWidget::onPlayPauseClicked()
{
    if (!m_thread) {
        // 没有线程，说明还没 openFile；如果当前有文件，就启动
        if (!m_currentFile.isEmpty()) {
            m_isPlaying = true;
            updatePlayPauseText();
            startThread();
        }
        return;
    }

    m_isPlaying = !m_isPlaying;
    updatePlayPauseText();

    // 注意：PlayThread 里的逻辑是 paused=true 表示播放
    if (m_isPlaying) {
        m_thread->setPaused(true);
    } else {
        m_thread->setPaused(false);
    }
}

void VideoPlayerWidget::onSpeedChanged(int index)
{
    if (!m_thread) return;

    double speed = 1.0;
    switch (index) {
    case 0: speed = 0.5; break;
    case 1: speed = 1.0; break;
    case 2: speed = 1.5; break;
    case 3: speed = 2.0; break;
    }
    m_thread->setSpeed(speed);
}

void VideoPlayerWidget::onSliderPressed()
{
    m_sliderPressed = true;
}

void VideoPlayerWidget::onSliderReleased()
{
    if (!m_thread) {
        m_sliderPressed = false;
        return;
    }

    int pos = m_progressSlider->value();   // 0~100
    if (m_thread->canSeek()) {
        m_thread->seekToPosition(pos);
    }

    m_sliderPressed = false;
}

void VideoPlayerWidget::onExportClicked()
{
    if (m_currentFile.isEmpty())
        return;

    emit exportRequested(m_currentFile);
}

void VideoPlayerWidget::updatePlayPauseText()
{
    m_playPauseBtn->setText(m_isPlaying ? tr("暂停") : tr("播放"));
}
