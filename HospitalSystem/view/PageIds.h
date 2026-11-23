// ============================================================
// PageIds.h —— 页面索引与全局展示信息
// ============================================================
#pragma once
#include <QString>

enum class PageId {
    Login = 0,
    Welcome,
    Patient,
    PatientEdit,
    Doctor,
    Department,
    History,
    GenericQuery,
    Count
};

inline int pageIndex(PageId p) { return static_cast<int>(p); }

namespace AppInfo
{
inline QString developerName() { return QStringLiteral("陈奕宏"); }
inline QString studentId()     { return QStringLiteral("2024414290204"); }
inline QString className()     { return QStringLiteral("24软卓2班"); }
inline QString appTitle()      { return QStringLiteral("医院诊疗系统 · 用户信息管理"); }
inline QString course()        { return QStringLiteral("Qt应用程序开发  实验三"); }
inline QString signature()     { return developerName() + QStringLiteral("  ") + studentId(); }
}
