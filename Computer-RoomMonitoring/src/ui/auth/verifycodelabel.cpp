#include "verifycodelabel.h"

#include <QPainter>
#include <QMouseEvent>
#include <QDateTime>
#include <QFont>
#include <QtGlobal>

VerifyCodeLabel::VerifyCodeLabel(QWidget *parent): QLabel(parent),m_length(4),m_size(80, 40)
{

    static bool seeded = false;
    if (!seeded) {
        qsrand(static_cast<uint>(QDateTime::currentMSecsSinceEpoch() & 0xffffffff));
        seeded = true;
    }
    setCursor(Qt::PointingHandCursor);
    setToolTip(QStringLiteral("点击刷新验证码"));
    setFixedSize(m_size);
    refresh();
}

void VerifyCodeLabel::setLength(int len)
{
    if (len < 1) len = 1;
    m_length = len;
    refresh();
}

int VerifyCodeLabel::length()  { return m_length; }

void VerifyCodeLabel::setImageSize( QSize s)
{
    if (s.isValid()) {
        m_size = s;
        setFixedSize(m_size);
        refresh();
    }
}

QSize VerifyCodeLabel::imageSize()
{
    return m_size;
}

QString VerifyCodeLabel::code()  { return m_code; }

bool VerifyCodeLabel::verify( QString input)
{
    return input.trimmed().toLower() == m_code.toLower();
}

void VerifyCodeLabel::refresh()
{
    m_code = generateCode(m_length);
    setPixmap(render(m_code, m_size));
    emit codeChanged(m_code);
}

void VerifyCodeLabel::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        emit clicked();
        refresh();
    }
    QLabel::mousePressEvent(event);
}

QString VerifyCodeLabel::generateCode(int len)
{
    static const QString alphabet =
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    QString res;
    res.reserve(len);
    for (int i = 0; i < len; ++i) {
        int idx = qrand() % alphabet.size();
        res.append(alphabet.at(idx));
    }
    return res;
}

QPixmap VerifyCodeLabel::render( QString code,  QSize size)
{
    QPixmap pix(size);
    pix.fill(Qt::white);

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);

    // 背景噪点
    for (int i = 0; i < 80; ++i) {
        p.setPen(QPen(QColor(qrand() % 200, qrand() % 200, qrand() % 200, 120)));
        p.drawPoint(qrand() % size.width(), qrand() % size.height());
    }

    // 干扰线
    for (int i = 0; i < 3; ++i) {
        p.setPen(QPen(QColor(qrand() % 150, qrand() % 150, qrand() % 150), 1));
        p.drawLine(qrand() % size.width(), qrand() % size.height(),
                   qrand() % size.width(), qrand() % size.height());
    }

    // 字符
    QFont f("Arial", 20, QFont::Bold);
    p.setFont(f);
    int w = size.width() / (code.isEmpty() ? 1 : code.size());
    for (int i = 0; i < code.size(); ++i) {
        p.save();
        int angle = (qrand() % 41) - 20; // -20° ~ +20°
        p.translate(w * i + w / 2, size.height() / 2);
        p.rotate(angle);
        p.setPen(QPen(QColor(qrand() % 80, qrand() % 80, qrand() % 80)));
        p.drawText(QRect(-w/2, -size.height()/2, w, size.height()),
                   Qt::AlignCenter, QString(code[i]));
        p.restore();
    }

    return pix;
}
