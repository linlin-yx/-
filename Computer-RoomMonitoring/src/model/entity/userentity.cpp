#include "userentity.h"

UserEntity::UserEntity()
{

}

UserEntity::UserEntity(int id, const QString &username, const QString &passwordMd5, const QString &nickname, const QDateTime &createTime)
    : m_id(id)
    , m_username(username)
    , m_passwordMd5(passwordMd5)
    , m_nickname(nickname)
    , m_createTime(createTime)
{}

int UserEntity::id() const
{
    return m_id;
}

void UserEntity::setId(int id)
{
    m_id = id;
}

QString UserEntity::username() const
{
    return m_username;
}

void UserEntity::setUsername(const QString &username)
{
    m_username = username;
}

QString UserEntity::passwordMd5() const
{
    return m_passwordMd5;
}

void UserEntity::setPasswordMd5(const QString &passwordMd5)
{
    m_passwordMd5 = passwordMd5;
}

QString UserEntity::nickname() const
{
    return m_nickname;
}

void UserEntity::setNickname(const QString &nickname)
{
    m_nickname = nickname;
}

QDateTime UserEntity::createTime() const
{
    return m_createTime;
}

void UserEntity::setCreateTime(const QDateTime &createTime)
{
    m_createTime = createTime;
}
