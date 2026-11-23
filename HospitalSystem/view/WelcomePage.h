// ============================================================
// WelcomePage.h —— 欢迎 / 功能导航页
// ============================================================
#pragma once
#include <QWidget>
#include "PageIds.h"

class QLabel;

class WelcomePage : public QWidget
{
    Q_OBJECT
public:
    explicit WelcomePage(QWidget *parent = nullptr);
    void setUserInfo(const QString &name, const QString &userId);

signals:
    void pageRequested(PageId page);

private:
    QLabel *m_userLabel = nullptr;
};
