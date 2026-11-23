// ============================================================
// MainWindow.cpp —— Controller / QStackedWidget 页面调度
// ============================================================
#include "MainWindow.h"

#include "LoginPage.h"
#include "WelcomePage.h"
#include "PatientPage.h"
#include "PatientEditPage.h"
#include "ManagePages.h"
#include "PageIds.h"
#include "Repository.h"

#include <QApplication>
#include <QStackedWidget>
#include <QToolBar>
#include <QToolButton>
#include <QAction>
#include <QPushButton>
#include <QLabel>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QMessageBox>
#include <QDialog>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QStyle>
#include <QFileInfo>
#include <QDir>
#include <QTimer>
#include <QtGlobal>

namespace {

QString pageTitle(PageId p)
{
    switch (p) {
    case PageId::Login:        return QStringLiteral("用户登录");
    case PageId::Welcome:      return QStringLiteral("欢迎");
    case PageId::Patient:      return QStringLiteral("患者管理");
    case PageId::PatientEdit:  return QStringLiteral("编辑患者信息");
    case PageId::Doctor:       return QStringLiteral("医生管理");
    case PageId::Department:   return QStringLiteral("科室管理");
    case PageId::History:      return QStringLiteral("操作记录");
    case PageId::GenericQuery: return QStringLiteral("通用查询");
    default: return {};
    }
}

// 连接设置对话框：数据库连接失败时提供可修复的入口
class DbSettingsDialog : public QDialog
{
public:
    DbSettingsDialog(const DbConfig &cfg, QWidget *parent) : QDialog(parent)
    {
        setWindowTitle(QStringLiteral("数据库连接设置"));
        setMinimumWidth(430);
        auto *form = new QFormLayout(this);
        m_driver = new QComboBox(this);
        m_driver->addItems({QStringLiteral("QSQLITE"), QStringLiteral("QMYSQL"),
                            QStringLiteral("QODBC")});
        m_driver->setCurrentText(cfg.driver);
        m_name = new QLineEdit(cfg.name, this);
        m_host = new QLineEdit(cfg.host, this);
        m_port = new QSpinBox(this);
        m_port->setRange(1, 65535);
        m_port->setValue(cfg.port);
        m_user = new QLineEdit(cfg.user, this);
        m_pwd  = new QLineEdit(cfg.password, this);
        m_pwd->setEchoMode(QLineEdit::Password);
        form->addRow(QStringLiteral("驱动："), m_driver);
        form->addRow(QStringLiteral("文件/库名："), m_name);
        form->addRow(QStringLiteral("主机："), m_host);
        form->addRow(QStringLiteral("端口："), m_port);
        form->addRow(QStringLiteral("用户名："), m_user);
        form->addRow(QStringLiteral("密码："), m_pwd);
        form->addRow(new QLabel(QStringLiteral("SQLite 填 .db 文件绝对路径；MySQL 填库名。"), this));
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("连接"));
        buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
        form->addRow(buttons);
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    }
    DbConfig config() const
    {
        DbConfig c;
        c.driver = m_driver->currentText();
        c.name = m_name->text().trimmed();
        c.host = m_host->text().trimmed();
        c.port = m_port->value();
        c.user = m_user->text().trimmed();
        c.password = m_pwd->text();
        return c;
    }
private:
    QComboBox *m_driver; QLineEdit *m_name, *m_host, *m_user, *m_pwd; QSpinBox *m_port;
};

} // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("%1　—　%2").arg(AppInfo::appTitle(), AppInfo::course()));
    resize(1120, 720);
    setMinimumSize(940, 620);
    applyStyleSheet();
    buildUi();
    buildToolBar();
    wireSignals();
    gotoPage(PageId::Login, false);
}

