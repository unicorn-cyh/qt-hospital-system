// ============================================================
// ManagePages.cpp —— 选做功能页面 + 对话框
// ============================================================
#include "ManagePages.h"
#include "PageIds.h"
#include "DatabaseManager.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QTableView>
#include <QHeaderView>
#include <QPushButton>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QPlainTextEdit>
#include <QMessageBox>
#include <QDialogButtonBox>
#include <QStandardItemModel>
#include <QStandardItem>
#include <QDate>

namespace {

QPushButton *makeButton(const QString &text, const QString &obj, QWidget *parent)
{
    auto *b = new QPushButton(text, parent);
    b->setObjectName(obj);
    return b;
}

void setupTable(QTableView *table, QStandardItemModel *model)
{
    table->setModel(model);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setObjectName(QStringLiteral("dataTable"));
}

bool askDepartment(QString &id, QString &name, bool creating, QWidget *parent)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(creating ? QStringLiteral("新增科室") : QStringLiteral("修改科室"));
    dlg.setMinimumWidth(360);
    auto *form = new QFormLayout(&dlg);
    auto *idEdit = new QLineEdit(id, &dlg);
    idEdit->setReadOnly(!creating);
    idEdit->setMaxLength(32);
    auto *nameEdit = new QLineEdit(name, &dlg);
    nameEdit->setMaxLength(60);
    form->addRow(QStringLiteral("科室编号："), idEdit);
    form->addRow(QStringLiteral("科室名称："), nameEdit);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("保存"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    form->addRow(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (dlg.exec() != QDialog::Accepted) return false;
    id = idEdit->text().trimmed();
    name = nameEdit->text().trimmed();
    return true;
}

} // namespace

// ============================================================
// DoctorPage
// ============================================================
DoctorPage::DoctorPage(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("doctorPage"));
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(22, 18, 22, 14);
    root->setSpacing(12);
    auto *title = new QLabel(QStringLiteral("医生信息管理"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    root->addWidget(title);
    auto *sub = new QLabel(QStringLiteral("选做功能：医生与所属科室的维护，科室外键保证引用完整性。"), this);
    sub->setObjectName(QStringLiteral("pageSubtitle"));
    root->addWidget(sub);

    auto *bar = new QHBoxLayout();
    auto *add = makeButton(QStringLiteral("＋ 添加"), QStringLiteral("primaryButton"), this);
    auto *edit = makeButton(QStringLiteral("✎ 修改"), QStringLiteral("secondaryButton"), this);
    auto *del = makeButton(QStringLiteral("－ 删除"), QStringLiteral("secondaryButton"), this);
    auto *ref = makeButton(QStringLiteral("刷新"), QStringLiteral("secondaryButton"), this);
    bar->addWidget(add); bar->addWidget(edit); bar->addWidget(del); bar->addWidget(ref);
    bar->addStretch(1);
    m_count = new QLabel(this);
    m_count->setObjectName(QStringLiteral("countLabel"));
    bar->addWidget(m_count);
    root->addLayout(bar);

    m_table = new QTableView(this);
    m_model = new QStandardItemModel(this);
    m_model->setHorizontalHeaderLabels({QStringLiteral("医生编号"), QStringLiteral("工号"),
                                        QStringLiteral("姓名"), QStringLiteral("所属科室")});
    setupTable(m_table, m_model);
    root->addWidget(m_table, 1);
    root->addWidget(new QLabel(AppInfo::signature(), this));

    connect(add, &QPushButton::clicked, this, &DoctorPage::onAdd);
    connect(edit, &QPushButton::clicked, this, &DoctorPage::onEdit);
    connect(del, &QPushButton::clicked, this, &DoctorPage::onDelete);
    connect(ref, &QPushButton::clicked, this, &DoctorPage::refresh);
    refresh();
}

void DoctorPage::refresh()
{
    const QList<DoctorRecord> list = Repository::doctors();
    m_model->setRowCount(0);
    for (const DoctorRecord &d : list) {
        const int row = m_model->rowCount();
        m_model->insertRow(row);
        m_model->setItem(row, 0, new QStandardItem(d.id));
        m_model->setItem(row, 1, new QStandardItem(d.employeeNo));
        m_model->setItem(row, 2, new QStandardItem(d.name));
        m_model->setItem(row, 3, new QStandardItem(d.departmentName));
    }
    m_count->setText(QStringLiteral("共 %1 名医生").arg(list.size()));
}

void DoctorPage::onAdd()
{
    DoctorEditDialog dlg(DoctorRecord{}, true, this);
    if (dlg.exec() != QDialog::Accepted) return;
    const OpResult r = Repository::saveDoctor(dlg.record(), true, m_operatorId);
    QMessageBox::information(this, r.ok ? QStringLiteral("操作成功") : QStringLiteral("操作失败"), r.message);
    if (r.ok) { refresh(); emit statusMessage(r.message); }
}

void DoctorPage::onEdit()
{
    const int row = m_table->currentIndex().row();
    if (row < 0) { QMessageBox::information(this, QStringLiteral("请选择记录"), QStringLiteral("请先选中一名医生。")); return; }
    const QString id = m_model->item(row, 0)->text();
    DoctorRecord rec;
    for (const DoctorRecord &d : Repository::doctors()) if (d.id == id) { rec = d; break; }
    DoctorEditDialog dlg(rec, false, this);
    if (dlg.exec() != QDialog::Accepted) return;
    const OpResult r = Repository::saveDoctor(dlg.record(), false, m_operatorId);
    QMessageBox::information(this, r.ok ? QStringLiteral("操作成功") : QStringLiteral("操作失败"), r.message);
    if (r.ok) { refresh(); emit statusMessage(r.message); }
}

void DoctorPage::onDelete()
{
    const int row = m_table->currentIndex().row();
    if (row < 0) { QMessageBox::information(this, QStringLiteral("请选择记录"), QStringLiteral("请先选中一名医生。")); return; }
    const QString id = m_model->item(row, 0)->text();
    const QString name = m_model->item(row, 2)->text();
    if (QMessageBox::question(this, QStringLiteral("确认删除"),
        QStringLiteral("确定删除医生 %1 %2 吗？此操作不可撤销。").arg(id, name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    const OpResult r = Repository::removeDoctor(id, m_operatorId);
    QMessageBox::information(this, r.ok ? QStringLiteral("操作成功") : QStringLiteral("操作失败"), r.message);
    if (r.ok) { refresh(); emit statusMessage(r.message); }
}

// ============================================================
// DepartmentPage
// ============================================================
DepartmentPage::DepartmentPage(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("departmentPage"));
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(22, 18, 22, 14);
    root->setSpacing(12);
    auto *title = new QLabel(QStringLiteral("科室信息管理"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    root->addWidget(title);
    auto *sub = new QLabel(QStringLiteral("选做功能：删除仍被医生引用的科室会被拒绝，用于验证外键约束。"), this);
    sub->setObjectName(QStringLiteral("pageSubtitle"));
    root->addWidget(sub);

    auto *bar = new QHBoxLayout();
    auto *add = makeButton(QStringLiteral("＋ 添加"), QStringLiteral("primaryButton"), this);
    auto *edit = makeButton(QStringLiteral("✎ 修改"), QStringLiteral("secondaryButton"), this);
    auto *del = makeButton(QStringLiteral("－ 删除"), QStringLiteral("secondaryButton"), this);
    auto *ref = makeButton(QStringLiteral("刷新"), QStringLiteral("secondaryButton"), this);
    bar->addWidget(add); bar->addWidget(edit); bar->addWidget(del); bar->addWidget(ref);
    bar->addStretch(1);
    m_count = new QLabel(this);
    m_count->setObjectName(QStringLiteral("countLabel"));
    bar->addWidget(m_count);
    root->addLayout(bar);

    m_table = new QTableView(this);
    m_model = new QStandardItemModel(this);
    m_model->setHorizontalHeaderLabels({QStringLiteral("科室编号"), QStringLiteral("科室名称")});
    setupTable(m_table, m_model);
    root->addWidget(m_table, 1);
    root->addWidget(new QLabel(AppInfo::signature(), this));

    connect(add, &QPushButton::clicked, this, &DepartmentPage::onAdd);
    connect(edit, &QPushButton::clicked, this, &DepartmentPage::onEdit);
    connect(del, &QPushButton::clicked, this, &DepartmentPage::onDelete);
    connect(ref, &QPushButton::clicked, this, &DepartmentPage::refresh);
    refresh();
}

void DepartmentPage::refresh()
{
    const QList<DepartmentRecord> list = Repository::departments();
    m_model->setRowCount(0);
    for (const DepartmentRecord &d : list) {
        const int row = m_model->rowCount();
        m_model->insertRow(row);
        m_model->setItem(row, 0, new QStandardItem(d.id));
        m_model->setItem(row, 1, new QStandardItem(d.name));
    }
    m_count->setText(QStringLiteral("共 %1 个科室").arg(list.size()));
}

void DepartmentPage::onAdd()
{
    QString id = QStringLiteral("D%1").arg(Repository::departments().size() + 1, 2, 10, QLatin1Char('0'));
    QString name;
    if (!askDepartment(id, name, true, this)) return;
    const OpResult r = Repository::saveDepartment(DepartmentRecord{id, name}, m_operatorId);
    QMessageBox::information(this, r.ok ? QStringLiteral("操作成功") : QStringLiteral("操作失败"), r.message);
    if (r.ok) { refresh(); emit statusMessage(r.message); }
}

void DepartmentPage::onEdit()
{
    const int row = m_table->currentIndex().row();
    if (row < 0) { QMessageBox::information(this, QStringLiteral("请选择记录"), QStringLiteral("请先选中一个科室。")); return; }
    QString id = m_model->item(row, 0)->text();
    QString name = m_model->item(row, 1)->text();
    if (!askDepartment(id, name, false, this)) return;
    const OpResult r = Repository::saveDepartment(DepartmentRecord{id, name}, m_operatorId);
    QMessageBox::information(this, r.ok ? QStringLiteral("操作成功") : QStringLiteral("操作失败"), r.message);
    if (r.ok) { refresh(); emit statusMessage(r.message); }
}

void DepartmentPage::onDelete()
{
    const int row = m_table->currentIndex().row();
    if (row < 0) { QMessageBox::information(this, QStringLiteral("请选择记录"), QStringLiteral("请先选中一个科室。")); return; }
    const QString id = m_model->item(row, 0)->text();
    if (QMessageBox::question(this, QStringLiteral("确认删除"),
        QStringLiteral("确定删除科室 %1 吗？").arg(id),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    const OpResult r = Repository::removeDepartment(id, m_operatorId);
    QMessageBox::information(this, r.ok ? QStringLiteral("操作成功") : QStringLiteral("操作失败"), r.message);
    if (r.ok) { refresh(); emit statusMessage(r.message); }
}

// ============================================================
// HistoryPage
// ============================================================
HistoryPage::HistoryPage(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("historyPage"));
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(22, 18, 22, 14);
    root->setSpacing(12);
    auto *title = new QLabel(QStringLiteral("用户操作记录"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    root->addWidget(title);
    auto *sub = new QLabel(QStringLiteral("选做功能：登录、增删改查等操作均写入 History 表，可追溯数据变更。"), this);
    sub->setObjectName(QStringLiteral("pageSubtitle"));
    root->addWidget(sub);

    auto *bar = new QHBoxLayout();
    m_keyword = new QLineEdit(this);
    m_keyword->setObjectName(QStringLiteral("fieldInput"));
    m_keyword->setPlaceholderText(QStringLiteral("按事件内容 / 用户 / 时间关键字查询"));
    auto *search = makeButton(QStringLiteral("查 找"), QStringLiteral("primaryButton"), this);
    auto *ref = makeButton(QStringLiteral("刷新全部"), QStringLiteral("secondaryButton"), this);
    bar->addWidget(m_keyword, 1); bar->addWidget(search); bar->addWidget(ref);
    m_count = new QLabel(this);
    m_count->setObjectName(QStringLiteral("countLabel"));
    bar->addWidget(m_count);
    root->addLayout(bar);

    m_table = new QTableView(this);
    m_model = new QStandardItemModel(this);
    m_model->setHorizontalHeaderLabels({QStringLiteral("序号"), QStringLiteral("用户 ID"),
                                        QStringLiteral("操作事件"), QStringLiteral("时间")});
    setupTable(m_table, m_model);
    m_table->setColumnWidth(2, 420);
    root->addWidget(m_table, 1);
    root->addWidget(new QLabel(AppInfo::signature(), this));

    connect(search, &QPushButton::clicked, this, [this] { doSearch(m_keyword->text()); });
    connect(m_keyword, &QLineEdit::returnPressed, this, [this] { doSearch(m_keyword->text()); });
    connect(ref, &QPushButton::clicked, this, [this] { m_keyword->clear(); refresh(); });
    refresh();
}

void HistoryPage::refresh() { doSearch(QString()); }

void HistoryPage::doSearch(const QString &keyword)
{
    m_keyword->setText(keyword);
    const QList<HistoryRecord> list = Repository::history(keyword);
    m_model->setRowCount(0);
    for (const HistoryRecord &h : list) {
        const int row = m_model->rowCount();
        m_model->insertRow(row);
        m_model->setItem(row, 0, new QStandardItem(QString::number(h.id)));
        m_model->setItem(row, 1, new QStandardItem(h.userId));
        m_model->setItem(row, 2, new QStandardItem(h.event));
        m_model->setItem(row, 3, new QStandardItem(h.timestamp));
    }
    m_count->setText(QStringLiteral("共 %1 条记录").arg(list.size()));
    emit statusMessage(keyword.isEmpty()
        ? QStringLiteral("已显示全部操作记录，共 %1 条。").arg(list.size())
        : QStringLiteral("操作记录查询「%1」：命中 %2 条。").arg(keyword, QString::number(list.size())));
}

// ============================================================
// GenericQueryPage —— QSqlQuery 通用查询
// ============================================================
GenericQueryPage::GenericQueryPage(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("queryPage"));
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(22, 18, 22, 14);
    root->setSpacing(12);
    auto *title = new QLabel(QStringLiteral("通用查询（QSqlQuery）"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    root->addWidget(title);
    auto *sub = new QLabel(
        QStringLiteral("仅允许只读 SELECT；占位符使用 ? 绑定，禁止多语句与写操作，防止 SQL 注入。"), this);
    sub->setObjectName(QStringLiteral("pageSubtitle"));
    root->addWidget(sub);

    auto *bar = new QHBoxLayout();
    m_preset = new QComboBox(this);
    m_preset->addItem(QStringLiteral("— 选择示例 SQL —"));
    m_preset->addItem(QStringLiteral("全部患者"));
    m_preset->addItem(QStringLiteral("按性别统计"));
    m_preset->addItem(QStringLiteral("按科室统计医生"));
    m_preset->addItem(QStringLiteral("参数化查询：姓名模糊匹配"));
    m_preset->addItem(QStringLiteral("最近操作记录"));
    bar->addWidget(m_preset, 1);
    auto *run = makeButton(QStringLiteral("执行查询"), QStringLiteral("primaryButton"), this);
    bar->addWidget(run);
    root->addLayout(bar);

    m_editor = new QPlainTextEdit(this);
    m_editor->setObjectName(QStringLiteral("sqlEditor"));
    m_editor->setFixedHeight(96);
    m_editor->setPlainText(QStringLiteral("SELECT ID, NAME, SEX, DOB, MOBILEPHONE FROM Patient ORDER BY ID"));
    root->addWidget(m_editor);

    m_table = new QTableView(this);
    m_model = new GenericQueryModel(this);
    m_table->setModel(m_model);
    m_table->setObjectName(QStringLiteral("dataTable"));
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    root->addWidget(m_table, 1);

    m_result = new QLabel(this);
    m_result->setObjectName(QStringLiteral("countLabel"));
    root->addWidget(m_result);
    root->addWidget(new QLabel(AppInfo::signature(), this));

    connect(run, &QPushButton::clicked, this, &GenericQueryPage::onRun);
    connect(m_preset, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &GenericQueryPage::onPreset);
    onRun();
}

void GenericQueryPage::onPreset(int index)
{
    QString sql;
    switch (index) {
    case 1: sql = QStringLiteral("SELECT ID, NAME, SEX, DOB, MOBILEPHONE FROM Patient ORDER BY ID"); break;
    case 2: sql = QStringLiteral("SELECT CASE SEX WHEN 1 THEN '男' WHEN 2 THEN '女' ELSE '未知' END AS 性别, "
                                 "COUNT(*) AS 人数 FROM Patient GROUP BY SEX"); break;
    case 3: sql = QStringLiteral("SELECT p.NAME AS 科室, COUNT(d.ID) AS 医生数 FROM Department p "
                                 "LEFT JOIN Doctor d ON d.DEPARTMENT_ID = p.ID GROUP BY p.NAME"); break;
    case 4: sql = QStringLiteral("SELECT ID, NAME, MOBILEPHONE FROM Patient WHERE NAME LIKE ? ORDER BY ID"); break;
    case 5: sql = QStringLiteral("SELECT ID, USER_ID, EVENT, TIMESTAMP FROM History ORDER BY ID DESC LIMIT 20"); break;
    default: return;
    }
    m_editor->setPlainText(sql);
}

void GenericQueryPage::setSqlAndRun(const QString &sql)
{
    m_editor->setPlainText(sql);
    onRun();
}

void GenericQueryPage::onRun()
{
    const QVariantList params = m_editor->toPlainText().contains(QLatin1Char('?'))
                                ? QVariantList{QStringLiteral("%张%")} : QVariantList{};
    const QueryResult r = Repository::genericQuery(m_editor->toPlainText(), params);
    if (!r.ok) {
        m_result->setText(QStringLiteral("查询被拒绝 / 失败：%1").arg(r.error));
        m_result->setStyleSheet(QStringLiteral("color:#c0392b;"));
        emit statusMessage(QStringLiteral("通用查询失败：%1").arg(r.error));
        return;
    }
    m_model->setResult(r);
    m_result->setStyleSheet(QStringLiteral("color:#334155;"));
    m_result->setText(QStringLiteral("执行成功：返回 %1 行 × %2 列　|　SQL：%3")
                      .arg(r.rows.size()).arg(r.columns.size()).arg(r.sql));
    emit statusMessage(QStringLiteral("通用查询完成，返回 %1 行。").arg(r.rows.size()));
}

// ============================================================
// RegisterDialog
// ============================================================
RegisterDialog::RegisterDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(QStringLiteral("注册新用户"));
    setMinimumWidth(380);
    auto *form = new QFormLayout(this);
    m_user = new QLineEdit(this);
    m_name = new QLineEdit(this);
    m_pwd  = new QLineEdit(this);
    m_pwd2 = new QLineEdit(this);
    m_pwd->setEchoMode(QLineEdit::Password);
    m_pwd2->setEchoMode(QLineEdit::Password);
    m_user->setPlaceholderText(QStringLiteral("登录用户名，不可重复"));
    m_name->setPlaceholderText(QStringLiteral("真实姓名"));
    m_pwd->setPlaceholderText(QStringLiteral("至少 6 位"));
    form->addRow(QStringLiteral("用户名："), m_user);
    form->addRow(QStringLiteral("姓名："),   m_name);
    form->addRow(QStringLiteral("密码："),   m_pwd);
    form->addRow(QStringLiteral("确认密码："), m_pwd2);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("注册"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] {
        if (m_pwd->text() != m_pwd2->text()) {
            QMessageBox::warning(this, QStringLiteral("输入有误"), QStringLiteral("两次输入的密码不一致。"));
            return;
        }
        if (m_user->text().trimmed().isEmpty() || m_name->text().trimmed().isEmpty() || m_pwd->text().isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("输入有误"), QStringLiteral("用户名、姓名、密码均为必填项。"));
            return;
        }
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

QString RegisterDialog::username() const { return m_user->text().trimmed(); }
QString RegisterDialog::fullName() const { return m_name->text().trimmed(); }
QString RegisterDialog::password() const { return m_pwd->text(); }

// ============================================================
// DoctorEditDialog
// ============================================================
DoctorEditDialog::DoctorEditDialog(const DoctorRecord &record, bool creating, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(creating ? QStringLiteral("新增医生") : QStringLiteral("修改医生"));
    setMinimumWidth(380);
    auto *form = new QFormLayout(this);
    m_id = new QLineEdit(record.id, this);
    m_id->setReadOnly(!creating);
    m_no = new QLineEdit(record.employeeNo, this);
    m_name = new QLineEdit(record.name, this);
    m_dept = new QComboBox(this);
    for (const DepartmentRecord &d : Repository::departments())
        m_dept->addItem(d.name, d.id);
    const int idx = m_dept->findData(record.departmentId);
    if (idx >= 0) m_dept->setCurrentIndex(idx);
    form->addRow(QStringLiteral("医生编号："), m_id);
    form->addRow(QStringLiteral("工号："),     m_no);
    form->addRow(QStringLiteral("姓名："),     m_name);
    form->addRow(QStringLiteral("所属科室："), m_dept);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("保存"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

DoctorRecord DoctorEditDialog::record() const
{
    DoctorRecord r;
    r.id = m_id->text().trimmed();
    r.employeeNo = m_no->text().trimmed();
    r.name = m_name->text().trimmed();
    r.departmentId = m_dept->currentData().toString();
    return r;
}

// ============================================================
// TextInputDialog
// ============================================================
TextInputDialog::TextInputDialog(const QString &title, const QString &label,
                                 const QString &text, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(title);
    setMinimumWidth(340);
    auto *form = new QFormLayout(this);
    m_edit = new QLineEdit(text, this);
    form->addRow(label, m_edit);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

QString TextInputDialog::text() const { return m_edit->text().trimmed(); }
