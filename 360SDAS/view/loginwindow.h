#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H

#include <QWidget>
#include "TcpClient/protocol_body.h"

namespace Ui {
class LoginWindow;
}

class WriteThread;
class ProtocolDecoder;
class RegisterWindow;

class LoginWindow : public QWidget
{
    Q_OBJECT

public:
    explicit LoginWindow(QWidget *parent = nullptr);
    ~LoginWindow();

signals:
    void backToMainWindow(const QString& phoneNumber = QString(), int32_t userId = 0);

protected:
    void paintEvent(QPaintEvent *event) override;

private slots:
    void onRegisterButtonClicked();
    void onLoginButtonClicked();
    void onCancelButtonClicked();
    void onLoginRespReceived(const ProtocolBody::LoginResp& resp);

private:
    void setupConnections();

    Ui::LoginWindow *ui;
};

#endif // LOGINWINDOW_H
