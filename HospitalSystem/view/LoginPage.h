// ============================================================
// LoginPage.h —— 登录页
// ============================================================
#pragma once
#include <QWidget>

class QLineEdit;
class QLabel;
class QPushButton;

class LoginPage : public QWidget
{
    Q_OBJECT
public:
    explicit LoginPage(QWidget *parent = nullptr);

    void showMessage(const QString &text, bool isError);
    void setDatabaseAvailable(bool ok, const QString &detail = {});
    void clearPassword();
    QString username() const;
    QString password() const;

signals:
    void loginRequested(const QString &username, const QString &password);
    void registerRequested();
    void openDbSettingsRequested();

private:
    QLineEdit  *m_userEdit = nullptr;
    QLineEdit  *m_pwdEdit  = nullptr;
    QLabel     *m_msgLabel = nullptr;
    QLabel     *m_dbBanner = nullptr;
    QPushButton *m_loginButton = nullptr;
    QPushButton *m_registerButton = nullptr;
};
