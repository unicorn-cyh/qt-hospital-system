# ===========================================================
# 实验3  医院诊疗系统 —— qmake 工程
# Qt 6.11.2 / MinGW 13.1.0 64-bit；界面全部采用代码化方式构建
# ===========================================================
QT += core gui widgets sql

CONFIG += c++17
CONFIG -= app_bundle

TEMPLATE = app
TARGET = HospitalSystem

DEFINES += QT_DEPRECATED_WARNINGS

# MinGW 源码统一保存为 UTF-8（无 BOM），中文字符串按 UTF-8 处理
msvc: QMAKE_CXXFLAGS += /utf-8

INCLUDEPATH += $$PWD/db $$PWD/model $$PWD/view $$PWD/util

SOURCES += \
    main.cpp \
    db/DatabaseManager.cpp \
    db/Repository.cpp \
    model/PatientModel.cpp \
    model/Delegates.cpp \
    view/MainWindow.cpp \
    view/LoginPage.cpp \
    view/WelcomePage.cpp \
    view/PatientPage.cpp \
    view/PatientEditPage.cpp \
    view/ManagePages.cpp \
    util/SelfTest.cpp

HEADERS += \
    db/DatabaseManager.h \
    db/Repository.h \
    model/PatientModel.h \
    model/Delegates.h \
    view/MainWindow.h \
    view/PageIds.h \
    view/LoginPage.h \
    view/WelcomePage.h \
    view/PatientPage.h \
    view/PatientEditPage.h \
    view/ManagePages.h \
    util/SelfTest.h

RESOURCES += sql.qrc

# 默认部署规则
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
