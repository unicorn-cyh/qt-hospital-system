// ============================================================
// ManagePages.h —— 选做功能页面与注册/通用查询对话框
//   DoctorPage / DepartmentPage / HistoryPage / GenericQueryPage
//   RegisterDialog / DoctorEditDialog / TextInputDialog
// ============================================================
#pragma once
#include <QWidget>
#include <QDialog>
#include <QStringList>
#include "Repository.h"
#include "PatientModel.h"

class QTableView;
class QLineEdit;
class QPushButton;
class QLabel;
class QComboBox;
class QPlainTextEdit;
class QStandardItemModel;
class QDialogButtonBox;

// ---- 医生管理 -------------------------------------------------
class DoctorPage : public QWidget
{
    Q_OBJECT
public:
    explicit DoctorPage(QWidget *parent = nullptr);
    void refresh();
    void setOperatorId(const QString &id) { m_operatorId = id; }
signals:
    void statusMessage(const QString &text);
private slots:
    void onAdd();
    void onEdit();
    void onDelete();
private:
    QTableView         *m_table = nullptr;
    QStandardItemModel *m_model = nullptr;
    QLabel             *m_count = nullptr;
    QString             m_operatorId;
};

// ---- 科室管理 -------------------------------------------------
class DepartmentPage : public QWidget
{
    Q_OBJECT
public:
    explicit DepartmentPage(QWidget *parent = nullptr);
    void refresh();
    void setOperatorId(const QString &id) { m_operatorId = id; }
signals:
    void statusMessage(const QString &text);
private slots:
    void onAdd();
    void onEdit();
    void onDelete();
private:
    QTableView         *m_table = nullptr;
    QStandardItemModel *m_model = nullptr;
    QLabel             *m_count = nullptr;
    QString             m_operatorId;
};

// ---- 操作记录 -------------------------------------------------
class HistoryPage : public QWidget
{
    Q_OBJECT
public:
    explicit HistoryPage(QWidget *parent = nullptr);
    void refresh();
    void doSearch(const QString &keyword);
signals:
    void statusMessage(const QString &text);
private:
    QTableView         *m_table = nullptr;
    QStandardItemModel *m_model = nullptr;
    QLineEdit          *m_keyword = nullptr;
    QLabel             *m_count = nullptr;
};

// ---- 通用查询（QSqlQuery 参数化 + 只读白名单）------------------
class GenericQueryPage : public QWidget
{
    Q_OBJECT
public:
    explicit GenericQueryPage(QWidget *parent = nullptr);
    void setSqlAndRun(const QString &sql);
signals:
    void statusMessage(const QString &text);
private slots:
    void onRun();
    void onPreset(int index);
private:
    QPlainTextEdit     *m_editor = nullptr;
    QComboBox          *m_preset = nullptr;
    QTableView         *m_table = nullptr;
    GenericQueryModel  *m_model = nullptr;
    QLabel             *m_result = nullptr;
};

// ---- 注册对话框 -----------------------------------------------
class RegisterDialog : public QDialog
{
    Q_OBJECT
public:
    explicit RegisterDialog(QWidget *parent = nullptr);
    QString username() const;
    QString fullName() const;
    QString password() const;
private:
    QLineEdit *m_user = nullptr, *m_name = nullptr, *m_pwd = nullptr, *m_pwd2 = nullptr;
};

// ---- 医生信息编辑对话框 ---------------------------------------
class DoctorEditDialog : public QDialog
{
    Q_OBJECT
public:
    DoctorEditDialog(const DoctorRecord &record, bool creating, QWidget *parent = nullptr);
    DoctorRecord record() const;
private:
    QLineEdit *m_id = nullptr, *m_no = nullptr, *m_name = nullptr;
    QComboBox *m_dept = nullptr;
};

// ---- 单行文本输入对话框 ---------------------------------------
class TextInputDialog : public QDialog
{
    Q_OBJECT
public:
    TextInputDialog(const QString &title, const QString &label,
                    const QString &text, QWidget *parent = nullptr);
    QString text() const;
private:
    QLineEdit *m_edit = nullptr;
};
