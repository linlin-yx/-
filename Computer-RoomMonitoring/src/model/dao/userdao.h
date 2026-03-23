#ifndef USERDAO_H
#define USERDAO_H

#include <QObject>
#include <QString>
#include "model/entity/userentity.h"
#include "singledb.h"
class UserDao : public QObject
{
    Q_OBJECT
public:
    explicit UserDao(QObject *parent = nullptr);

    // 根据用户名查用户（不存在返回 false）
    bool getUserByUsername(const QString &username,
                           UserEntity &outUser,
                           QString &errMsg);

    // 用户名是否已存在(注册)
    bool existsUsername(const QString &username,
                        bool &exists,
                        QString &errMsg);

    // 创建用户（注册）
    bool createUser(UserEntity &user,
                    QString &errMsg);
private:
    SingleDB *m_db = nullptr;
};

#endif // USERDAO_H
