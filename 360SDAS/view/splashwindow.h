#ifndef SPLASHWINDOW_H
#define SPLASHWINDOW_H

#include <QWidget>
#include <QImage>

namespace Ui {
class SplashWindow;
}

class SplashWindow : public QWidget
{
    Q_OBJECT

public:
    explicit SplashWindow(QWidget *parent = nullptr);
    ~SplashWindow();

signals:
    void finished();

private slots:
    void onFrameReady(int playerId, const QImage& frame, int currentFrame, int totalFrames);

private:
    Ui::SplashWindow *ui;
    int videoPlayerId;
    int frameCount;
    static const int MAX_FRAMES = 50;
};

#endif // SPLASHWINDOW_H
