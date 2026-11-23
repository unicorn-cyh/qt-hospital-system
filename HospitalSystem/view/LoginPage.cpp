// ============================================================
// LoginPage.cpp
// ============================================================
#include "LoginPage.h"
#include "PageIds.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QFrame>
#include <QStyle>

LoginPage::LoginPage(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("loginPage"));

    auto *outer = new QVBoxLayout(this);
    outer->addStretch(2);

    // 数据库连接异常横幅（默认隐藏，由 MainWindow 控制）
    m_dbBanner = new QLabel(this);
    m_dbBanner->setObjectName(QStringLiteral("dbBanner"));
    m_dbBanner->setWordWrap(false);
    m_dbBanner->setFixedWidth(760);
    m_dbBanner->setMinimumHeight(34);
    m_dbBanner->setAlignment(Qt::AlignCenter);
    m_dbBanner->setVisible(false);
    outer->addWidget(m_dbBanner, 0, Qt::AlignHCenter);

    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("loginCard"));
    card->setFixedWidth(460);
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(38, 34, 38, 30);
    cardLayout->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("欢迎使用诊疗测试系统"), card);
    title->setObjectName(QStringLiteral("loginTitle"));
    title->setAlignment(Qt::AlignCenter);
    auto *subtitle = new QLabel(QStringLiteral("医院诊疗系统 · 用户信息管理平台"), card);
    subtitle->setObjectName(QStringLiteral("loginSubtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(title);
    cardLayout->addWidget(subtitle);
    cardLayout->addSpacing(12);

    auto *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(14);

    m_userEdit = new QLineEdit(card);
    m_userEdit->setObjectName(QStringLiteral("fieldInput"));
    m_userEdit->setPlaceholderText(QStringLiteral("请输入用户名"));
    m_userEdit->setText(QStringLiteral("admin"));           // 演示用默认账号
    m_userEdit->setClearButtonEnabled(true);
    m_pwdEdit = new QLineEdit(card);
    m_pwdEdit->setObjectName(QStringLiteral("fieldInput"));
    m_pwdEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    m_pwdEdit->setEchoMode(QLineEdit::Password);
    m_pwdEdit->setText(QStringLiteral("123456"));          // 演示用默认口令
    m_pwdEdit->setClearButtonEnabled(true);
    form->addRow(QStringLiteral("用户名："), m_userEdit);
    form->addRow(QStringLiteral("密　码："), m_pwdEdit);
    cardLayout->addLayout(form);

    m_msgLabel = new QLabel(card);
    m_msgLabel->setObjectName(QStringLiteral("loginMessage"));
    m_msgLabel->setWordWrap(true);
    m_msgLabel->setMinimumHeight(20);
    cardLayout->addWidget(m_msgLabel);

    auto *btnRow = new QHBoxLayout();
    btnRow->setSpacing(14);
    m_loginButton = new QPushButton(QStringLiteral("登 录"), card);
    m_loginButton->setObjectName(QStringLiteral("primaryButton"));
    m_loginButton->setDefault(true);
    m_registerButton = new QPushButton(QStringLiteral("注 册"), card);
    m_registerButton->setObjectName(QStringLiteral("secondaryButton"));
    btnRow->addWidget(m_registerButton);
    btnRow->addWidget(m_loginButton);
    cardLayout->addLayout(btnRow);
    cardLayout->addSpacing(6);

    auto *hint = new QLabel(
        QStringLiteral("演示账号：admin / 123456　　开发者：%1  %2")
            .arg(AppInfo::developerName(), AppInfo::studentId()), card);
    hint->setObjectName(QStringLiteral("hintLabel"));
    hint->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(hint);

    outer->addWidget(card, 0, Qt::AlignHCenter);

    auto *footer = new QLabel(
        QStringLiteral("%1　|　%2　|　Qt 6 · Qt SQL · Model/View")
            .arg(AppInfo::course(), AppInfo::className()), this);
    footer->setObjectName(QStringLiteral("footerLabel"));
    footer->setAlignment(Qt::AlignCenter);
    outer->addWidget(footer);
    outer->addStretch(3);

    connect(m_loginButton, &QPushButton::clicked, this, [this] {
        emit loginRequested(m_userEdit->text(), m_pwdEdit->text());
    });
    connect(m_pwdEdit, &QLineEdit::returnPressed, this, [this] {
        emit loginRequested(m_userEdit->text(), m_pwdEdit->text());
    });
    connect(m_userEdit, &QLineEdit::returnPressed, this, [this] { m_pwdEdit->setFocus(); });
    connect(m_registerButton, &QPushButton::clicked, this, &LoginPage::registerRequested);
}

void LoginPage::showMessage(const QString &text, bool isError)
{
    m_msgLabel->setText(text);
    m_msgLabel->setProperty("error", isError);
    m_msgLabel->style()->unpolish(m_msgLabel);
    m_msgLabel->style()->polish(m_msgLabel);
    if (isError) m_pwdEdit->selectAll();
}

void LoginPage::setDatabaseAvailable(bool ok, const QString &detail)
{
    Q_UNUSED(detail);                 // 详细原因显示在主窗口顶部红色横幅，避免此处文字过长
    m_dbBanner->setVisible(!ok);
    if (!ok) {
        m_dbBanner->setText(
            QStringLiteral("⚠ 数据库连接失败，登录已禁用。请点击顶部工具栏「连接设置」或「重试连接」恢复。"));
    }
    m_loginButton->setEnabled(ok);
    m_registerButton->setEnabled(ok);
}

void LoginPage::clearPassword() { m_pwdEdit->clear(); }

QString LoginPage::username() const { return m_userEdit->text(); }
QString LoginPage::password() const { return m_pwdEdit->text(); }
