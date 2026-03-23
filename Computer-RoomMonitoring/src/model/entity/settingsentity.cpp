#include "settingsentity.h"

SettingsEntity::SettingsEntity()
    : captureIntervalSec(60),
      mainCameraIndex(0),
      tempLevel1(30),
      tempLevel2(35),
      humidityLevel1(65),
      humidityLevel2(70),
      lightLevel1(200),
      lightLevel2(400),
      useSerialPort(false),
      sensorIntervalSec(30)
{}
