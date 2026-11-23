// ============================================================
// PatientPage.cpp —— 患者信息管理主界面
// ============================================================
#include "PatientPage.h"
#include "PatientModel.h"
#include "Delegates.h"
#include "DatabaseManager.h"
#include "PageIds.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableView>
#include <QHeaderView>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <QFrame>
#include <QDate>
#include <QSqlError>
#include <QVector>

PatientPage::PatientPage(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("patientPage"));
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(22, 18, 22, 14);
    root->setSpacing(12);

    // ---- 查询行：QSqlQuery 参数化通用查询 ----
    auto *searchRow = new QHBoxLayout();
    searchRow->setSpacing(8);
    auto *fieldLabel = new QLabel(QStringLiteral("查询字段"), this);
    m_fieldBox = new QComboBox(this);
    m_fieldBox->addItems({QStringLiteral("全部"), QStringLiteral("编号"),
                          QStringLiteral("姓名"), QStringLiteral("身份证"),
                          QStringLiteral("手机号")});
    m_fieldBox->setFixedWidth(110);
    m_keyword = new QLineEdit(this);
    m_keyword->setObjectName(QStringLiteral("fieldInput"));
    m_keyword->setPlaceholderText(QStringLiteral("输入关键字，支持模糊匹配；留空并点「查找」显示全部"));
    m_keyword->setClearButtonEnabled(true);
    auto *searchBtn = new QPushButton(QStringLiteral("查 找"), this);
    searchBtn->setObjectName(QStringLiteral("primaryButton"));
    auto *resetBtn = new QPushButton(QStringLiteral("清 空"), this);
    resetBtn->setObjectName(QStringLiteral("secondaryButton"));
    auto *queryBtn = new QPushButton(QStringLiteral("通用查询 SQL"), this);
    queryBtn->setObjectName(QStringLiteral("secondaryButton"));
    searchRow->addWidget(fieldLabel);
    searchRow->addWidget(m_fieldBox);
    searchRow->addWidget(m_keyword, 1);
    searchRow->addWidget(searchBtn);
    searchRow->addWidget(resetBtn);
    searchRow->addWidget(queryBtn);
    root->addLayout(searchRow);

    // ---- 操作行：全部采用代码化方式添加控件 ----
    auto *actionRow = new QHBoxLayout();
    actionRow->setSpacing(8);
    m_addButton = new QPushButton(QStringLiteral("＋ 添加"), this);
    m_editButton = new QPushButton(QStringLiteral("✎ 修改"), this);
    m_deleteButton = new QPushButton(QStringLiteral("－ 删除"), this);
    m_saveButton = new QPushButton(QStringLiteral("保存表格修改"), this);
    auto *refreshBtn = new QPushButton(QStringLiteral("刷新"), this);
    for (QPushButton *b : {m_addButton, m_editButton, m_deleteButton, m_saveButton, refreshBtn})
        b->setObjectName(QStringLiteral("secondaryButton"));
    m_saveButton->setObjectName(QStringLiteral("primaryButton"));
    actionRow->addWidget(m_addButton);
    actionRow->addWidget(m_editButton);
    actionRow->addWidget(m_deleteButton);
    actionRow->addWidget(m_saveButton);
    actionRow->addWidget(refreshBtn);
    actionRow->addStretch(1);
    auto *tip = new QLabel(QStringLiteral("提示：双击单元格可直接编辑，编辑后点击「保存表格修改」提交"), this);
    tip->setObjectName(QStringLiteral("hintLabel"));
    actionRow->addWidget(tip);
    root->addLayout(actionRow);

    // ---- 表格 ----
    auto *tableFrame = new QFrame(this);
    tableFrame->setObjectName(QStringLiteral("tableFrame"));
    auto *tableLayout = new QVBoxLayout(tableFrame);
    tableLayout->setContentsMargins(1, 1, 1, 1);

    m_model = new PatientTableModel(this);
    m_table = new QTableView(tableFrame);
    m_table->setObjectName(QStringLiteral("dataTable"));
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->setEditTriggers(QAbstractItemView::DoubleClicked |
                             QAbstractItemView::SelectedClicked |
                             QAbstractItemView::EditKeyPressed);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setColumnWidth(0, 110);
    m_table->setColumnWidth(1, 180);
    m_table->setColumnWidth(2, 95);
    m_table->setColumnWidth(3, 70);
    m_table->setColumnWidth(4, 115);
    m_table->setColumnWidth(5, 95);
    m_table->setColumnWidth(6, 95);
    m_table->setColumnWidth(7, 130);
    m_table->setColumnWidth(8, 65);

    // 自定义代理：不同列使用不同编辑控件
    m_table->setItemDelegateForColumn(0, new ReadOnlyDelegate(m_table));
    m_table->setItemDelegateForColumn(1, new ValidatedTextDelegate(
        QStringLiteral("^([0-9]{17}[0-9Xx])?$"), 18, m_table));
    m_table->setItemDelegateForColumn(2, new ValidatedTextDelegate(
        QStringLiteral("^.{0,40}$"), 40, m_table));
    m_table->setItemDelegateForColumn(3, new SexDelegate(m_table));
    m_table->setItemDelegateForColumn(4, new DateDelegate(m_table));
    m_table->setItemDelegateForColumn(5, new NumberDelegate(0, 300, 1, {}, m_table));
    m_table->setItemDelegateForColumn(6, new NumberDelegate(0, 500, 1, {}, m_table));
    m_table->setItemDelegateForColumn(7, new ValidatedTextDelegate(
        QStringLiteral("^(1[0-9]{10})?$"), 11, m_table));
    m_table->setItemDelegateForColumn(8, new ReadOnlyDelegate(m_table));
    m_table->setItemDelegateForColumn(9, new ReadOnlyDelegate(m_table));

    m_emptyHint = new QLabel(QStringLiteral("未找到匹配的患者记录"), tableFrame);
    m_emptyHint->setObjectName(QStringLiteral("emptyHint"));
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_emptyHint->setVisible(false);

    tableLayout->addWidget(m_table, 1);
    tableLayout->addWidget(m_emptyHint, 1);
    root->addWidget(tableFrame, 1);

    // ---- 状态行 ----
    auto *bottom = new QHBoxLayout();
    m_countLabel = new QLabel(this);
    m_countLabel->setObjectName(QStringLiteral("countLabel"));
    bottom->addWidget(m_countLabel);
    bottom->addStretch(1);
    auto *sig = new QLabel(AppInfo::signature(), this);
    sig->setObjectName(QStringLiteral("hintLabel"));
    bottom->addWidget(sig);
    root->addLayout(bottom);

    connect(searchBtn, &QPushButton::clicked, this, &PatientPage::onSearch);
    connect(m_keyword, &QLineEdit::returnPressed, this, &PatientPage::onSearch);
    connect(resetBtn, &QPushButton::clicked, this, &PatientPage::onReset);
    connect(queryBtn, &QPushButton::clicked, this, &PatientPage::genericQueryRequested);
    connect(m_addButton, &QPushButton::clicked, this, &PatientPage::onAdd);
    connect(m_editButton, &QPushButton::clicked, this, &PatientPage::onEdit);
    connect(m_deleteButton, &QPushButton::clicked, this, &PatientPage::onDelete);
    connect(m_saveButton, &QPushButton::clicked, this, &PatientPage::onSaveTableEdits);
    connect(refreshBtn, &QPushButton::clicked, this, &PatientPage::onRefresh);

    if (DatabaseManager::instance().isOpen()) refresh();
}

