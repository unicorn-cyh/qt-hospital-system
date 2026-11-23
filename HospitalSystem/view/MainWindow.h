// ============================================================
// MainWindow.h —— Controller：QStackedWidget 页面切换 + 代码化工具栏
// ============================================================
#pragma once
#include <QMainWindow>
#include <QVector>
#include "PageIds.h"
#include "DatabaseManager.h"
#include "Repository.h"

class QStackedWidget;
class QToolBar;
class QLabel;
class QAction;
class LoginPage;
class WelcomePage;
class PatientPage;
class PatientEditPage;
class DoctorPage;
class DepartmentPage;
class HistoryPage;
class GenericQueryPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

    // 连接/重连数据库；interactive=true 时失败会弹出明确提示
    bool connectDatabase(const DbConfig &cfg, bool interactive = true);
    void gotoPage(PageId page, bool recordHistory = true);
    void back();
    QWidget *pageWidget(PageId page) const;

    void showStatus(const QString &text, int timeoutMs = 5000);
    void applyLoginResult(const LoginResult &result);
    QString currentUserId() const { return m_userId; }
    QString currentUserName() const { return m_userName; }
    bool    databaseReady() const { return m_dbReady; }
    DbConfig dbConfig() const { return m_cfg; }
    void refreshAllPages();
    void setSelfTestMode(bool on) { m_selfTest = on; }

public slots:
    void onRetryConnection();
    void onOpenDbSettings();
    void onLogout();

private slots:
    void onLoginRequested(const QString &user, const QString &pwd);
    void onRegisterRequested();
    void onAddPatient();
    void onEditPatient(const QString &id);
    void onSavePatient(const PatientRecord &record, bool creating);
    void onCancelEdit();
    void onShowGenericQuery();
    void onAbout();

private:
    void buildUi();
    void buildToolBar();
    void wireSignals();
    void applyStyleSheet();
    void setDatabaseState(bool ok, const QString &detail);

    QStackedWidget *m_stack = nullptr;
    QToolBar       *m_toolBar = nullptr;
    QAction        *m_backAction = nullptr;
    QLabel         *m_titleLabel = nullptr;
    QLabel         *m_userLabel = nullptr;
    QLabel         *m_dbLabel = nullptr;
    QLabel         *m_signatureLabel = nullptr;
    QLabel         *m_dbBanner = nullptr;

    LoginPage         *m_loginPage = nullptr;
    WelcomePage       *m_welcomePage = nullptr;
    PatientPage       *m_patientPage = nullptr;
    PatientEditPage   *m_editPage = nullptr;
    DoctorPage        *m_doctorPage = nullptr;
    DepartmentPage    *m_deptPage = nullptr;
    HistoryPage       *m_historyPage = nullptr;
    GenericQueryPage  *m_queryPage = nullptr;

    QVector<int> m_navHistory;
    DbConfig     m_cfg;
    QString      m_userId, m_userName;
    bool         m_dbReady = false;
    bool         m_selfTest = false;
};
