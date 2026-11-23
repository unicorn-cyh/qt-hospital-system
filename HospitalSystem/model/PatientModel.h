// ============================================================
// PatientModel.h
// View/Model 结构中的 Model：
//  PatientTableModel  —— 继承 QSqlTableModel，承载主表格的可编辑数据
//  GenericQueryModel  —— 包装 QSqlQuery 通用查询的结果集
// ============================================================
#pragma once

#include <QSqlTableModel>
#include <QAbstractTableModel>
#include <QStringList>
#include <QList>
#include <QVariantList>

#include "Repository.h"

class PatientTableModel : public QSqlTableModel
{
    Q_OBJECT
public:
    explicit PatientTableModel(QObject *parent = nullptr, const QSqlDatabase &db = QSqlDatabase());

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

    static QStringList chineseHeaders();
    static int columnOf(const QString &fieldName);

    // 依据 QSqlQuery 查询结果设置过滤条件（ID IN (...)），保持表格可编辑
    void applyIdFilter(const QStringList &ids);
    void clearFilter();
    QString currentFilter() const { return m_filterDesc; }
    void setFilterDescription(const QString &s) { m_filterDesc = s; }

private:
    QString m_filterDesc;
};

class GenericQueryModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    explicit GenericQueryModel(QObject *parent = nullptr);
    void setResult(const QueryResult &result);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

private:
    QStringList         m_columns;
    QList<QVariantList> m_rows;
};
