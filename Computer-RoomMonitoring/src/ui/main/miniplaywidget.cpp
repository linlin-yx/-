#include "miniplaywidget.h"
#include <QPainter>
#include <QDebug>

MiniPlayWidget::MiniPlayWidget(const QString &videoPath, QWidget *parent)
    : QWidget(parent)
    , m_videoPath(videoPath)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(470, 355);
}

MiniPlayWidget::~MiniPlayWidget()
{
    stop();
}

void MiniPlayWidget::start()
{
    if (m_videoPath.isEmpty()) {
        qDebug() << "[MiniPlayWidget] videoPath is empty, skip start";
        return;
    }

    releaseThread();

    m_thread = new PlayThread(m_videoPath);
    m_thread->setParent(this);

    // 注意：PlayThread 里 paused 默认是 true，表示“播放”状态，
    // m_thread->setPaused(true);

    connect(m_thread, &PlayThread::frameRead,
            this, &MiniPlayWidget::onFrame);

    connect(m_thread, &PlayThread::finished,
            this, &MiniPlayWidget::onThreadFinished);

    m_thread->start();
}

void MiniPlayWidget::stop()
{
    releaseThread();
    m_pix = QPixmap();
    update();
}

void MiniPlayWidget::releaseThread()
{
    if (m_thread) {
        m_thread->requestInterruption();
        m_thread->wait();
        delete m_thread;
        m_thread = nullptr;
    }
}

void MiniPlayWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(this);

    if (m_pix.isNull())
        return;

    // ★ 不保持比例，直接铺满整个控件
    QPixmap scaled = m_pix.scaled(size(),
                                  Qt::IgnoreAspectRatio,
                                  Qt::SmoothTransformation);
    p.drawPixmap(0, 0, scaled);
}


void MiniPlayWidget::onFrame(const QImage &img)
{
    if (img.isNull())
        return;

    m_pix = QPixmap::fromImage(img);
    update();
}

// 播放结束后，如果开启了循环，重新 start 一次
void MiniPlayWidget::onThreadFinished()
{
    qDebug() << "[MiniPlayWidget] thread finished, loop =" << m_loop;
    if (m_loop) {
        start();
    }
}