void PatientPage::rebindModel()
{
    if (!DatabaseManager::instance().isOpen()) return;
    auto *fresh = new PatientTableModel(this);
    m_table->setModel(fresh);
    delete m_model;
    m_model = fresh;
    for (int c = 0; c < 9; ++c)
        m_table->setColumnWidth(c, QVector<int>{110, 180, 95, 70, 115, 95, 95, 130, 65}.at(c));
    m_table->horizontalHeader()->setStretchLastSection(true);
    refresh();
}

void PatientPage::refresh()
{
    if (!m_model) return;
    m_model->clearFilter();
    updateCountLabel();
}

void PatientPage::doSearch(const QString &field, const QString &keyword)
{
    const int idx = m_fieldBox->findText(field);
    if (idx >= 0) m_fieldBox->setCurrentIndex(idx);
    m_keyword->setText(keyword);
    onSearch();
}

void PatientPage::onSearch()
{
    QString err;
    const QStringList ids = Repository::searchPatientIds(m_fieldBox->currentText(),
                                                         m_keyword->text(), &err);
    if (!err.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("查询失败"), err);
        emit statusMessage(err);
        return;
    }
    m_lastHitIds = ids;
    m_model->applyIdFilter(ids);
    m_model->setFilterDescription(QStringLiteral("按「%1」查询「%2」，命中 %3 条")
                                  .arg(m_fieldBox->currentText(), m_keyword->text(),
                                       QString::number(ids.size())));
    Repository::log(m_operatorId,
        QStringLiteral("查询患者：字段=%1 关键字=%2 命中=%3")
            .arg(m_fieldBox->currentText(), m_keyword->text(), QString::number(ids.size())));
    updateCountLabel();
    emit statusMessage(QStringLiteral("查询完成：%1").arg(m_model->currentFilter()));
}

