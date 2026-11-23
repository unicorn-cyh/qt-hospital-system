// ============================================================
// PatientEditPage.cpp —— 新增 / 修改患者信息表单页
// ============================================================
#include "PatientEditPage.h"
#include "PageIds.h"
#include "Repository.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QFrame>
#include <QStyle>
#include <QDate>

PatientEditPage::PatientEditPage(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("editPage"));
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(40, 24, 40, 20);
    outer->addStretch(1);

    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("formCard"));
    card->setFixedWidth(620);
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(34, 26, 34, 24);
    cardLayout->setSpacing(12);

    m_titleLabel = new QLabel(QStringLiteral("编辑患者信息"), card);
    m_titleLabel->setObjectName(QStringLiteral("pageTitle"));
    m_titleLabel->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(m_titleLabel);

    auto *sub = new QLabel(QStringLiteral("带 * 的为必填项；修改保存后将自动刷新患者列表"), card);
    sub->setObjectName(QStringLiteral("pageSubtitle"));
    sub->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(sub);
    cardLayout->addSpacing(6);

    auto *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(12);
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_idEdit = new QLineEdit(card);
    m_idEdit->setObjectName(QStringLiteral("fieldInput"));
    m_idEdit->setMaxLength(32);
    m_nameEdit = new QLineEdit(card);
    m_nameEdit->setObjectName(QStringLiteral("fieldInput"));
    m_nameEdit->setMaxLength(40);
    m_nameEdit->setPlaceholderText(QStringLiteral("必填"));
    m_cardEdit = new QLineEdit(card);
    m_cardEdit->setObjectName(QStringLiteral("fieldInput"));
    m_cardEdit->setMaxLength(18);
    m_cardEdit->setPlaceholderText(QStringLiteral("18 位身份证号，可留空"));

    m_sexBox = new QComboBox(card);
    m_sexBox->addItem(QStringLiteral("未知"), 0);
    m_sexBox->addItem(QStringLiteral("男"),   1);
    m_sexBox->addItem(QStringLiteral("女"),   2);

    m_dobEdit = new QDateEdit(card);
    m_dobEdit->setDisplayFormat(QStringLiteral("yyyy/MM/dd"));
    m_dobEdit->setCalendarPopup(true);
    m_dobEdit->setDateRange(QDate(1900, 1, 1), QDate::currentDate());
    m_dobEdit->setDate(QDate(2000, 1, 1));

    m_heightSpin = new QDoubleSpinBox(card);
    m_heightSpin->setRange(0, 300);
    m_heightSpin->setDecimals(1);
    m_heightSpin->setSuffix(QStringLiteral(" cm"));
    m_weightSpin = new QDoubleSpinBox(card);
    m_weightSpin->setRange(0, 500);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));

    m_mobileEdit = new QLineEdit(card);
    m_mobileEdit->setObjectName(QStringLiteral("fieldInput"));
    m_mobileEdit->setMaxLength(11);
    m_mobileEdit->setPlaceholderText(QStringLiteral("11 位手机号，可留空"));

    m_ageLabel = new QLabel(QStringLiteral("由出生日期自动计算"), card);
    m_ageLabel->setObjectName(QStringLiteral("hintLabel"));

    form->addRow(QStringLiteral("ID *："),      m_idEdit);
    form->addRow(QStringLiteral("姓名 *："),    m_nameEdit);
    form->addRow(QStringLiteral("身份证："),    m_cardEdit);
    form->addRow(QStringLiteral("性别："),      m_sexBox);
    form->addRow(QStringLiteral("出生日期："),  m_dobEdit);
    form->addRow(QStringLiteral("身高："),      m_heightSpin);
    form->addRow(QStringLiteral("体重："),      m_weightSpin);
    form->addRow(QStringLiteral("手机号："),    m_mobileEdit);
    form->addRow(QStringLiteral("年龄："),      m_ageLabel);
    cardLayout->addLayout(form);

    m_msgLabel = new QLabel(card);
    m_msgLabel->setObjectName(QStringLiteral("loginMessage"));
    m_msgLabel->setWordWrap(true);
    m_msgLabel->setMinimumHeight(18);
    cardLayout->addWidget(m_msgLabel);

    auto *btnRow = new QHBoxLayout();
    btnRow->addStretch(1);
    auto *cancelBtn = new QPushButton(QStringLiteral("取 消"), card);
    cancelBtn->setObjectName(QStringLiteral("secondaryButton"));
    auto *saveBtn = new QPushButton(QStringLiteral("保 存"), card);
    saveBtn->setObjectName(QStringLiteral("primaryButton"));
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(saveBtn);
    cardLayout->addLayout(btnRow);

    outer->addWidget(card, 0, Qt::AlignHCenter);
    auto *footer = new QLabel(AppInfo::signature(), this);
    footer->setObjectName(QStringLiteral("footerLabel"));
    footer->setAlignment(Qt::AlignCenter);
    outer->addWidget(footer);
    outer->addStretch(2);

    connect(m_dobEdit, &QDateEdit::dateChanged, this, &PatientEditPage::onBirthDateChanged);
    connect(saveBtn, &QPushButton::clicked, this, &PatientEditPage::onSave);
    connect(cancelBtn, &QPushButton::clicked, this, &PatientEditPage::cancelRequested);
}

void PatientEditPage::onBirthDateChanged(const QDate &date)
{
    const int age = date.isValid() ? date.daysTo(QDate::currentDate()) / 365 : 0;
    m_ageLabel->setText(QStringLiteral("%1 岁（由出生日期自动计算）").arg(age));
}

void PatientEditPage::loadRecord(const PatientRecord &record, bool creating)
{
    m_creating = creating;
    m_titleLabel->setText(creating ? QStringLiteral("新增患者信息")
                                   : QStringLiteral("编辑患者信息"));
    m_msgLabel->clear();
    m_idEdit->setText(record.id);
    m_idEdit->setReadOnly(!creating);
    m_nameEdit->setText(record.name);
    m_cardEdit->setText(record.idCard);
    const int sexIdx = m_sexBox->findData(record.sex);
    m_sexBox->setCurrentIndex(sexIdx < 0 ? 0 : sexIdx);
    const QDate d = QDate::fromString(record.dob, Qt::ISODate);
    m_dobEdit->setDate(d.isValid() ? d : QDate(2000, 1, 1));
    m_heightSpin->setValue(record.height);
    m_weightSpin->setValue(record.weight);
    m_mobileEdit->setText(record.mobile);
    onBirthDateChanged(m_dobEdit->date());
    m_nameEdit->setFocus();
}

PatientRecord PatientEditPage::collect() const
{
    PatientRecord p;
    p.id     = m_idEdit->text().trimmed();
    p.name   = m_nameEdit->text().trimmed();
    p.idCard = m_cardEdit->text().trimmed();
    p.sex    = m_sexBox->currentData().toInt();
    p.dob    = m_dobEdit->date().toString(Qt::ISODate);
    p.height = m_heightSpin->value();
    p.weight = m_weightSpin->value();
    p.mobile = m_mobileEdit->text().trimmed();
    p.age    = m_dobEdit->date().daysTo(QDate::currentDate()) / 365;
    return p;
}

void PatientEditPage::onSave()
{
    m_msgLabel->clear();
    emit saveRequested(collect(), m_creating);
}

void PatientEditPage::showResult(const QString &text, bool ok)
{
    m_msgLabel->setText(text);
    m_msgLabel->setProperty("error", !ok);
    m_msgLabel->style()->unpolish(m_msgLabel);
    m_msgLabel->style()->polish(m_msgLabel);
}
