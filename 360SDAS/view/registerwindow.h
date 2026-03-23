#ifndef REGISTERWINDOW_H
#define REGISTERWINDOW_H

#include <QWidget>
#include "TcpClient/protocol_body.h"

namespace Ui {
class RegisterWindow;
}

class WriteThread;
class ProtocolDecoder;

class RegisterWindow : public QWidget
{
    Q_OBJECT

public:
    explicit RegisterWindow(QWidget *parent = nullptr);
    ~RegisterWindow();

signals:
    void backToLoginWindow();

protected:
    void paintEvent(QPaintEvent *event) override;

private slots:
    void onGetSmsCodeButtonClicked();
    void onConfirmButtonClicked();
    void onCancelButtonClicked();
    void onSmsCodeRespReceived(const ProtocolBody::SendSmsCodeResp& resp);
    void onRegisterRespReceived(const ProtocolBody::RegisterResp& resp);

private:
    void setupConnections();

    Ui::RegisterWindow *ui;
};

#endif // REGISTERWINDOW_H
