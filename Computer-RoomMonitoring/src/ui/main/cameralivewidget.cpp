#include "cameralivewidget.h"
#include <QPainter>

CameraLiveWidget::CameraLiveWidget(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(470, 355);
}

void CameraLiveWidget::onFrame(const QImage &img)
{
    if (img.isNull())
        return;

    m_pix = QPixmap::fromImage(img);
    update();   // 触发重绘
}

void CameraLiveWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(this);

    if (m_pix.isNull()) {
        return;
    }

    // 不保持比例，直接按当前控件大小缩放，铺满
    QPixmap scaled = m_pix.scaled(size(),
                                  Qt::IgnoreAspectRatio,
                                  Qt::SmoothTransformation);

    p.drawPixmap(0, 0, scaled);
}

