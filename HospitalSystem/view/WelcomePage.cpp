// ============================================================
// WelcomePage.cpp
// ============================================================
#include "WelcomePage.h"
#include "PageIds.h"

#include <QVBoxLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QStyle>

namespace {
struct CardInfo { PageId page; const char *title; const char *sub; const char *color; QStyle::StandardPixmap icon; };
const CardInfo kCards[] = {
    { PageId::Patient,     "患者管理", "Patient Records",  "#2563eb", QStyle::SP_FileDialogContentsView },
    { PageId::Doctor,      "医生管理", "Doctor Management","#0891b2", QStyle::SP_ComputerIcon },
    { PageId::Department,  "科室管理", "Departments",      "#7c3aed", QStyle::SP_DirIcon },
    { PageId::History,     "操作记录", "Operation Log",    "#d97706", QStyle::SP_FileDialogDetailedView },
    { PageId::GenericQuery,"通用查询", "SQL Query",        "#059669", QStyle::SP_DialogHelpButton },
    { PageId::Patient,     "患者检索", "Search & Filter",  "#db2777", QStyle::SP_FileDialogInfoView },
};
}

WelcomePage::WelcomePage(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("welcomePage"));
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(48, 36, 48, 28);
    root->setSpacing(18);

    auto *head = new QHBoxLayout();
    auto *titleBox = new QVBoxLayout();
    auto *title = new QLabel(QStringLiteral("欢迎回来"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    auto *sub = new QLabel(QStringLiteral("请选择需要使用的功能模块，所有数据变更都会实时写入数据库。"), this);
    sub->setObjectName(QStringLiteral("pageSubtitle"));
    titleBox->addWidget(title);
    titleBox->addWidget(sub);
    head->addLayout(titleBox);
    head->addStretch(1);
    m_userLabel = new QLabel(this);
    m_userLabel->setObjectName(QStringLiteral("userChip"));
    head->addWidget(m_userLabel, 0, Qt::AlignRight | Qt::AlignVCenter);
    root->addLayout(head);

    auto *line = new QFrame(this);
    line->setObjectName(QStringLiteral("hLine"));
    line->setFrameShape(QFrame::HLine);
    root->addWidget(line);

    auto *grid = new QGridLayout();
    grid->setSpacing(20);
    for (int i = 0; i < 6; ++i) {
        const CardInfo &c = kCards[i];
        auto *btn = new QPushButton(this);
        btn->setObjectName(QStringLiteral("navCard"));
        btn->setFixedHeight(148);
        btn->setIcon(style()->standardIcon(c.icon));
        btn->setIconSize(QSize(34, 34));
        btn->setText(QStringLiteral("   %1\n   %2")
                     .arg(QString::fromUtf8(c.title), QString::fromLatin1(c.sub)));
        btn->setStyleSheet(QStringLiteral(
            "QPushButton#navCard{ border:1px solid #e2e8f0; border-top:4px solid %1; "
            "border-radius:10px; background:#ffffff; text-align:left; padding:16px; "
            "font-size:15px; font-weight:600; color:#1e293b; }"
            "QPushButton#navCard:hover{ background:#f8fbff; border-color:%1; }")
            .arg(QString::fromLatin1(c.color)));
        const PageId target = c.page;
        connect(btn, &QPushButton::clicked, this, [this, target] {
            emit pageRequested(target);
        });
        grid->addWidget(btn, i / 3, i % 3);
    }
    root->addLayout(grid);
    root->addStretch(1);

    auto *footer = new QLabel(
        QStringLiteral("开发者：%1　学号：%2　班级：%3　|　View / Model 架构 · Qt SQL")
            .arg(AppInfo::developerName(), AppInfo::studentId(), AppInfo::className()), this);
    footer->setObjectName(QStringLiteral("footerLabel"));
    footer->setAlignment(Qt::AlignCenter);
    root->addWidget(footer);
}

void WelcomePage::setUserInfo(const QString &name, const QString &userId)
{
    m_userLabel->setText(QStringLiteral("当前用户：%1（%2）").arg(name, userId));
}
