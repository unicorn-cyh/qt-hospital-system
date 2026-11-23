// ============================================================
// Delegates.cpp
// ============================================================
#include "Delegates.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QRegularExpressionValidator>
#include <QAbstractItemModel>

// ---- 性别下拉代理（模型里存 0/1/2，界面显示 未知/男/女）----
QWidget *SexDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                   const QModelIndex &) const
{
    QComboBox *box = new QComboBox(parent);
    box->addItem(QStringLiteral("未知"), 0);
    box->addItem(QStringLiteral("男"),   1);
    box->addItem(QStringLiteral("女"),   2);
    return box;
}

void SexDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QComboBox *box = qobject_cast<QComboBox *>(editor);
    if (!box) return;
    const int v = index.model()->data(index, Qt::EditRole).toInt();
    const int i = box->findData(v);
    box->setCurrentIndex(i < 0 ? 0 : i);
}

void SexDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                               const QModelIndex &index) const
{
    QComboBox *box = qobject_cast<QComboBox *>(editor);
    if (box) model->setData(index, box->currentData().toInt(), Qt::EditRole);
}

void SexDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                                       const QModelIndex &) const
{
    editor->setGeometry(option.rect);
}

// ---- 日期代理 ----
QWidget *DateDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                    const QModelIndex &) const
{
    QDateEdit *e = new QDateEdit(parent);
    e->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    e->setCalendarPopup(true);
    e->setDateRange(QDate(1900, 1, 1), QDate::currentDate());
    return e;
}

void DateDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QDateEdit *e = qobject_cast<QDateEdit *>(editor);
    if (!e) return;
    const QDate d = QDate::fromString(index.model()->data(index, Qt::EditRole).toString(), Qt::ISODate);
    e->setDate(d.isValid() ? d : QDate::currentDate());
}

void DateDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                const QModelIndex &index) const
{
    QDateEdit *e = qobject_cast<QDateEdit *>(editor);
    if (e) model->setData(index, e->date().toString(Qt::ISODate), Qt::EditRole);
}

void DateDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                                        const QModelIndex &) const
{
    editor->setGeometry(option.rect);
}

// ---- 数值代理 ----
NumberDelegate::NumberDelegate(double min, double max, int decimals,
                               const QString &suffix, QObject *parent)
    : QStyledItemDelegate(parent), m_min(min), m_max(max),
      m_decimals(decimals), m_suffix(suffix) {}

QWidget *NumberDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                      const QModelIndex &) const
{
    QDoubleSpinBox *s = new QDoubleSpinBox(parent);
    s->setRange(m_min, m_max);
    s->setDecimals(m_decimals);
    s->setSuffix(m_suffix);
    s->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    return s;
}

void NumberDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QDoubleSpinBox *s = qobject_cast<QDoubleSpinBox *>(editor);
    if (s) s->setValue(index.model()->data(index, Qt::EditRole).toDouble());
}

void NumberDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                  const QModelIndex &index) const
{
    QDoubleSpinBox *s = qobject_cast<QDoubleSpinBox *>(editor);
    if (s) model->setData(index, s->value(), Qt::EditRole);
}

void NumberDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                                          const QModelIndex &) const
{
    editor->setGeometry(option.rect);
}

// ---- 带正则校验的文本代理（身份证 / 手机号）----
ValidatedTextDelegate::ValidatedTextDelegate(const QString &pattern, int maxLength,
                                             QObject *parent)
    : QStyledItemDelegate(parent), m_pattern(pattern), m_maxLength(maxLength) {}

QWidget *ValidatedTextDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                             const QModelIndex &) const
{
    QLineEdit *e = new QLineEdit(parent);
    e->setMaxLength(m_maxLength);
    e->setValidator(new QRegularExpressionValidator(QRegularExpression(m_pattern), e));
    return e;
}

void ValidatedTextDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QLineEdit *e = qobject_cast<QLineEdit *>(editor);
    if (e) e->setText(index.model()->data(index, Qt::EditRole).toString());
}

void ValidatedTextDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                         const QModelIndex &index) const
{
    QLineEdit *e = qobject_cast<QLineEdit *>(editor);
    if (e) model->setData(index, e->text(), Qt::EditRole);
}

void ValidatedTextDelegate::updateEditorGeometry(QWidget *editor,
                                                 const QStyleOptionViewItem &option,
                                                 const QModelIndex &) const
{
    editor->setGeometry(option.rect);
}