void PatientPage::onReset()
{
    m_keyword->clear();
    m_fieldBox->setCurrentIndex(0);
    m_lastHitIds.clear();
    refresh();
    emit statusMessage(QStringLiteral("已清空查询条件，显示全部患者记录。"));
}

void PatientPage::onAdd()    { emit addRequested(); }
void PatientPage::onRefresh(){ refresh(); emit statusMessage(QStringLiteral("已刷新患者列表。")); }

void PatientPage::onEdit()
{
    const QString id = selectedPatientId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("请选择记录"),
                                 QStringLiteral("请先在表格中选中一条患者记录，再点击「修改」。"));
        return;
    }
    emit editRequested(id);
}

QString PatientPage::selectedPatientId() const
{
    const QModelIndex cur = m_table->currentIndex();
    if (!cur.isValid()) return {};
    return m_model->data(m_model->index(cur.row(), 0), Qt::EditRole).toString();
}

int PatientPage::visibleRowCount() const
{
    return m_model ? m_model->rowCount() : 0;
}

void PatientPage::requestDeleteSelected() { onDelete(); }
void PatientPage::requestSaveTableEdits() { onSaveTableEdits(); }

void PatientPage::onDelete()
{
    const QString id = selectedPatientId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("请选择记录"),
                                 QStringLiteral("请先在表格中选中一条患者记录，再点击「删除」。"));
        return;
    }
    const PatientRecord p = Repository::getPatient(id);
    // 删除确认：避免误删，且确认框中显示将要删除的具体数据
    const QMessageBox::StandardButton answer = QMessageBox::question(
        this, QStringLiteral("确认删除"),
        QStringLiteral("确定要删除以下患者记录吗？\n\n编号：%1\n姓名：%2\n身份证：%3\n\n此操作不可撤销。")
            .arg(p.id, p.name, p.idCard.isEmpty() ? QStringLiteral("(空)") : p.idCard),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        emit statusMessage(QStringLiteral("已取消删除操作，数据未发生变化。"));
        return;
    }
    const OpResult r = Repository::removePatient(id, m_operatorId);
    if (!r.ok) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), r.message);
        emit statusMessage(r.message);
        return;
    }
    refresh();                     // 删除后刷新表格，保持库表一致
    emit statusMessage(r.message + QStringLiteral(" 表格已刷新。"));
    emit dataChanged();
}

