#ifndef ALARMDAO_H
#define ALARMDAO_H

#include <QList>
#include <QString>
#include <QDateTime>

#include "singledb.h"
#include "model/entity/alarmentity.h"

class AlarmDao
{
public:
    AlarmDao();

    // 插入一条告警记录
    bool insert(const AlarmEntity &entity, QString *outError = nullptr);

    // 按时间倒序取最近 N 条告警（给右侧告警列表用）
    bool listLatest(int limit,
                    QList<AlarmEntity> &outList,
                    QString *outError = nullptr);

    // 按告警类型统计：key = alarm_type, value = 数量
    bool queryTypeStats(QMap<int,int> &outCounts,
                        QString *outError = nullptr);

    // 按告警等级统计：key = alarm_level, value = 数量
    bool queryLevelStats(QMap<int,int> &outCounts,
                         QString *outError = nullptr);

private:
    QString escape(const QString &s) const;

private:
    SingleDB *m_db = nullptr;
};

#endif // ALARMDAO_H
