#ifndef USERENTITY_H
#define USERENTITY_H

#include <QString>
#include <QDateTime>
#include <QCryptographicHash>

class UserEntity
{
public:
    UserEntity() ;

    UserEntity(int id,
               const QString &username,
               const QString &passwordMd5,
               const QString &nickname,
               const QDateTime &createTime);

    int id() const;
    void setId(int id);

    QString username() const;
    void setUsername(const QString &username);

    QString passwordMd5() const;
    void setPasswordMd5(const QString &passwordMd5);

    QString nickname() const;
    void setNickname(const QString &nickname);

    QDateTime createTime() const;
    void setCreateTime(const QDateTime &createTime);

private:
    int       m_id          = -1;      // 对应 id
    QString   m_username;              // username
    QString   m_passwordMd5;           // password_md5
    QString   m_nickname;              // nickname
    QDateTime m_createTime;            // create_time
};

#endif // USERENTITY_H