bool PatientPage::validatePendingEdits(QString *error)
{
    for (int row = 0; row < m_model->rowCount(); ++row) {
        auto v = [this, row](int col) { return m_model->data(m_model->index(row, col), Qt::EditRole); };
        PatientRecord p;
        p.id      = v(0).toString();
        p.idCard  = v(1).toString();
        p.name    = v(2).toString();
        p.sex     = v(3).toInt();
        p.dob     = v(4).toString();
        p.height  = v(5).toDouble();
        p.weight  = v(6).toDouble();
        p.mobile  = v(7).toString();
        p.age     = v(8).toInt();
        const OpResult r = Repository::validatePatient(p, false);
        if (!r.ok) {
            if (error) *error = QStringLiteral("第 %1 行：%2").arg(row + 1).arg(r.message);
            return false;
        }
    }
    return true;
}

void PatientPage::onSaveTableEdits()
{
    // 出生日期改动后同步刷新年龄列，避免数据不一致
    for (int row = 0; row < m_model->rowCount(); ++row) {
        const QDate d = QDate::fromString(
            m_model->data(m_model->index(row, 4), Qt::EditRole).toString(), Qt::ISODate);
        if (d.isValid())
            m_model->setData(m_model->index(row, 8), d.daysTo(QDate::currentDate()) / 365,
                             Qt::EditRole);
    }
    QString err;
    if (!validatePendingEdits(&err)) {
        m_model->revertAll();       // 校验不通过，放弃本次编辑
        refresh();
        QMessageBox::warning(this, QStringLiteral("数据校验未通过"),
            QStringLiteral("%1\n\n本次修改已撤销，请修正后重新编辑。").arg(err));
        emit statusMessage(QStringLiteral("表格修改被拒绝：%1").arg(err));
        return;
    }
    if (!m_model->submitAll()) {
        const QString msg = QStringLiteral("保存失败：%1").arg(m_model->lastError().text());
        m_model->revertAll();
        QMessageBox::critical(this, QStringLiteral("保存失败"), msg);
        emit statusMessage(msg);
        return;
    }
    Repository::log(m_operatorId, QStringLiteral("通过表格代理批量保存患者修改"));
    refresh();                     // 修改后正确刷新 TableView
    emit statusMessage(QStringLiteral("表格修改已写入数据库并刷新视图。"));
    emit dataChanged();
}

void PatientPage::updateCountLabel()
{
    const int rows = m_model ? m_model->rowCount() : 0;
    const QString desc = m_model ? m_model->currentFilter() : QString();
    m_countLabel->setText(QStringLiteral("当前显示 %1 条记录　|　数据库共 %2 条患者　%3")
                          .arg(rows)
                          .arg(Repository::patientCount())
                          .arg(desc.isEmpty() ? QString() : QStringLiteral("|　") + desc));
    const bool empty = (rows == 0);
    m_emptyHint->setVisible(empty);
    m_table->setVisible(!empty);
    if (empty) {
        const bool searching = m_model && !m_model->filter().isEmpty()
                               && m_model->filter() != QLatin1String("1");
        m_emptyHint->setText(searching
            ? QStringLiteral("查询无结果：没有匹配的患者记录\n请调整关键字或点击「清空」显示全部")
            : QStringLiteral("暂无患者数据，请点击「添加」录入第一条记录"));
    }
}

void PatientPage::setDatabaseAvailable(bool ok)
{
    for (QPushButton *b : {m_addButton, m_editButton, m_deleteButton, m_saveButton})
        b->setEnabled(ok);
    m_keyword->setEnabled(ok);
    if (ok) refresh();
}

QString PatientPage::cellText(int row, int col) const
{
    return m_model ? m_model->data(m_model->index(row, col), Qt::DisplayRole).toString() : QString();
}

void PatientPage::setCellForTest(int row, int col, const QVariant &value)
{
    if (m_model) m_model->setData(m_model->index(row, col), value, Qt::EditRole);
}

void PatientPage::selectRowForTest(int row)
{
    if (m_table && row >= 0 && row < m_model->rowCount())
        m_table->setCurrentIndex(m_model->index(row, 0));
}

int PatientPage::rowOfIdForTest(const QString &id) const
{
    if (!m_model) return -1;
    for (int r = 0; r < m_model->rowCount(); ++r)
        if (m_model->data(m_model->index(r, 0), Qt::EditRole).toString() == id) return r;
    return -1;
}
