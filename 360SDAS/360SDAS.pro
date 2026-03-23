#-------------------------------------------------
#
# Project created by QtCreator 2026-02-07T17:59:30
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = 360SDAS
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

SOURCES += \
        main.cpp \
    view/mainwindow.cpp \
    view/splashwindow.cpp \
    view/settingswindow.cpp \
    view/loginwindow.cpp \
    view/registerwindow.cpp \
    view/videorecordwindow.cpp \
    view/featurerecordwindow.cpp \
    TcpClient/socketconnect.cpp \
    TcpClient/writethread.cpp \
    TcpClient/readthread.cpp \
    media/videostoragemanager.cpp \
    media/videoplayermanager.cpp \
    media/videoprocessor.cpp \
    TcpClient/protocol_decoder.cpp \
    view/drivemodelwindow.cpp \
    view/reversemodelwindow.cpp \
    view/aerialmodelwindow.cpp \
    view/videoplayerdialog.cpp

HEADERS += \
    view/mainwindow.h \
    view/splashwindow.h \
    view/settingswindow.h \
    view/loginwindow.h \
    view/registerwindow.h \
    view/videorecordwindow.h \
    view/featurerecordwindow.h \
    TcpClient/socketconnect.h \
    TcpClient/writethread.h \
    TcpClient/readthread.h \
    TcpClient/protocol_body.h \
    TcpClient/protocol_share.h \
    media/videostoragemanager.h \
    media/videoplayermanager.h \
    media/videoprocessor.h \
    TcpClient/protocol_decoder.h \
    view/drivemodelwindow.h \
    view/reversemodelwindow.h \
    view/aerialmodelwindow.h \
    view/videoplayerdialog.h

FORMS += \
    view/mainwindow.ui \
    view/splashwindow.ui \
    view/settingswindow.ui \
    view/loginwindow.ui \
    view/registerwindow.ui \
    view/videorecordwindow.ui \
    view/featurerecordwindow.ui \
    view/drivemodelwindow.ui \
    view/reversemodelwindow.ui \
    view/aerialmodelwindow.ui \
    view/videoplayerdialog.ui

RESOURCES += \
    resources.qrc

# Windows opencv
win32 {
    INCLUDEPATH += D:\opencv_3.4.2_Qt\include

    LIBS += D:\opencv_3.4.2_Qt\x86\bin\libopencv_*.dll \
            D:\opencv_3.4.2_Qt\x86\bin\opencv_ffmpeg342.dll
}

# Linux opencv
unix:!macx {
    INCLUDEPATH += /usr/local/include/
    LIBS += /usr/local/lib/libopencv_world.so
}


# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
