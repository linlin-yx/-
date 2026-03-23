#ifndef AERIALMODELWINDOW_H
#define AERIALMODELWINDOW_H

#include <QWidget>
#include "media/videoplayermanager.h"

namespace Ui {
class AerialModelWindow;
}

class AerialModelWindow : public QWidget
{
    Q_OBJECT

public:
    explicit AerialModelWindow(QWidget *parent = nullptr);
    ~AerialModelWindow();

    void setUserId(int32_t userId);

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private slots:
    void onFrameReady(int playerId, const QImage& frame, int currentFrame, int totalFrames);

private:
    Ui::AerialModelWindow *ui;
    int videoPlayerId;
};

#endif // AERIALMODELWINDOW_H
