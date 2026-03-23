#ifndef VERIFYCODELABEL_H
#define VERIFYCODELABEL_H

#include <QLabel>
#include <QPixmap>
#include <QSize>
class VerifyCodeLabel : public QLabel
{
    Q_OBJECT
public:
    explicit VerifyCodeLabel(QWidget *parent = nullptr);

    void    setLength(int len);                 // 默认 4
    int     length();

    void    setImageSize (QSize s);       // 默认 80x40
    QSize   imageSize();

    QString code();
    bool    verify( QString input) ; // 忽略大小写比较

public slots:
    void    refresh();                          // 主动刷新验证码

signals:
    void    clicked();                          // 点击图片时发射
    void    codeChanged(QString code);   // 验证码变化时发射

protected:
    void    mousePressEvent(QMouseEvent *event);

private:
    QString generateCode(int len);
    QPixmap render(QString code, QSize size);

private:
    int     m_length;
    QSize   m_size;
    QString m_code;
};

#endif // VERIFYCODELABEL_H
