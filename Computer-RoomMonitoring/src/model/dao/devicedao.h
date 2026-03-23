#ifndef DEVICEDAO_H
#define DEVICEDAO_H

#include <QList>
#include <QString>

#include "singledb.h"
#include "model/entity/deviceentity.h"
/**
 * @brief t_device 设备表 DAO（数据增删改查）
 *
 * 提供：
 * - insertOrUpdateByCode：按 device_code（唯一）插入或更新设备
 * - listAllDevices：查询所有设备
 * - clearAllDevices：清空设备表
 */

class DeviceDao
{
public:
    DeviceDao();

    /**
     * @brief insertOrUpdateByCode 按 device_code 插入或更新记录
     * @param dev 输入：设备实体
     * @param outError 输出：错误原因（可空）
     * @return true=成功 false=失败
     */
    bool insertOrUpdateByCode(const DeviceEntity &dev, QString *outError = nullptr);
    /**
     * @brief listAllDevices 查询全部设备
     * @param outList 输出：设备列表
     * @param outError 输出：错误信息（可空）
     * @return true=成功 false=失败
     */

    bool listAllDevices(QList<DeviceEntity> &outList, QString *outError = nullptr);
    /**
     * @brief clearAllDevices 清空 t_device 表中所有记录
     * @param outError 输出：错误信息
     * @return true=成功 false=失败
     */
    bool clearAllDevices(QString *outError = nullptr);

private:
    /**
     * @brief escape SQL 转义（处理单引号等）
     * @param s 输入：原字符串
     * @return 输出：转义后的字符串
     */
    QString escape(const QString &s) const;

private:
    SingleDB *m_db = nullptr;
};

#endif // DEVICEDAO_H
