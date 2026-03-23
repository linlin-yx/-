/****************************************************************************
** Meta object code from reading C++ file 'playbackpage.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.9.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../src/ui/video/playbackpage.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'playbackpage.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.9.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_PlaybackPage_t {
    QByteArrayData data[10];
    char stringdata0[149];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_PlaybackPage_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_PlaybackPage_t qt_meta_stringdata_PlaybackPage = {
    {
QT_MOC_LITERAL(0, 0, 12), // "PlaybackPage"
QT_MOC_LITERAL(1, 13, 16), // "onSystemTimeTick"
QT_MOC_LITERAL(2, 30, 0), // ""
QT_MOC_LITERAL(3, 31, 14), // "onQueryClicked"
QT_MOC_LITERAL(4, 46, 24), // "onVideoItemDoubleClicked"
QT_MOC_LITERAL(5, 71, 16), // "QListWidgetItem*"
QT_MOC_LITERAL(6, 88, 4), // "item"
QT_MOC_LITERAL(7, 93, 17), // "onPrevPageClicked"
QT_MOC_LITERAL(8, 111, 17), // "onNextPageClicked"
QT_MOC_LITERAL(9, 129, 19) // "onPageButtonClicked"

    },
    "PlaybackPage\0onSystemTimeTick\0\0"
    "onQueryClicked\0onVideoItemDoubleClicked\0"
    "QListWidgetItem*\0item\0onPrevPageClicked\0"
    "onNextPageClicked\0onPageButtonClicked"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_PlaybackPage[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       6,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    0,   44,    2, 0x08 /* Private */,
       3,    0,   45,    2, 0x08 /* Private */,
       4,    1,   46,    2, 0x08 /* Private */,
       7,    0,   49,    2, 0x08 /* Private */,
       8,    0,   50,    2, 0x08 /* Private */,
       9,    0,   51,    2, 0x08 /* Private */,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 5,    6,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void PlaybackPage::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        PlaybackPage *_t = static_cast<PlaybackPage *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->onSystemTimeTick(); break;
        case 1: _t->onQueryClicked(); break;
        case 2: _t->onVideoItemDoubleClicked((*reinterpret_cast< QListWidgetItem*(*)>(_a[1]))); break;
        case 3: _t->onPrevPageClicked(); break;
        case 4: _t->onNextPageClicked(); break;
        case 5: _t->onPageButtonClicked(); break;
        default: ;
        }
    }
}

const QMetaObject PlaybackPage::staticMetaObject = {
    { &QWidget::staticMetaObject, qt_meta_stringdata_PlaybackPage.data,
      qt_meta_data_PlaybackPage,  qt_static_metacall, nullptr, nullptr}
};


const QMetaObject *PlaybackPage::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *PlaybackPage::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_PlaybackPage.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int PlaybackPage::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 6)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 6;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 6)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 6;
    }
    return _id;
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
