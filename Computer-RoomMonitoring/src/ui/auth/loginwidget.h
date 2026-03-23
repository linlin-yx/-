#ifndef LOGINWIDGET_H
#define LOGINWIDGET_H

#include <QWidget>
#include <QTimer>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QRegExpValidator>
#include <QDateTime>
#include <QTimer>
#include <QFile>
#include <QApplication>
#include <QDialog>
#include <QToolButton>
#include "controller/authcontroller.h"

#include "verifycodelabel.h"

class LoginWidget : public QDialog
{
    Q_OBJECT
public:
    explicit LoginWidget(QWidget *parent = nullptr);
    ~LoginWidget() override;

    bool wantRegister() const;

signals:

private slots:
    void onLoginClicked();
    void onRegisterClicked();
    void onUserRegistered(const QString &username);

private:
    void initWin();
    void initUI();
    void initConnect();
    void applyStylesheet(const QString &stylesheetName);
    void proceedToMain(const QString &username);
    QToolButton *pwdToggleBtn = nullptr;      // 登录页密码显隐按钮
    AuthController *m_authController = nullptr; // 使用认证控制器

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    // UI
    QLabel      *userLabel     = nullptr;
    QLineEdit   *userEdit      = nullptr;
    QLabel      *pwdLabel      = nullptr;
    QLineEdit   *pwdEdit       = nullptr;
    QLabel      *captchaLabel  = nullptr;
    QLineEdit   *captchaEdit   = nullptr;
    VerifyCodeLabel *captchaImage = nullptr;

    QLabel      *hintLabel     = nullptr;   // 用户名校验提示
    QLabel      *timeLabel     = nullptr;

    QPushButton *loginBtn      = nullptr;
    QPushButton *registerBtn   = nullptr;
    bool m_wantRegister = false;

    AuthController *m_authcontroller = nullptr;
};

#endif // LOGINWIDGET_H
