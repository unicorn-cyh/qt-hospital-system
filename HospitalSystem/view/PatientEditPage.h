// ============================================================
// PatientEditPage.h —— 编辑患者信息（QStackedWidget 中的独立页面）
// ============================================================
#pragma once
#include <QWidget>
#include <QDate>
#include "Repository.h"

class QLineEdit;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;

class PatientEditPage : public QWidget
{
    Q_OBJECT
public:
    explicit PatientEditPage(QWidget *parent = nullptr);

    void loadRecord(const PatientRecord &record, bool creating);
    void showResult(const QString &text, bool ok);
    bool isCreating() const { return m_creating; }
    PatientRecord collect() const;

signals:
    void saveRequested(const PatientRecord &record, bool creating);
    void cancelRequested();

private slots:
    void onSave();
    void onBirthDateChanged(const QDate &date);

private:
    QLineEdit       *m_idEdit      = nullptr;
    QLineEdit       *m_nameEdit    = nullptr;
    QLineEdit       *m_cardEdit    = nullptr;
    QComboBox       *m_sexBox      = nullptr;
    QDateEdit       *m_dobEdit     = nullptr;
    QDoubleSpinBox  *m_heightSpin  = nullptr;
    QDoubleSpinBox  *m_weightSpin  = nullptr;
    QLineEdit       *m_mobileEdit  = nullptr;
    QLabel          *m_ageLabel    = nullptr;
    QLabel          *m_titleLabel  = nullptr;
    QLabel          *m_msgLabel    = nullptr;
    bool             m_creating    = true;
};
