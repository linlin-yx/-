#ifndef SENSORDATAENTITY_H
#define SENSORDATAENTITY_H

#include <QDateTime>
#include <QtGlobal>
#include <limits>

class SensorDataEntity
{
private:
    int    id;           // 行主键 id，对应 t_sensor_data.id
    int    deviceId;     // 设备/节点 id，对应 t_sensor_data.device_id

    double    temperature;  // 温度值
    double    humidity;     // 湿度值
    double    illumination; // 光照强度

    QDateTime collectedAt; //采集时间
    QDateTime createTime; //入库时间

public:
    SensorDataEntity();

    /**
     * @brief 构造一条准备写入数据库的记录
     * @param deviceId    设备 id（如果目前没有多设备，可先传 0 或固定值）
     * @param temperature 温度
     * @param humidity    湿度
     * @param illumination光照
     * @param collectedAt 采样时间，默认用当前时间
     *
     * 注意：createTime 一般交给数据库默认值，不必手动设置。
     */
    static SensorDataEntity makeForInsert(int deviceId,
                                          double temperature,
                                          double humidity,
                                          double illumination,
                                          const QDateTime &collectedAt = QDateTime::currentDateTime());
    int getId() const;
    void setId(int value);
    int getDeviceId() const;
    void setDeviceId(int value);
    double getTemperature() const;
    void setTemperature(double value);
    double getHumidity() const;
    void setHumidity(double value);
    double getIllumination() const;
    void setIllumination(double value);
    QDateTime getCollectedAt() const;
    void setCollectedAt(const QDateTime &value);
    QDateTime getCreateTime() const;
    void setCreateTime(const QDateTime &value);
};


#endif // SENSORDATAENTITY_H