void MainWindow::applyStyleSheet()
{
    qApp->setStyleSheet(QStringLiteral(R"(
        QWidget { font-family: 'Microsoft YaHei','Segoe UI',sans-serif; font-size:13px; color:#1e293b; }
        QMainWindow, QDialog { background:#f5f7fb; }
        QLabel#pageTitle { font-size:22px; font-weight:700; color:#0f172a; }
        QLabel#pageSubtitle { color:#64748b; font-size:13px; }
        QLabel#loginTitle { font-size:24px; font-weight:700; color:#0f172a; }
        QLabel#loginSubtitle { color:#64748b; font-size:13px; }
        QFrame#loginCard, QFrame#formCard, QFrame#tableFrame {
            background:#ffffff; border:1px solid #e2e8f0; border-radius:10px; }
        QLineEdit#fieldInput, QComboBox, QDateEdit, QDoubleSpinBox, QPlainTextEdit {
            border:1px solid #cbd5e1; border-radius:6px; padding:7px 9px;
            background:#ffffff; min-height:20px; selection-background-color:#bfdbfe; }
        QLineEdit#fieldInput:focus, QComboBox:focus, QDateEdit:focus,
        QDoubleSpinBox:focus, QPlainTextEdit:focus { border:1px solid #2563eb; }
        QLineEdit:read-only { background:#f1f5f9; color:#64748b; }
        QPushButton#primaryButton {
            background:#2563eb; color:#ffffff; border:none; border-radius:6px;
            padding:9px 22px; font-weight:600; }
        QPushButton#primaryButton:hover { background:#1d4ed8; }
        QPushButton#primaryButton:disabled { background:#94a3b8; }
        QPushButton#secondaryButton {
            background:#ffffff; color:#334155; border:1px solid #cbd5e1;
            border-radius:6px; padding:9px 16px; }
        QPushButton#secondaryButton:hover { background:#eef2f7; border-color:#94a3b8; }
        QPushButton#secondaryButton:disabled { color:#94a3b8; background:#f8fafc; }
        QTableView#dataTable { background:#ffffff; border:none; gridline-color:#eef2f7;
            selection-background-color:#dbeafe; selection-color:#0f172a; }
        QHeaderView::section { background:#f1f5f9; color:#475569; font-weight:600;
            border:none; border-right:1px solid #e2e8f0; border-bottom:1px solid #e2e8f0;
            padding:8px 6px; }
        QLabel#countLabel { color:#475569; font-weight:600; }
        QLabel#hintLabel, QLabel#footerLabel { color:#94a3b8; font-size:12px; }
        QLabel#emptyHint { color:#94a3b8; font-size:16px; }
        QLabel#loginMessage { color:#059669; }
        QLabel#loginMessage[error="true"] { color:#dc2626; }
        QLabel#dbBanner { background:#fef2f2; color:#b91c1c; border:1px solid #fecaca;
            padding:10px 14px; border-radius:6px; }
        QLabel#userChip { background:#e0f2fe; color:#0369a1; padding:8px 16px; border-radius:16px; }
        QLabel#toolbarTitle { font-size:15px; font-weight:700; color:#0f172a; }
        QToolBar { background:#ffffff; border-bottom:1px solid #e2e8f0; spacing:8px; padding:6px 12px; }
        QStatusBar { background:#ffffff; border-top:1px solid #e2e8f0; }
        QFrame#hLine { color:#e2e8f0; }
        QPlainTextEdit#sqlEditor { font-family:'Consolas','Courier New',monospace; }
    )"));
}

void MainWindow::buildUi()
{
    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_dbBanner = new QLabel(central);
    m_dbBanner->setObjectName(QStringLiteral("dbBanner"));
    m_dbBanner->setWordWrap(true);
    m_dbBanner->setVisible(false);
    root->addWidget(m_dbBanner);

    m_stack = new QStackedWidget(central);
    m_loginPage    = new LoginPage(m_stack);
    m_welcomePage  = new WelcomePage(m_stack);
    m_patientPage  = new PatientPage(m_stack);
    m_editPage     = new PatientEditPage(m_stack);
    m_doctorPage   = new DoctorPage(m_stack);
    m_deptPage     = new DepartmentPage(m_stack);
    m_historyPage  = new HistoryPage(m_stack);
    m_queryPage    = new GenericQueryPage(m_stack);
    for (QWidget *w : {static_cast<QWidget *>(m_loginPage), static_cast<QWidget *>(m_welcomePage),
                       static_cast<QWidget *>(m_patientPage), static_cast<QWidget *>(m_editPage),
                       static_cast<QWidget *>(m_doctorPage), static_cast<QWidget *>(m_deptPage),
                       static_cast<QWidget *>(m_historyPage), static_cast<QWidget *>(m_queryPage)})
        m_stack->addWidget(w);
    root->addWidget(m_stack, 1);
    setCentralWidget(central);

    statusBar()->showMessage(QStringLiteral("就绪"));
    auto *sig = new QLabel(QStringLiteral("开发者：%1　学号：%2")
                           .arg(AppInfo::developerName(), AppInfo::studentId()), this);
    sig->setObjectName(QStringLiteral("footerLabel"));
    statusBar()->addPermanentWidget(sig);
}

void MainWindow::buildToolBar()
{
    m_toolBar = new QToolBar(QStringLiteral("主工具栏"), this);
    m_toolBar->setMovable(false);
    m_toolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);
    addToolBar(m_toolBar);

    m_backAction = m_toolBar->addAction(style()->standardIcon(QStyle::SP_ArrowBack),
                                        QStringLiteral("返回"));
    connect(m_backAction, &QAction::triggered, this, &MainWindow::back);
    m_toolBar->addSeparator();

    m_titleLabel = new QLabel(QStringLiteral("用户登录"), m_toolBar);
    m_titleLabel->setObjectName(QStringLiteral("toolbarTitle"));
    m_toolBar->addWidget(m_titleLabel);

    auto *spacer = new QWidget(m_toolBar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(spacer);

    m_userLabel = new QLabel(QStringLiteral("未登录"), m_toolBar);
    m_userLabel->setObjectName(QStringLiteral("userChip"));
    m_toolBar->addWidget(m_userLabel);

    m_dbLabel = new QLabel(QStringLiteral("● 数据库未连接"), m_toolBar);
    m_toolBar->addWidget(m_dbLabel);

    auto *settingsBtn = new QToolButton(m_toolBar);
    settingsBtn->setText(QStringLiteral("连接设置"));
    settingsBtn->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_toolBar->addWidget(settingsBtn);
    connect(settingsBtn, &QToolButton::clicked, this, &MainWindow::onOpenDbSettings);

    auto *retryBtn = new QToolButton(m_toolBar);
    retryBtn->setText(QStringLiteral("重试连接"));
    retryBtn->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_toolBar->addWidget(retryBtn);
    connect(retryBtn, &QToolButton::clicked, this, &MainWindow::onRetryConnection);

    auto *logoutBtn = new QToolButton(m_toolBar);
    logoutBtn->setText(QStringLiteral("退出登录"));
    logoutBtn->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_toolBar->addWidget(logoutBtn);
    connect(logoutBtn, &QToolButton::clicked, this, &MainWindow::onLogout);

    auto *aboutBtn = new QToolButton(m_toolBar);
    aboutBtn->setText(QStringLiteral("关于"));
    aboutBtn->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_toolBar->addWidget(aboutBtn);
    connect(aboutBtn, &QToolButton::clicked, this, &MainWindow::onAbout);
}

void MainWindow::wireSignals()
{
    connect(m_loginPage, &LoginPage::loginRequested,
            this, &MainWindow::onLoginRequested);
    connect(m_loginPage, &LoginPage::registerRequested,
            this, &MainWindow::onRegisterRequested);
    connect(m_loginPage, &LoginPage::openDbSettingsRequested,
            this, &MainWindow::onOpenDbSettings);

    connect(m_welcomePage, &WelcomePage::pageRequested, this,
            [this](PageId p) { gotoPage(p); });

    connect(m_patientPage, &PatientPage::addRequested, this, &MainWindow::onAddPatient);
    connect(m_patientPage, &PatientPage::editRequested, this, &MainWindow::onEditPatient);
    connect(m_patientPage, &PatientPage::genericQueryRequested,
            this, &MainWindow::onShowGenericQuery);
    connect(m_patientPage, &PatientPage::statusMessage, this,
            [this](const QString &s) { showStatus(s); });
    connect(m_patientPage, &PatientPage::dataChanged, this,
            [this] { m_historyPage->refresh(); });

    connect(m_editPage, &PatientEditPage::saveRequested,
            this, &MainWindow::onSavePatient);
    connect(m_editPage, &PatientEditPage::cancelRequested,
            this, &MainWindow::onCancelEdit);

    auto relayStatus = [this](const QString &s) { showStatus(s); };
    connect(m_doctorPage,     &DoctorPage::statusMessage,     this, relayStatus);
    connect(m_deptPage,       &DepartmentPage::statusMessage, this, relayStatus);
    connect(m_historyPage,    &HistoryPage::statusMessage,    this, relayStatus);
    connect(m_queryPage,      &GenericQueryPage::statusMessage, this, relayStatus);
    connect(&DatabaseManager::instance(), &DatabaseManager::connectionStateChanged,
            this, [this](bool ok, const QString &msg) {
                if (!ok) setDatabaseState(false, msg);
            });
}

bool MainWindow::connectDatabase(const DbConfig &cfg, bool interactive)
{
    m_cfg = cfg;
    QString error;
    DatabaseManager &dm = DatabaseManager::instance();
    bool ok = dm.open(cfg, &error);
    if (ok) ok = dm.initialize(&error);
    if (!ok) {
        setDatabaseState(false, error);
        if (interactive && !m_selfTest)
            QMessageBox::critical(this, QStringLiteral("数据库连接失败"),
                QStringLiteral("%1\n\n请检查：\n1) 数据库文件路径/服务是否可用；\n"
                               "2) 磁盘目录是否存在且可写；\n3) Qt SQL 驱动是否安装。\n\n"
                               "可通过工具栏「连接设置」修改后重试。").arg(error));
        return false;
    }
    setDatabaseState(true, QStringLiteral("数据库连接成功：%1").arg(cfg.describe()));
    m_patientPage->rebindModel();
    refreshAllPages();
    showStatus(QStringLiteral("数据库连接成功，已加载 %1 条患者数据。")
               .arg(Repository::patientCount()));
    return true;
}

void MainWindow::setDatabaseState(bool ok, const QString &detail)
{
    m_dbReady = ok;
    m_dbLabel->setText(ok ? QStringLiteral("● 数据库已连接")
                          : QStringLiteral("● 数据库未连接"));
    m_dbLabel->setStyleSheet(ok ? QStringLiteral("color:#059669;")
                                : QStringLiteral("color:#dc2626; font-weight:600;"));
    m_dbBanner->setVisible(!ok);
    if (!ok)
        m_dbBanner->setText(QStringLiteral("⚠ 数据库不可用：%1　登录与增删改查功能已禁用，"
                                           "可通过工具栏「连接设置 / 重试连接」恢复。").arg(detail));
    m_loginPage->setDatabaseAvailable(ok, detail);
    m_patientPage->setDatabaseAvailable(ok);
}

void MainWindow::onRetryConnection() { connectDatabase(m_cfg, true); }

void MainWindow::onOpenDbSettings()
{
    DbSettingsDialog dlg(m_cfg, this);
    if (dlg.exec() == QDialog::Accepted)
        connectDatabase(dlg.config(), true);
}

void MainWindow::onLoginRequested(const QString &user, const QString &pwd)
{
    if (!m_dbReady) {
        m_loginPage->showMessage(QStringLiteral("数据库未连接，无法校验身份，请先修复连接。"), true);
        return;
    }
    const LoginResult r = Repository::login(user, pwd);
    if (!r.ok) {
        m_loginPage->showMessage(r.message, true);   // 区分「用户名不存在」与「密码错误」
        showStatus(r.message);
        m_loginPage->clearPassword();
        return;
    }
    applyLoginResult(r);
    m_loginPage->showMessage(QString(), false);
    m_historyPage->refresh();
    gotoPage(PageId::Welcome);
    showStatus(r.message);
}

void MainWindow::applyLoginResult(const LoginResult &result)
{
    m_userId = result.userId;
    m_userName = result.fullName;
    m_userLabel->setText(QStringLiteral("当前用户：%1").arg(result.fullName));
    m_welcomePage->setUserInfo(result.fullName, result.userId);
    m_patientPage->setOperatorId(result.userId);
    m_doctorPage->setOperatorId(result.userId);
    m_deptPage->setOperatorId(result.userId);
    refreshAllPages();
}

void MainWindow::onRegisterRequested()
{
    if (!m_dbReady) {
        QMessageBox::warning(this, QStringLiteral("无法注册"), QStringLiteral("数据库未连接。"));
        return;
    }
    RegisterDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted) return;
    const OpResult r = Repository::registerUser(dlg.username(), dlg.fullName(), dlg.password());
    if (!r.ok) {
        QMessageBox::warning(this, QStringLiteral("注册失败"), r.message);
        m_loginPage->showMessage(r.message, true);
        return;
    }
    QMessageBox::information(this, QStringLiteral("注册成功"), r.message);
    m_loginPage->showMessage(r.message, false);
    m_historyPage->refresh();
    showStatus(r.message);
}

void MainWindow::onAddPatient()
{
    PatientRecord p;
    p.id = Repository::nextPatientId();
    p.sex = 1;
    p.dob = QStringLiteral("2000-01-01");
    m_editPage->loadRecord(p, true);
    gotoPage(PageId::PatientEdit);
    showStatus(QStringLiteral("新增患者：系统建议编号 %1，请填写必填项。").arg(p.id));
}

void MainWindow::onEditPatient(const QString &id)
{
    const PatientRecord p = Repository::getPatient(id);
    if (p.id.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("记录不存在"),
                             QStringLiteral("患者 %1 不存在，可能已被其他操作删除，请刷新列表。").arg(id));
        refreshAllPages();
        return;
    }
    m_editPage->loadRecord(p, false);
    gotoPage(PageId::PatientEdit);
    showStatus(QStringLiteral("正在编辑患者 %1 %2。").arg(p.id, p.name));
}

void MainWindow::onSavePatient(const PatientRecord &record, bool creating)
{
    const OpResult r = Repository::savePatient(record, creating, m_userId);
    if (!r.ok) {
        m_editPage->showResult(r.message, false);   // 保留在编辑页，允许用户修正
        showStatus(r.message);
        return;
    }
    m_patientPage->refresh();                       // 修改后 TableView 正确刷新
    m_historyPage->refresh();
    showStatus(r.message + QStringLiteral(" 列表已刷新。"));
    gotoPage(PageId::Patient);
}

void MainWindow::onCancelEdit()
{
    gotoPage(PageId::Patient);
    showStatus(QStringLiteral("已取消编辑，数据未发生变化。"));
}

void MainWindow::onShowGenericQuery() { gotoPage(PageId::GenericQuery); }

void MainWindow::onLogout()
{
    m_userId.clear();
    m_userName.clear();
    m_userLabel->setText(QStringLiteral("未登录"));
    m_welcomePage->setUserInfo(QStringLiteral("—"), QStringLiteral("—"));
    m_navHistory.clear();
    gotoPage(PageId::Login, false);
    m_loginPage->clearPassword();
    showStatus(QStringLiteral("已退出登录。"));
}

void MainWindow::onAbout()
{
    QMessageBox::about(this, QStringLiteral("关于本程序"),
        QStringLiteral("<h3>%1</h3>"
                       "<p>Qt 应用程序开发　实验三：QtSQL 数据库模块与 View-Model 结构的使用</p>"
                       "<p>开发者：<b>%2</b>　学号：<b>%3</b>　班级：%4</p>"
                       "<p>技术要点：QStackedWidget 界面切换、QSqlDatabase 单例连接、"
                       "QSqlTableModel / QAbstractTableModel、QTableView 自定义代理、"
                       "QSqlQuery 参数化通用查询、代码化工具栏、操作日志与外键约束。</p>"
                       "<p>Qt %5</p>")
        .arg(AppInfo::appTitle(), AppInfo::developerName(), AppInfo::studentId(),
             AppInfo::className(), QT_VERSION_STR));
}

void MainWindow::gotoPage(PageId page, bool recordHistory)
{
    const int target = pageIndex(page);
    if (target < 0 || target >= m_stack->count()) return;
    const int current = m_stack->currentIndex();
    if (recordHistory && current != target)
        m_navHistory.append(current);
    if (recordHistory && m_navHistory.size() > 32)
        m_navHistory.removeFirst();
    m_stack->setCurrentIndex(target);
    m_titleLabel->setText(pageTitle(page));
    m_backAction->setEnabled(!m_navHistory.isEmpty());
    if (page == PageId::Patient) m_patientPage->refresh();
    if (page == PageId::History) m_historyPage->refresh();
    if (page == PageId::Doctor) m_doctorPage->refresh();
    if (page == PageId::Department) m_deptPage->refresh();
}

void MainWindow::back()
{
    if (m_navHistory.isEmpty()) return;
    const int prev = m_navHistory.takeLast();
    m_stack->setCurrentIndex(prev);
    m_titleLabel->setText(pageTitle(static_cast<PageId>(prev)));
    m_backAction->setEnabled(!m_navHistory.isEmpty());
    if (prev == pageIndex(PageId::Patient)) m_patientPage->refresh();
}

QWidget *MainWindow::pageWidget(PageId page) const
{
    const int i = pageIndex(page);
    return (i >= 0 && i < m_stack->count()) ? m_stack->widget(i) : nullptr;
}

void MainWindow::showStatus(const QString &text, int timeoutMs)
{
    statusBar()->showMessage(text, timeoutMs);
}

void MainWindow::refreshAllPages()
{
    if (!m_dbReady) return;
    m_patientPage->refresh();
    m_doctorPage->refresh();
    m_deptPage->refresh();
    m_historyPage->refresh();
}
