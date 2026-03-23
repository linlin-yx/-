#ifndef AUTHCONTROLLER_H
#define AUTHCONTROLLER_H

#include <QObject>
#include "model/entity/userentity.h"
#include "model/dao/userdao.h"
class AuthController : public QObject
{
    Q_OBJECT
public:
    static AuthController& instance();

    bool isLoggedIn() const;
    UserEntity currentUser() const;

    // 业务登录：供 LoginWidget 调用
    bool login(const QString &username,
               const QString &password,
               QString &errMsg);

    void logout();

    bool registerUser(const QString &username,const QString &password,const QString &nickname,QString &errMsg);
    void setCurrentUser(const QString &user);
    QString currentUserName();
    QString currentNickname();
signals:
    void loginStateChanged(bool loggedIn);
    void userChanged(const UserEntity &user);

private:
    explicit AuthController(QObject *parent = nullptr);
    AuthController(const AuthController&) = delete;
    AuthController& operator=(const AuthController&) = delete;

private:
    bool       m_loggedIn = false;
    UserEntity m_currentUser;

    UserDao *m_userDao;
    UserEntity user;
};

#endif // AUTHCONTROLLER_H
