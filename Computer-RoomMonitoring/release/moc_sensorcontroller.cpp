/****************************************************************************
** Meta object code from reading C++ file 'sensorcontroller.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.9.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../src/controller/sensorcontroller.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'sensorcontroller.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.9.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_SensorController_t {
    QByteArrayData data[25];
    char stringdata0[310];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_SensorController_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_SensorController_t qt_meta_stringdata_SensorController = {
    {
QT_MOC_LITERAL(0, 0, 16), // "SensorController"
QT_MOC_LITERAL(1, 17, 14), // "envDataUpdated"
QT_MOC_LITERAL(2, 32, 0), // ""
QT_MOC_LITERAL(3, 33, 11), // "temperature"
QT_MOC_LITERAL(4, 45, 8), // "humidity"
QT_MOC_LITERAL(5, 54, 12), // "illumination"
QT_MOC_LITERAL(6, 67, 11), // "sampleIndex"
QT_MOC_LITERAL(7, 79, 19), // "serialStatusChanged"
QT_MOC_LITERAL(8, 99, 7), // "message"
QT_MOC_LITERAL(9, 107, 2), // "ok"
QT_MOC_LITERAL(10, 110, 15), // "ledStateChanged"
QT_MOC_LITERAL(11, 126, 2), // "on"
QT_MOC_LITERAL(12, 129, 15), // "fanStateChanged"
QT_MOC_LITERAL(13, 145, 17), // "sensorDataSampled"
QT_MOC_LITERAL(14, 163, 16), // "SensorDataEntity"
QT_MOC_LITERAL(15, 180, 6), // "entity"
QT_MOC_LITERAL(16, 187, 20), // "todayTempStatChanged"
QT_MOC_LITERAL(17, 208, 7), // "minTemp"
QT_MOC_LITERAL(18, 216, 7), // "maxTemp"
QT_MOC_LITERAL(19, 224, 11), // "alarmRaised"
QT_MOC_LITERAL(20, 236, 9), // "alarmType"
QT_MOC_LITERAL(21, 246, 10), // "alarmLevel"
QT_MOC_LITERAL(22, 257, 13), // "alarmTimeText"
QT_MOC_LITERAL(23, 271, 17), // "onSerialReadyRead"
QT_MOC_LITERAL(24, 289, 20) // "onSampleTimerTimeout"

    },
    "SensorController\0envDataUpdated\0\0"
    "temperature\0humidity\0illumination\0"
    "sampleIndex\0serialStatusChanged\0message\0"
    "ok\0ledStateChanged\0on\0fanStateChanged\0"
    "sensorDataSampled\0SensorDataEntity\0"
    "entity\0todayTempStatChanged\0minTemp\0"
    "maxTemp\0alarmRaised\0alarmType\0alarmLevel\0"
    "alarmTimeText\0onSerialReadyRead\0"
    "onSampleTimerTimeout"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_SensorController[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       9,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       7,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    4,   59,    2, 0x06 /* Public */,
       7,    2,   68,    2, 0x06 /* Public */,
      10,    1,   73,    2, 0x06 /* Public */,
      12,    1,   76,    2, 0x06 /* Public */,
      13,    1,   79,    2, 0x06 /* Public */,
      16,    2,   82,    2, 0x06 /* Public */,
      19,    4,   87,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      23,    0,   96,    2, 0x08 /* Private */,
      24,    0,   97,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::Float, QMetaType::Float, QMetaType::Float, QMetaType::Int,    3,    4,    5,    6,
    QMetaType::Void, QMetaType::QString, QMetaType::Bool,    8,    9,
    QMetaType::Void, QMetaType::Bool,   11,
    QMetaType::Void, QMetaType::Bool,   11,
    QMetaType::Void, 0x80000000 | 14,   15,
    QMetaType::Void, QMetaType::Double, QMetaType::Double,   17,   18,
    QMetaType::Void, QMetaType::Int, QMetaType::Int, QMetaType::QString, QMetaType::QString,   20,   21,   22,    8,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void SensorController::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        SensorController *_t = static_cast<SensorController *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->envDataUpdated((*reinterpret_cast< float(*)>(_a[1])),(*reinterpret_cast< float(*)>(_a[2])),(*reinterpret_cast< float(*)>(_a[3])),(*reinterpret_cast< int(*)>(_a[4]))); break;
        case 1: _t->serialStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< bool(*)>(_a[2]))); break;
        case 2: _t->ledStateChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 3: _t->fanStateChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 4: _t->sensorDataSampled((*reinterpret_cast< const SensorDataEntity(*)>(_a[1]))); break;
        case 5: _t->todayTempStatChanged((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2]))); break;
        case 6: _t->alarmRaised((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< QString(*)>(_a[3])),(*reinterpret_cast< QString(*)>(_a[4]))); break;
        case 7: _t->onSerialReadyRead(); break;
        case 8: _t->onSampleTimerTimeout(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            typedef void (SensorController::*_t)(float , float , float , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SensorController::envDataUpdated)) {
                *result = 0;
                return;
            }
        }
        {
            typedef void (SensorController::*_t)(const QString & , bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SensorController::serialStatusChanged)) {
                *result = 1;
                return;
            }
        }
        {
            typedef void (SensorController::*_t)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SensorController::ledStateChanged)) {
                *result = 2;
                return;
            }
        }
        {
            typedef void (SensorController::*_t)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SensorController::fanStateChanged)) {
                *result = 3;
                return;
            }
        }
        {
            typedef void (SensorController::*_t)(const SensorDataEntity & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SensorController::sensorDataSampled)) {
                *result = 4;
                return;
            }
        }
        {
            typedef void (SensorController::*_t)(double , double );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SensorController::todayTempStatChanged)) {
                *result = 5;
                return;
            }
        }
        {
            typedef void (SensorController::*_t)(int , int , QString , QString );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SensorController::alarmRaised)) {
                *result = 6;
                return;
            }
        }
    }
}

const QMetaObject SensorController::staticMetaObject = {
    { &QObject::staticMetaObject, qt_meta_stringdata_SensorController.data,
      qt_meta_data_SensorController,  qt_static_metacall, nullptr, nullptr}
};


const QMetaObject *SensorController::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *SensorController::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_SensorController.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int SensorController::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 9)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 9;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 9)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 9;
    }
    return _id;
}

// SIGNAL 0
void SensorController::envDataUpdated(float _t1, float _t2, float _t3, int _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)), const_cast<void*>(reinterpret_cast<const void*>(&_t3)), const_cast<void*>(reinterpret_cast<const void*>(&_t4)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void SensorController::serialStatusChanged(const QString & _t1, bool _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void SensorController::ledStateChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void SensorController::fanStateChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void SensorController::sensorDataSampled(const SensorDataEntity & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void SensorController::todayTempStatChanged(double _t1, double _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}

// SIGNAL 6
void SensorController::alarmRaised(int _t1, int _t2, QString _t3, QString _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)), const_cast<void*>(reinterpret_cast<const void*>(&_t3)), const_cast<void*>(reinterpret_cast<const void*>(&_t4)) };
    QMetaObject::activate(this, &staticMetaObject, 6, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
