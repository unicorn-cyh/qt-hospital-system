// ============================================================
// PatientModel.cpp
// ============================================================
#include "PatientModel.h"
#include "DatabaseManager.h"

#include <QSqlDatabase>
#include <QSqlField>
#include <QSqlRecord>
#include <QColor>

namespace {
const char *const kFields[] = {
    "ID", "ID_CARD", "NAME", "SEX", "DOB",
    "HEIGHT", "WEIGHT", "MOBILEPHONE", "AGE", "CREATEDTIMESTAMP"
};
const int kFieldCount = 10;
}

QStringList PatientTableModel::chineseHeaders()
{
    return {
        QStringLiteral("患者编号"), QStringLiteral("身份证号"), QStringLiteral("姓名"),
        QStringLiteral("性别"),     QStringLiteral("出生日期"), QStringLiteral("身高(cm)"),
        QStringLiteral("体重(kg)"), QStringLiteral("手机号"),   QStringLiteral("年龄"),
        QStringLiteral("创建时间")
    };
}

PatientTableModel::PatientTableModel(QObject *parent, const QSqlDatabase &db)
    : QSqlTableModel(parent, db.isValid() ? db : QSqlDatabase::database(
                         DatabaseManager::instance().config().connectionName, false))
{
    setTable(QStringLiteral("Patient"));
    setEditStrategy(QSqlTableModel::OnManualSubmit);   // 手动提交，便于「取消/保存」闭环
    setSort(0, Qt::AscendingOrder);
}

int PatientTableModel::columnOf(const QString &fieldName)
{
    for (int i = 0; i < kFieldCount; ++i)
        if (QLatin1String(kFields[i]) == fieldName) return i;
    return -1;
}

QVariant PatientTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) return QSqlTableModel::data(index, role);

    // 性别列：显示中文，编辑时仍交给 Delegate 读取原始整数
    if (role == Qt::DisplayRole && index.column() == columnOf(QStringLiteral("SEX"))) {
        const int v = QSqlTableModel::data(index, Qt::EditRole).toInt();
        return v == 1 ? QStringLiteral("男")
             : v == 2 ? QStringLiteral("女")
                      : QStringLiteral("未知");
    }
    if (role == Qt::TextAlignmentRole)
        return QVariant(Qt::AlignVCenter | Qt::AlignLeft);
    if (role == Qt::BackgroundRole && index.column() == columnOf(QStringLiteral("ID")))
        return QColor(QStringLiteral("#f2f5fa"));
    return QSqlTableModel::data(index, role);
}

QVariant PatientTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        const QStringList h = chineseHeaders();
        if (section >= 0 && section < h.size()) return h.at(section);
    }
    return QSqlTableModel::headerData(section, orientation, role);
}

Qt::ItemFlags PatientTableModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags f = QSqlTableModel::flags(index);
    // 主键与创建时间由系统维护，禁止在表格中直接修改
    if (index.column() == columnOf(QStringLiteral("ID")) ||
        index.column() == columnOf(QStringLiteral("CREATEDTIMESTAMP")) ||
        index.column() == columnOf(QStringLiteral("AGE")))
        f &= ~Qt::ItemIsEditable;
    return f;
}

void PatientTableModel::applyIdFilter(const QStringList &ids)
{
    if (ids.isEmpty()) {
        setFilter(QStringLiteral("0 = 1"));       // 查询无结果时的合理空状态
        m_filterDesc = QStringLiteral("查询无结果");
    } else {
        QStringList quoted;
        for (const QString &id : ids)
            quoted << QStringLiteral("'%1'").arg(QString(id).replace(QLatin1Char('\''), QLatin1String("''")));
        setFilter(QStringLiteral("ID IN (%1)").arg(quoted.join(QLatin1String(", "))));
        m_filterDesc = QStringLiteral("命中 %1 条").arg(ids.size());
    }
    select();
}

void PatientTableModel::clearFilter()
{
    setFilter(QString());
    m_filterDesc.clear();
    select();
}

// ------------------------------------------------------------
GenericQueryModel::GenericQueryModel(QObject *parent) : QAbstractTableModel(parent) {}

void GenericQueryModel::setResult(const QueryResult &result)
{
    beginResetModel();
    m_columns = result.columns;
    m_rows = result.rows;
    endResetModel();
}

int GenericQueryModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

int GenericQueryModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_columns.size();
}

QVariant GenericQueryModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size() || index.column() >= m_columns.size())
        return {};
    if (role == Qt::DisplayRole || role == Qt::EditRole)
        return m_rows.at(index.row()).value(index.column());
    if (role == Qt::TextAlignmentRole)
        return QVariant(Qt::AlignVCenter | Qt::AlignLeft);
    if (role == Qt::BackgroundRole && index.row() % 2 == 1)
        return QColor(QStringLiteral("#fafbfd"));
    return {};
}

QVariant GenericQueryModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole) return {};
    if (orientation == Qt::Horizontal)
        return section >= 0 && section < m_columns.size() ? QVariant(m_columns.at(section)) : QVariant();
    return QString::number(section + 1);
}
