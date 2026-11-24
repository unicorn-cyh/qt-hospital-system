# ===========================================================
# 单元测试工程（QtTest）：与主工程共用 db/ 源码，不重复实现逻辑
# 构建：qmake tests.pro && mingw32-make -j4 && release/tst_repository.exe
# ===========================================================
QT += core sql testlib
QT -= gui widgets

CONFIG += c++17 console testcase
CONFIG -= app_bundle

TEMPLATE = app
TARGET = tst_repository

INCLUDEPATH += $$PWD/.. $$PWD/../db

SOURCES += \
    tst_repository.cpp \
    ../db/DatabaseManager.cpp \
    ../db/Repository.cpp

HEADERS += \
    ../db/DatabaseManager.h \
    ../db/Repository.h

# 建表/种子 SQL 与主工程共用同一份资源，保证测试与运行时行为一致
RESOURCES += ../sql.qrc

DEFINES += QT_DEPRECATED_WARNINGS
