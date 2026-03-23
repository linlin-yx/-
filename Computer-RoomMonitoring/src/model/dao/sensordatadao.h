#ifndef SENSORDATADAO_H
#define SENSORDATADAO_H

#include <QString>
#include <QDateTime>
#include <QDate>
#include <QList>
#include "singledb.h"
#include "model/entity/sensordataentity.h"


struct DailyTempStat
{
    QDate  date;
    double minTemp = std::numeric_limits<double>::quiet_NaN();
    double maxTemp = std::numeric_limits<double>::quiet_NaN();
};

class SensorDataDao
{
public:
    explicit SensorDataDao();

    /**
     * @brief 插入一条传感器数据到 t_sensor_data
     * @param entity  封装好的实体（用 getXxx() 拿字段）
     * @param outError 写失败时返回错误信息（可为空）
     * @return true=成功, false=失败
     */
    bool insert(const SensorDataEntity &entity, QString *outError = nullptr);
    /**
     * @brief queryTodayMinMax 查询今天的最低/最高温度
     * @param outMin 输出：最低温（无数据时为 NaN）
     * @param outMax 输出：最高温（无数据时为 NaN）
     * @param outError 输出：错误信息（可为空）
     * @return true=成功, false=失败
     */
    bool queryTodayMinMax(double &outMin,
                              double &outMax,
                              QString *outError = nullptr);

    /**
     * @brief queryLastNDaysMinMax 查询最近 N 天（含今天）的每日最高/最低温
     * @param days 输入：天数（<=0 时默认 7）
     * @param outStats 输出：每日统计结果列表
     * @param outError 输出：错误信息（可为空）
     * @return true=成功, false=失败
     */
    bool queryLastNDaysMinMax(int days,
                              QList<DailyTempStat> &outStats,
                              QString *outError = nullptr);


private:

    /**
     * @brief escapeSqlString 对字符串中的单引号等做转义，防止 SQL 语法错误
     * @param s 输入：原始字符串
     * @return 输出：转义后的安全字符串
     */
    QString escapeSqlString(const QString &s) const;

private:
    SingleDB *m_db = nullptr;
};

#endif // SENSORDATADAO_H
