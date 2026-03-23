#include "authcontroller.h"

#include "ui/auth/loginwidget.h"

#include <QMessageBox>

AuthController::AuthController(QObject *parent)
    : QObject(parent)
{
    m_userDao=new UserDao();
}

AuthController &AuthController::instance()
{
    static AuthController inst;
    return inst;
}

bool AuthController::isLoggedIn() const
{
    return m_loggedIn;
}

UserEntity AuthController::currentUser() const
{
    return m_currentUser;
}


void AuthController::setCurrentUser(const QString &user)
{
    m_loggedIn = true;
    m_currentUser.setUsername(user);
}

QString AuthController::currentUserName()
{
    return m_currentUser.username();
}

QString AuthController::currentNickname()
{
    return m_currentUser.nickname();
}
bool AuthController::login(const QString &username,const QString &password, QString &errMsg)
{


    QString daoErr;
    if (!m_userDao->getUserByUsername(username, user, daoErr)) {
        if (!daoErr.isEmpty()) {
            errMsg = daoErr;
        } else {
            errMsg = QObject::tr("用户不存在");
        }
        return false;
    }

    // 根据 t_user.password_md5，比对 MD5
    QByteArray md5 = QCryptographicHash::hash(
        password.toUtf8(),
        QCryptographicHash::Md5
    ).toHex();

    if (!user.passwordMd5().compare(QString::fromUtf8(md5), Qt::CaseInsensitive) == 0) {
        errMsg = QObject::tr("密码错误");
        return false;
    }

    m_loggedIn   = true;
    m_currentUser = user;

    emit loginStateChanged(true);
    emit userChanged(m_currentUser);
    return true;
}

void AuthController::logout()
{
    m_loggedIn = false;
    m_currentUser = UserEntity();
    emit loginStateChanged(false);
}


bool AuthController::registerUser(const QString &username, const QString &password,const QString &nickname, QString &errMsg)
{
    // 1. 基础检查
    if (username.length() < 6) {
        errMsg = QObject::tr("用户名长度至少 6 位");
        return false;
    }
    if (password.length() < 6) {
        errMsg = QObject::tr("密码长度至少 6 位");
        return false;
    }

    QString daoErr;
    bool exists = false;

    // 2. 检查用户名是否已存在
    if (!m_userDao->existsUsername(username, exists, daoErr)) {
        errMsg = daoErr.isEmpty() ? QObject::tr("检查用户名失败") : daoErr;
        return false;
    }
    if (exists) {
        errMsg = QObject::tr("该用户名已存在");
        return false;
    }

    // 3. 计算密码 MD5
    QByteArray md5 = QCryptographicHash::hash(
                password.toUtf8(),
                QCryptographicHash::Md5);
    QString pwdMd5 = QString::fromLatin1(md5.toHex());

    // 4. 组装 UserEntity
    UserEntity user;
    user.setUsername(username);
    user.setPasswordMd5(pwdMd5);
    user.setNickname(nickname);

    // 5. 写入数据库
    if (!m_userDao->createUser(user, daoErr)) {
        errMsg = daoErr.isEmpty() ? QObject::tr("注册失败") : daoErr;
        return false;
    }

    return true;
}

