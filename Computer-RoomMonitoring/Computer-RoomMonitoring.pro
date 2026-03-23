#-------------------------------------------------
#
# Project created by QtCreator 2025-11-21T19:47:40
#
#-------------------------------------------------

QT       += core gui multimedia
QT += serialport charts


greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = Computer-RoomMonitoring
TEMPLATE = app

# The following define makes your compiler emit warnings if you use
# any feature of Qt which has been marked as deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

CONFIG += c++11

# -------------------------------------------------
# 1. 输出目录设置：可执行文件放到 ./bin/
# -------------------------------------------------
DESTDIR = $$PWD/bin



# -------------------------------------------------
# 2. 包含目录
# -------------------------------------------------
INCLUDEPATH += \
    $$PWD/src \
    $$PWD/src/ui \
    $$PWD/src/welcome \
    $$PWD/src/main \
    $$PWD/src/controller \
    $$PWD/src/model \
    $$PWD/src/model/entity \
    $$PWD/src/model/dao \
    $$PWD/src/db \
    $$PWD/src/thread \
    $$PWD/src/data \
    $$PWD/src/utils

#    $$PWD/src/ui/main \
#    $$PWD/src/ui/auth \
#    $$PWD/src/ui/video \
#    $$PWD/src/ui/common \



# -------------------------------------------------
# 3. 源文件
# -------------------------------------------------

SOURCES += \
        src/main.cpp \
        src/ui//main/maindashboardwidget.cpp \
    src/db/singledb.cpp \
    src/utils/transcoder.cpp \
    src/thread/camerathread.cpp \
    src/thread/recordthread.cpp \
    src/utils/encodetoh264.cpp \
    src/data/yuvframequeue.cpp \
    src/controller/settingscontroller.cpp \
    src/model/entity/settingsentity.cpp \
    src/ui/settingsdialog.cpp \
    src/utils/configmanager.cpp \
    src/ui/welcome/myitem.cpp \
    src/ui/welcome/welcomewidget.cpp \
    src/ui//main/leftenvpanel.cpp \
    src/ui/main/centervideopanel.cpp \
    src/ui/main/rightalarmpanel.cpp \
    src/ui/auth/verifycodelabel.cpp \
    src/model/entity/userentity.cpp \
    src/model/dao/userdao.cpp \
    src/controller/authcontroller.cpp \
    src/ui/auth/loginwidget.cpp \
    src/ui/auth/registerwidget.cpp \
    src/controller/sensorcontroller.cpp \
    src/model/entity/sensordataentity.cpp \
    src/model/dao/sensordatadao.cpp \
    src/model/entity/deviceentity.cpp \
    src/model/dao/devicedao.cpp \
    src/model/entity/alarmentity.cpp \
    src/model/dao/alarmdao.cpp \
    src/controller/videocontroller.cpp \
    src/ui/main/cameralivewidget.cpp \
    src/model/entity/videofileentity.cpp \
    src/model/dao/videofiledao.cpp \
    src/ui/main/miniplaywidget.cpp \
    src/thread/playthread.cpp \
    src/ui/video/playbackwindow.cpp \
    src/ui/video/videoplayerwidget.cpp \
    src/ui/video/downloaddialog.cpp

HEADERS += \
        src/ui//main/maindashboardwidget.h \
    src/db/singledb.h \
    src/db/sqlite3.h \
    src/utils/transcoder.h \
    src/thread/camerathread.h \
    src/thread/recordthread.h \
    src/utils/encodetoh264.h \
    src/data/yuvframequeue.h \
    src/controller/settingscontroller.h \
    src/model/entity/settingsentity.h \
    src/ui/settingsdialog.h \
    src/utils/configmanager.h \
    src/ui/welcome/myitem.h \
    src/ui/welcome/welcomewidget.h \
    src/ui//main/leftenvpanel.h \
    src/ui/main/centervideopanel.h \
    src/ui/main/rightalarmpanel.h \
    src/ui/auth/verifycodelabel.h \
    src/model/entity/userentity.h \
    src/model/dao/userdao.h \
    src/controller/authcontroller.h \
    src/ui/auth/loginwidget.h \
    src/ui/auth/registerwidget.h \
    src/controller/sensorcontroller.h \
    src/model/entity/sensordataentity.h \
    src/model/dao/sensordatadao.h \
    src/model/entity/deviceentity.h \
    src/model/dao/devicedao.h \
    src/model/entity/alarmentity.h \
    src/model/dao/alarmdao.h \
    src/controller/videocontroller.h \
    src/ui/main/cameralivewidget.h \
    src/model/entity/videofileentity.h \
    src/model/dao/videofiledao.h \
    src/ui/main/miniplaywidget.h \
    src/thread/playthread.h \
    src/ui/video/playbackwindow.h \
    src/ui/video/videoplayerwidget.h \
    src/ui/video/downloaddialog.h




# -------------------------------------------------
# 4. 资源文件
# -------------------------------------------------
RESOURCES += \
    src/resources/resources.qrc


# -------------------------------------------------
# 5. 链接第三方库
# -------------------------------------------------
# -------------------------
# Windows（MSVC / MinGW）
# -------------------------
win32 {
    # sqlite3 静态/导入库
    LIBS += $$PWD/3rdparty/sqlite3/sqlite3.lib

    INCLUDEPATH += \
        $$PWD/3rdparty/ffmpeg/include
    # FFmpeg 各模块 .lib
    LIBS += \
        $$PWD/3rdparty/ffmpeg/lib/avcodec.lib  \
        $$PWD/3rdparty/ffmpeg/lib/avdevice.lib  \
        $$PWD/3rdparty/ffmpeg/lib/avfilter.lib  \
        $$PWD/3rdparty/ffmpeg/lib/avformat.lib  \
        $$PWD/3rdparty/ffmpeg/lib/avutil.lib  \
        $$PWD/3rdparty/ffmpeg/lib/swresample.lib  \
        $$PWD/3rdparty/ffmpeg/lib/swscale.lib
}

# -------------------------
# Linux（x86_64）
# -------------------------
unix:!macx {
    LIBS += -lsqlite3

    INCLUDEPATH += /usr/local/ffmpeg/include

    LIBS+= -L/usr/local/ffmpeg/lib \
           -lavcodec \
           -lavdevice \
           -lavfilter \
           -lavformat \
           -lavutil \
           -lswresample \
           -lswscale
}



# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target






