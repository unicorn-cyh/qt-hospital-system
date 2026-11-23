// ============================================================
// PatientPage.h —— 患者信息管理（QTableView + QSqlTableModel + 自定义代理）
// ============================================================
#pragma once
#include <QWidget>
#include <QStringList>
#include "Repository.h"

class QTableView;
class QLineEdit;
class QComboBox;
class QLabel;
class QPushButton;
class PatientTableModel;

class PatientPage : public QWidget
{
    Q_OBJECT
public:
    explicit PatientPage(QWidget *parent = nullptr);

    void refresh();                                   // 重新 select，刷新视图
    void setOperatorId(const QString &id) { m_operatorId = id; }
    void setDatabaseAvailable(bool ok);
    QString selectedPatientId() const;
    void doSearch(const QString &field, const QString &keyword); // 供自动验证调用
    int  visibleRowCount() const;
    void requestDeleteSelected();     // 供自动验证走完整 UI 删除确认流程
    void requestSaveTableEdits();
    void rebindModel();               // 数据库重连后重建 Model，避免使用失效连接
    // 以下 4 个方法供 --selftest 自动化验证直接驱动界面，正常运行时不使用
    QString cellText(int row, int col) const;
    void    setCellForTest(int row, int col, const QVariant &value);
    void    selectRowForTest(int row);
    int     rowOfIdForTest(const QString &id) const;

signals:
    void addRequested();
    void editRequested(const QString &id);
    void genericQueryRequested();
    void statusMessage(const QString &text);
    void dataChanged();

private slots:
    void onSearch();
    void onReset();
    void onAdd();
    void onEdit();
    void onDelete();
    void onSaveTableEdits();
    void onRefresh();

private:
    void updateCountLabel();
    bool validatePendingEdits(QString *error);

    QTableView        *m_table = nullptr;
    PatientTableModel *m_model = nullptr;
    QComboBox         *m_fieldBox = nullptr;
    QLineEdit         *m_keyword  = nullptr;
    QLabel            *m_countLabel = nullptr;
    QLabel            *m_emptyHint  = nullptr;
    QPushButton       *m_deleteButton = nullptr;
    QPushButton       *m_editButton   = nullptr;
    QPushButton       *m_addButton    = nullptr;
    QPushButton       *m_saveButton   = nullptr;
    QString            m_operatorId;
    QStringList        m_lastHitIds;
};
