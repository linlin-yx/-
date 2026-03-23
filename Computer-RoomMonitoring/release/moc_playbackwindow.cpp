/****************************************************************************
** Meta object code from reading C++ file 'playbackwindow.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.9.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../src/ui/video/playbackwindow.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'playbackwindow.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.9.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_PlaybackWindow_t {
    QByteArrayData data[18];
    char stringdata0[306];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_PlaybackWindow_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_PlaybackWindow_t qt_meta_stringdata_PlaybackWindow = {
    {
QT_MOC_LITERAL(0, 0, 14), // "PlaybackWindow"
QT_MOC_LITERAL(1, 15, 19), // "backToMainRequested"
QT_MOC_LITERAL(2, 35, 0), // ""
QT_MOC_LITERAL(3, 36, 15), // "logoutRequested"
QT_MOC_LITERAL(4, 52, 16), // "onSystemTimeTick"
QT_MOC_LITERAL(5, 69, 14), // "onQueryClicked"
QT_MOC_LITERAL(6, 84, 24), // "onVideoItemDoubleClicked"
QT_MOC_LITERAL(7, 109, 16), // "QListWidgetItem*"
QT_MOC_LITERAL(8, 126, 4), // "item"
QT_MOC_LITERAL(9, 131, 17), // "onPrevPageClicked"
QT_MOC_LITERAL(10, 149, 17), // "onNextPageClicked"
QT_MOC_LITERAL(11, 167, 19), // "onPageButtonClicked"
QT_MOC_LITERAL(12, 187, 23), // "onPlayerRequestNextAuto"
QT_MOC_LITERAL(13, 211, 25), // "onPlayerRequestNextRandom"
QT_MOC_LITERAL(14, 237, 23), // "onPlayerExportRequested"
QT_MOC_LITERAL(15, 261, 8), // "filePath"
QT_MOC_LITERAL(16, 270, 19), // "onBackToMainClicked"
QT_MOC_LITERAL(17, 290, 15) // "onLogoutClicked"

    },
    "PlaybackWindow\0backToMainRequested\0\0"
    "logoutRequested\0onSystemTimeTick\0"
    "onQueryClicked\0onVideoItemDoubleClicked\0"
    "QListWidgetItem*\0item\0onPrevPageClicked\0"
    "onNextPageClicked\0onPageButtonClicked\0"
    "onPlayerRequestNextAuto\0"
    "onPlayerRequestNextRandom\0"
    "onPlayerExportRequested\0filePath\0"
    "onBackToMainClicked\0onLogoutClicked"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_PlaybackWindow[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
      13,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       2,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   79,    2, 0x06 /* Public */,
       3,    0,   80,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       4,    0,   81,    2, 0x08 /* Private */,
       5,    0,   82,    2, 0x08 /* Private */,
       6,    1,   83,    2, 0x08 /* Private */,
       9,    0,   86,    2, 0x08 /* Private */,
      10,    0,   87,    2, 0x08 /* Private */,
      11,    0,   88,    2, 0x08 /* Private */,
      12,    0,   89,    2, 0x08 /* Private */,
      13,    0,   90,    2, 0x08 /* Private */,
      14,    1,   91,    2, 0x08 /* Private */,
      16,    0,   94,    2, 0x08 /* Private */,
      17,    0,   95,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 7,    8,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   15,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void PlaybackWindow::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        PlaybackWindow *_t = static_cast<PlaybackWindow *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->backToMainRequested(); break;
        case 1: _t->logoutRequested(); break;
        case 2: _t->onSystemTimeTick(); break;
        case 3: _t->onQueryClicked(); break;
        case 4: _t->onVideoItemDoubleClicked((*reinterpret_cast< QListWidgetItem*(*)>(_a[1]))); break;
        case 5: _t->onPrevPageClicked(); break;
        case 6: _t->onNextPageClicked(); break;
        case 7: _t->onPageButtonClicked(); break;
        case 8: _t->onPlayerRequestNextAuto(); break;
        case 9: _t->onPlayerRequestNextRandom(); break;
        case 10: _t->onPlayerExportRequested((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 11: _t->onBackToMainClicked(); break;
        case 12: _t->onLogoutClicked(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            typedef void (PlaybackWindow::*_t)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&PlaybackWindow::backToMainRequested)) {
                *result = 0;
                return;
            }
        }
        {
            typedef void (PlaybackWindow::*_t)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&PlaybackWindow::logoutRequested)) {
                *result = 1;
                return;
            }
        }
    }
}

const QMetaObject PlaybackWindow::staticMetaObject = {
    { &QWidget::staticMetaObject, qt_meta_stringdata_PlaybackWindow.data,
      qt_meta_data_PlaybackWindow,  qt_static_metacall, nullptr, nullptr}
};


const QMetaObject *PlaybackWindow::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *PlaybackWindow::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_PlaybackWindow.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int PlaybackWindow::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 13)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 13;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 13)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 13;
    }
    return _id;
}

// SIGNAL 0
void PlaybackWindow::backToMainRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void PlaybackWindow::logoutRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
