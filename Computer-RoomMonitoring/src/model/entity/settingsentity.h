#ifndef SETTINGSENTITY_H
#define SETTINGSENTITY_H

#include <QString>
#include <QVector>
/**
 * @brief SettingsEntity 系统设置数据实体，对应 config.ini 中的各项配置
 */
class SettingsEntity
{
public:
    QString videoStoragePath;   // 视频存储路径（录制输出目录）
    int     captureIntervalSec; // 视频采集间隔：30/60/120
    int     mainCameraIndex;    // 主摄像头索引

    QVector<int> selectedCameraIndexes;
    int     tempLevel1;
    int     tempLevel2;
    int     humidityLevel1;
    int     humidityLevel2;
    int     lightLevel1;
    int     lightLevel2;

    bool    useSerialPort;      // 是否使用串口采集：true=串口，false=模拟
    QString serialPortName;     // 串口号，如 "COM3" 或 "/dev/ttyUSB0"
    int     sensorIntervalSec;  // 传感器采集间隔（秒）

    SettingsEntity();
};

#endif // SETTINGSENTITY_H
