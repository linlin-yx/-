/****************************************************************************
** Meta object code from reading C++ file 'videoplayerwidget.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.9.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../src/ui/video/videoplayerwidget.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'videoplayerwidget.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.9.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_VideoPlayerWidget_t {
    QByteArrayData data[17];
    char stringdata0[222];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_VideoPlayerWidget_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_VideoPlayerWidget_t qt_meta_stringdata_VideoPlayerWidget = {
    {
QT_MOC_LITERAL(0, 0, 17), // "VideoPlayerWidget"
QT_MOC_LITERAL(1, 18, 15), // "requestNextAuto"
QT_MOC_LITERAL(2, 34, 0), // ""
QT_MOC_LITERAL(3, 35, 17), // "requestNextRandom"
QT_MOC_LITERAL(4, 53, 15), // "exportRequested"
QT_MOC_LITERAL(5, 69, 8), // "filePath"
QT_MOC_LITERAL(6, 78, 7), // "onFrame"
QT_MOC_LITERAL(7, 86, 3), // "img"
QT_MOC_LITERAL(8, 90, 17), // "onProgressUpdated"
QT_MOC_LITERAL(9, 108, 7), // "percent"
QT_MOC_LITERAL(10, 116, 16), // "onThreadFinished"
QT_MOC_LITERAL(11, 133, 18), // "onPlayPauseClicked"
QT_MOC_LITERAL(12, 152, 14), // "onSpeedChanged"
QT_MOC_LITERAL(13, 167, 5), // "index"
QT_MOC_LITERAL(14, 173, 15), // "onSliderPressed"
QT_MOC_LITERAL(15, 189, 16), // "onSliderReleased"
QT_MOC_LITERAL(16, 206, 15) // "onExportClicked"

    },
    "VideoPlayerWidget\0requestNextAuto\0\0"
    "requestNextRandom\0exportRequested\0"
    "filePath\0onFrame\0img\0onProgressUpdated\0"
    "percent\0onThreadFinished\0onPlayPauseClicked\0"
    "onSpeedChanged\0index\0onSliderPressed\0"
    "onSliderReleased\0onExportClicked"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_VideoPlayerWidget[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
      11,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   69,    2, 0x06 /* Public */,
       3,    0,   70,    2, 0x06 /* Public */,
       4,    1,   71,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       6,    1,   74,    2, 0x08 /* Private */,
       8,    1,   77,    2, 0x08 /* Private */,
      10,    0,   80,    2, 0x08 /* Private */,
      11,    0,   81,    2, 0x08 /* Private */,
      12,    1,   82,    2, 0x08 /* Private */,
      14,    0,   85,    2, 0x08 /* Private */,
      15,    0,   86,    2, 0x08 /* Private */,
      16,    0,   87,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,    5,

 // slots: parameters
    QMetaType::Void, QMetaType::QImage,    7,
    QMetaType::Void, QMetaType::Int,    9,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,   13,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void VideoPlayerWidget::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        VideoPlayerWidget *_t = static_cast<VideoPlayerWidget *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->requestNextAuto(); break;
        case 1: _t->requestNextRandom(); break;
        case 2: _t->exportRequested((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 3: _t->onFrame((*reinterpret_cast< const QImage(*)>(_a[1]))); break;
        case 4: _t->onProgressUpdated((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 5: _t->onThreadFinished(); break;
        case 6: _t->onPlayPauseClicked(); break;
        case 7: _t->onSpeedChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 8: _t->onSliderPressed(); break;
        case 9: _t->onSliderReleased(); break;
        case 10: _t->onExportClicked(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            typedef void (VideoPlayerWidget::*_t)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&VideoPlayerWidget::requestNextAuto)) {
                *result = 0;
                return;
            }
        }
        {
            typedef void (VideoPlayerWidget::*_t)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&VideoPlayerWidget::requestNextRandom)) {
                *result = 1;
                return;
            }
        }
        {
            typedef void (VideoPlayerWidget::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&VideoPlayerWidget::exportRequested)) {
                *result = 2;
                return;
            }
        }
    }
}

const QMetaObject VideoPlayerWidget::staticMetaObject = {
    { &QWidget::staticMetaObject, qt_meta_stringdata_VideoPlayerWidget.data,
      qt_meta_data_VideoPlayerWidget,  qt_static_metacall, nullptr, nullptr}
};


const QMetaObject *VideoPlayerWidget::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *VideoPlayerWidget::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_VideoPlayerWidget.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int VideoPlayerWidget::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 11)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 11;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 11)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 11;
    }
    return _id;
}

// SIGNAL 0
void VideoPlayerWidget::requestNextAuto()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void VideoPlayerWidget::requestNextRandom()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void VideoPlayerWidget::exportRequested(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
