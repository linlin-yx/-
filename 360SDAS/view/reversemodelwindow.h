#ifndef REVERSEMODELWINDOW_H
#define REVERSEMODELWINDOW_H

#include <QWidget>
#include <QShowEvent>
#include <QHideEvent>
#include "media/videoplayermanager.h"

namespace Ui {
class ReverseModelWindow;
}

class ReverseModelWindow : public QWidget
{
    Q_OBJECT

public:
    explicit ReverseModelWindow(QWidget *parent = nullptr);
    ~ReverseModelWindow();

    void setUserId(int32_t userId);

signals:
    void menuVisibilityChanged(bool visible);

private slots:
    void onFrameReady(int playerId, const QImage& frame, int currentFrame, int totalFrames);

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    Ui::ReverseModelWindow *ui;
    int videoPlayerId;
};

#endif // REVERSEMODELWINDOW_H
