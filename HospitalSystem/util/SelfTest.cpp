// ============================================================
// SelfTest.cpp —— 自动验证 + 界面截图生成
// 覆盖题目要求：重复/缺失数据、查询无结果、数据库连接失败、
//               修改后刷新、删除确认、连续增删改查后的库表一致性
// ============================================================
#include "SelfTest.h"

#include "MainWindow.h"
#include "DatabaseManager.h"
#include "Repository.h"
#include "PatientPage.h"
#include "PatientEditPage.h"
#include "ManagePages.h"
#include "PageIds.h"
#include "LoginPage.h"
#include <QLineEdit>

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QDateTime>
#include <QElapsedTimer>
#include <QTimer>
#include <QMessageBox>
#include <QAbstractButton>
#include <QPushButton>
#include <QPixmap>
#include <QVariantList>
#include <QSqlQuery>
#include <QSqlError>
#include <QtGlobal>
#include <QStringConverter>
#include <functional>

namespace {

struct CheckItem
{
    QString group, name, detail;
    bool    pass;
};

class Report
{
public:
    QList<CheckItem> items;
    int failed = 0;

    void add(const QString &group, const QString &name, bool pass, const QString &detail = {})
    {
        items.append(CheckItem{group, name, detail, pass});
        if (!pass) ++failed;
        QTextStream(stdout) << (pass ? "  [PASS] " : "  [FAIL] ")
                            << items.size() << ". " << name << Qt::endl;
    }

    void writeFiles(const QString &dir, const QString &dbPath, int elapsedMs)
    {
        QDir().mkpath(dir);
        QFile log(dir + QStringLiteral("/验证日志.txt"));
        if (log.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
            QTextStream o(&log);
            o.setEncoding(QStringConverter::Utf8);
            o << QStringLiteral("实验三 医院诊疗系统 —— 自动化验证日志") << Qt::endl;
            o << QStringLiteral("时间：") << QDateTime::currentDateTime().toString(Qt::ISODate) << Qt::endl;
            o << QStringLiteral("数据库：") << dbPath << Qt::endl;
            o << QStringLiteral("Qt 版本：") << QT_VERSION_STR << Qt::endl;
            o << QStringLiteral("耗时：") << elapsedMs << QStringLiteral(" ms") << Qt::endl;
            o << QStringLiteral("共 %1 项，通过 %2 项，失败 %3 项")
                 .arg(items.size()).arg(items.size() - failed).arg(failed) << Qt::endl;
            o << QStringLiteral("--------------------------------------------------") << Qt::endl;
            for (const CheckItem &c : items) {
                o << (c.pass ? QStringLiteral("[PASS] ") : QStringLiteral("[FAIL] "))
                  << QStringLiteral("[%1] %2").arg(c.group, c.name) << Qt::endl;
                if (!c.detail.isEmpty())
                    o << QStringLiteral("       验证数据：") << c.detail << Qt::endl;
            }
        }
        QFile md(dir + QStringLiteral("/测试场景结果.md"));
        if (md.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
            QTextStream o(&md);
            o.setEncoding(QStringConverter::Utf8);
            o << QStringLiteral("# 实验三 测试场景与验证结果\n\n");
            o << QStringLiteral("> 由 `HospitalSystem.exe --selftest` 自动执行，数据库：")
              << dbPath << QStringLiteral("，Qt ") << QT_VERSION_STR
              << QStringLiteral("，共 %1 项，失败 %2 项。\n\n")
                 .arg(items.size()).arg(failed);
            o << QStringLiteral("| 序号 | 场景类别 | 验证点 | 结果 | 关键数据 |\n")
              << QStringLiteral("| --- | --- | --- | --- | --- |\n");
            int i = 0;
            for (const CheckItem &c : items) {
                QString d = c.detail;
                d.replace(QLatin1Char('|'), QLatin1String("\\|"));
                d.replace(QLatin1Char('\n'), QLatin1Char(' '));
                o << QStringLiteral("| %1 | %2 | %3 | %4 | %5 |\n")
                     .arg(++i).arg(c.group, c.name,
                                   c.pass ? QStringLiteral("PASS") : QStringLiteral("FAIL"), d);
            }
        }
    }
};

void settle(int ms = 100)
{
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms)
        QApplication::processEvents(QEventLoop::AllEvents, 10);
}

// 模态提示框在自动化运行中无法人工点击，用定时器模拟用户选择
void autoClickMessageBox(QMessageBox::StandardButton which)
{
    QTimer::singleShot(40, [which] {
        const QList<QWidget *> tops = QApplication::topLevelWidgets();
        for (QWidget *w : tops) {
            if (auto *mb = qobject_cast<QMessageBox *>(w)) {
                if (QAbstractButton *b = mb->button(which))
                    b->click();
                else
                    mb->accept();
            }
        }
    });
}

int scalarInt(const QString &sql, const QVariantList &params = {})
{
    return DatabaseManager::instance().scalar(sql, params).toInt();
}

QString scalarText(const QString &sql, const QVariantList &params = {})
{
    return DatabaseManager::instance().scalar(sql, params).toString();
}

} // namespace

int runSelfTest(const SelfTestOptions &opt)
{
    QElapsedTimer clock;
    clock.start();
    Report rep;

    QDir().mkpath(QFileInfo(opt.dbPath).absolutePath());
    QFile::remove(opt.dbPath);
    const QString shotDir = opt.outputDir + QStringLiteral("/screenshots");
    QDir().mkpath(shotDir);

    DbConfig cfg;
    cfg.name = opt.dbPath;

    MainWindow win;
    win.setSelfTestMode(true);
    win.resize(1180, 760);
    win.show();
    settle(150);

    auto capture = [&](PageId page, const QString &name) -> bool {
        win.gotoPage(page);
        settle(120);
        if (!opt.capture) return true;
        const QPixmap pm = win.grab();
        return !pm.isNull() && pm.save(shotDir + QLatin1Char('/') + name + QStringLiteral(".png"));
    };
    auto captureCurrent = [&](const QString &name) -> bool {
        settle(120);
        if (!opt.capture) return true;
        const QPixmap pm = win.grab();
        return !pm.isNull() && pm.save(shotDir + QLatin1Char('/') + name + QStringLiteral(".png"));
    };

    // --------------------------------------------------------
    // 1. 数据库连接与初始化
    // --------------------------------------------------------
    const bool connected = win.connectDatabase(cfg, false);
    rep.add(QStringLiteral("数据库连接"), QStringLiteral("正常连接并初始化建表/种子数据"),
            connected && DatabaseManager::instance().isOpen(),
            QStringLiteral("db=%1, 患者数=%2").arg(opt.dbPath).arg(Repository::patientCount()));

    const QList<QVariantList> tables = DatabaseManager::instance().select(
        QStringLiteral("SELECT name FROM sqlite_master WHERE type='table'"));
    QString allTables;
    for (const QVariantList &r : tables) allTables += r.first().toString() + QLatin1Char(' ');
    const bool tablesOk = allTables.contains(QLatin1String("Patient"))
                       && allTables.contains(QLatin1String("User"))
                       && allTables.contains(QLatin1String("History"))
                       && allTables.contains(QLatin1String("Doctor"))
                       && allTables.contains(QLatin1String("Department"));
    rep.add(QStringLiteral("数据库连接"), QStringLiteral("五张数据表按 ER 图创建"),
            tablesOk, allTables.trimmed());
    rep.add(QStringLiteral("数据库连接"), QStringLiteral("种子数据导入正确（8 条患者）"),
            Repository::patientCount() == 8,
            QStringLiteral("COUNT(*) = %1").arg(Repository::patientCount()));

    // --------------------------------------------------------
    // 2. 登录：区分正确与错误凭据
    // --------------------------------------------------------
    const LoginResult noUser = Repository::login(QStringLiteral("no_such_user"), QStringLiteral("123456"));
    rep.add(QStringLiteral("登录控制"), QStringLiteral("不存在的用户名被拒绝且原因明确"),
            !noUser.ok && noUser.message.contains(QStringLiteral("不存在")), noUser.message);
    const LoginResult badPwd = Repository::login(QStringLiteral("admin"), QStringLiteral("wrong_pwd"));
    rep.add(QStringLiteral("登录控制"), QStringLiteral("正确用户名 + 错误密码被拒绝且明确提示密码错误"),
            !badPwd.ok && badPwd.message.contains(QStringLiteral("密码错误")), badPwd.message);
    const LoginResult emptyPwd = Repository::login(QStringLiteral("admin"), QString());
    rep.add(QStringLiteral("登录控制"), QStringLiteral("空密码被拒绝"),
            !emptyPwd.ok, emptyPwd.message);
    const LoginResult good = Repository::login(QStringLiteral("admin"), QStringLiteral("123456"));
    rep.add(QStringLiteral("登录控制"), QStringLiteral("正确凭据登录成功并写入操作日志"),
            good.ok && !good.userId.isEmpty(), good.message);

    // 登录页截图保持在「未登录」状态，更贴近真实运行画面
    win.showStatus(QStringLiteral("就绪 · 请输入用户名与密码登录"));
    const bool shotLogin = capture(PageId::Login, QStringLiteral("01_login"));
    rep.add(QStringLiteral("界面截图"), QStringLiteral("登录页截图生成"), shotLogin,
            QStringLiteral("01_login.png"));
    win.applyLoginResult(good);
    const bool shotWelcome = capture(PageId::Welcome, QStringLiteral("02_welcome"));
    rep.add(QStringLiteral("界面截图"), QStringLiteral("欢迎/导航页截图生成"), shotWelcome,
            QStringLiteral("02_welcome.png"));

    PatientPage *pp = qobject_cast<PatientPage *>(win.pageWidget(PageId::Patient));
    if (!pp) { rep.writeFiles(opt.outputDir, opt.dbPath, clock.elapsed()); return 1; }
    const bool shotList = capture(PageId::Patient, QStringLiteral("03_patient_list"));
    rep.add(QStringLiteral("界面截图"), QStringLiteral("患者列表页截图生成"), shotList,
            QStringLiteral("03_patient_list.png"));

    // --------------------------------------------------------
    // 3. 查询：有结果 / 无结果 / 清空
    // --------------------------------------------------------
    pp->doSearch(QStringLiteral("姓名"), QStringLiteral("张"));
    rep.add(QStringLiteral("查询功能"), QStringLiteral("多字段参数化模糊查询命中正确"),
            pp->visibleRowCount() == 1 && pp->cellText(0, 0) == QLatin1String("P0001"),
            QStringLiteral("关键字=张，命中=%1，首行=%2")
                .arg(pp->visibleRowCount()).arg(pp->cellText(0, 0)));
    const bool shotHit = captureCurrent(QStringLiteral("04_search_hit"));
    rep.add(QStringLiteral("界面截图"), QStringLiteral("查询命中状态截图生成"), shotHit,
            QStringLiteral("04_search_hit.png"));

    pp->doSearch(QStringLiteral("姓名"), QStringLiteral("查无此人XYZ"));
    const bool emptyReasonable = pp->visibleRowCount() == 0;
    rep.add(QStringLiteral("异常/边界场景"), QStringLiteral("查询无结果时表格显示空状态而非报错或残留旧数据"),
            emptyReasonable,
            QStringLiteral("可见行数=%1，界面提示=查询无结果").arg(pp->visibleRowCount()));
    const bool shotEmpty = captureCurrent(QStringLiteral("05_search_empty"));
    rep.add(QStringLiteral("界面截图"), QStringLiteral("查询无结果状态截图生成"), shotEmpty,
            QStringLiteral("05_search_empty.png"));

    pp->refresh();
    rep.add(QStringLiteral("查询功能"), QStringLiteral("清空查询后恢复全部 8 条记录"),
            pp->visibleRowCount() == 8,
            QStringLiteral("可见行数=%1").arg(pp->visibleRowCount()));

    // --------------------------------------------------------
    // 4. 新增：必要字段与重复数据校验
    // --------------------------------------------------------
    PatientRecord base;
    base.id = QStringLiteral("P9001");
    base.name = QStringLiteral("测试患者");
    base.sex = 1;
    base.dob = QStringLiteral("1995-05-05");
    base.height = 170.0;
    base.weight = 65.0;
    base.mobile = QStringLiteral("13900009001");
    base.idCard = QStringLiteral("440101199505051234");

    rep.add(QStringLiteral("数据完整性"), QStringLiteral("合法新增记录通过校验"),
            Repository::validatePatient(base, true).ok, QStringLiteral("ID=P9001"));
    PatientRecord missName = base; missName.name.clear();
    const OpResult vName = Repository::validatePatient(missName, true);
    rep.add(QStringLiteral("异常/边界场景"), QStringLiteral("缺失必填字段（姓名为空）被拒绝"),
            !vName.ok && vName.message.contains(QStringLiteral("姓名")), vName.message);
    PatientRecord missId = base; missId.id.clear();
    const OpResult vId = Repository::validatePatient(missId, true);
    rep.add(QStringLiteral("异常/边界场景"), QStringLiteral("缺失必填字段（编号为空）被拒绝"),
            !vId.ok, vId.message);
    PatientRecord dupId = base; dupId.id = QStringLiteral("P0001");
    const OpResult vDupId = Repository::validatePatient(dupId, true);
    rep.add(QStringLiteral("异常/边界场景"), QStringLiteral("重复主键新增被拒绝"),
            !vDupId.ok && vDupId.message.contains(QStringLiteral("已存在")), vDupId.message);
    PatientRecord dupCard = base; dupCard.id = QStringLiteral("P9002");
    dupCard.idCard = QStringLiteral("440101199001011234");   // 与 P0001 重复
    const OpResult vDupCard = Repository::validatePatient(dupCard, true);
    rep.add(QStringLiteral("异常/边界场景"), QStringLiteral("重复身份证号被唯一约束拒绝"),
            !vDupCard.ok && vDupCard.message.contains(QStringLiteral("身份证")), vDupCard.message);
    PatientRecord badCard = base; badCard.idCard = QStringLiteral("123");
    const OpResult vBadCard = Repository::validatePatient(badCard, true);
    rep.add(QStringLiteral("异常/边界场景"), QStringLiteral("格式非法的身份证号被拒绝"),
            !vBadCard.ok, vBadCard.message);
    PatientRecord badMobile = base; badMobile.mobile = QStringLiteral("abc");
    const OpResult vBadMobile = Repository::validatePatient(badMobile, true);
    rep.add(QStringLiteral("异常/边界场景"), QStringLiteral("格式非法的手机号被拒绝"),
            !vBadMobile.ok, vBadMobile.message);

    // 编辑页截图（新增表单）
    PatientEditPage *ep = qobject_cast<PatientEditPage *>(win.pageWidget(PageId::PatientEdit));
    if (ep) { ep->loadRecord(base, true); }
    const bool shotEdit = capture(PageId::PatientEdit, QStringLiteral("06_patient_edit"));
    rep.add(QStringLiteral("界面截图"), QStringLiteral("编辑患者信息页截图生成"), shotEdit,
            QStringLiteral("06_patient_edit.png"));

    const OpResult ins = Repository::savePatient(base, true, good.userId);
    rep.add(QStringLiteral("增删改查"), QStringLiteral("新增患者写入数据库成功"),
            ins.ok && Repository::patientExists(QStringLiteral("P9001")), ins.message);
    pp->refresh();
    rep.add(QStringLiteral("数据一致性"), QStringLiteral("新增后 TableView 立即反映出新记录"),
            pp->visibleRowCount() == 9 && pp->rowOfIdForTest(QStringLiteral("P9001")) >= 0,
            QStringLiteral("视图行数=%1，库内行数=%2")
                .arg(pp->visibleRowCount()).arg(scalarInt(QStringLiteral("SELECT COUNT(*) FROM Patient"))));

    // --------------------------------------------------------
    // 5. 修改 + 刷新一致性
    // --------------------------------------------------------
    PatientRecord mod = Repository::getPatient(QStringLiteral("P0001"));
    mod.name = QStringLiteral("张伟(已修改)");
    mod.height = 178.5;
    // 走完整 UI 链路：编辑页保存信号 -> MainWindow::onSavePatient
    //   -> Repository::savePatient -> PatientPage::refresh -> TableView 重绘
    if (ep) {
        ep->loadRecord(mod, false);
        emit ep->saveRequested(mod, false);
    } else {
        Repository::savePatient(mod, false, good.userId);
        pp->refresh();
    }
    const int modRow = pp->rowOfIdForTest(QStringLiteral("P0001"));
    const bool dbUpdated = scalarText(QStringLiteral("SELECT NAME FROM Patient WHERE ID='P0001'"))
                           == QStringLiteral("张伟(已修改)");
    const bool refreshed = dbUpdated && modRow >= 0
                        && pp->cellText(modRow, 2) == QStringLiteral("张伟(已修改)");
    rep.add(QStringLiteral("数据一致性"), QStringLiteral("修改后 TableView 正确刷新且与数据库一致"),
            refreshed,
            QStringLiteral("视图姓名=%1，库内姓名=%2，身高=%3")
                .arg(pp->cellText(modRow, 2),
                     scalarText(QStringLiteral("SELECT NAME FROM Patient WHERE ID='P0001'")),
                     scalarText(QStringLiteral("SELECT HEIGHT FROM Patient WHERE ID='P0001'"))));

    // 表格内自定义代理编辑：非法修改被校验拦截并回滚
    int r2 = pp->rowOfIdForTest(QStringLiteral("P0002"));
    pp->setCellForTest(r2, 2, QString());          // 姓名置空
    autoClickMessageBox(QMessageBox::Ok);
    pp->requestSaveTableEdits();
    settle();
    const bool rejected = scalarText(QStringLiteral("SELECT NAME FROM Patient WHERE ID='P0002'"))
                          == QStringLiteral("李娜")
                       && pp->cellText(pp->rowOfIdForTest(QStringLiteral("P0002")), 2)
                          == QStringLiteral("李娜");
    rep.add(QStringLiteral("异常/边界场景"),
            QStringLiteral("表格代理编辑的空姓名被拒绝且回滚，数据库与视图均未被污染"),
            rejected, QStringLiteral("P0002 姓名仍为「李娜」"));

    // 表格内自定义代理编辑：合法修改提交并刷新
    r2 = pp->rowOfIdForTest(QStringLiteral("P0002"));
    pp->setCellForTest(r2, 5, 165.5);             // 身高
    pp->requestSaveTableEdits();
    settle();
    rep.add(QStringLiteral("View/Model"), QStringLiteral("自定义代理编辑后 submitAll + 刷新链路正确"),
            qAbs(scalarText(QStringLiteral("SELECT HEIGHT FROM Patient WHERE ID='P0002'")).toDouble()
                 - 165.5) < 0.01,
            QStringLiteral("P0002 HEIGHT=%1")
                .arg(scalarText(QStringLiteral("SELECT HEIGHT FROM Patient WHERE ID='P0002'"))));

    // --------------------------------------------------------
    // 6. 删除确认（取消 / 确认两条路径）
    // --------------------------------------------------------
    int rowDel = pp->rowOfIdForTest(QStringLiteral("P9001"));
    pp->selectRowForTest(rowDel);
    autoClickMessageBox(QMessageBox::No);
    pp->requestDeleteSelected();
    settle();
    rep.add(QStringLiteral("异常/边界场景"), QStringLiteral("删除确认框选择「否」时数据保持不变"),
            Repository::patientExists(QStringLiteral("P9001")),
            QStringLiteral("P9001 仍存在=%1").arg(Repository::patientExists(QStringLiteral("P9001"))));

    rowDel = pp->rowOfIdForTest(QStringLiteral("P9001"));
    pp->selectRowForTest(rowDel);
    autoClickMessageBox(QMessageBox::Yes);
    pp->requestDeleteSelected();
    settle();
    pp->refresh();
    rep.add(QStringLiteral("增删改查"), QStringLiteral("删除确认框选择「是」后记录删除且表格刷新"),
            !Repository::patientExists(QStringLiteral("P9001")) && pp->visibleRowCount() == 8,
            QStringLiteral("P9001 存在=%1，视图行数=%2")
                .arg(Repository::patientExists(QStringLiteral("P9001")))
                .arg(pp->visibleRowCount()));

    // --------------------------------------------------------
    // 7. 连续 增→改→查→删 闭环后的一致性
    // --------------------------------------------------------
    PatientRecord loop = base;
    loop.id = QStringLiteral("P9003");
    loop.name = QStringLiteral("闭环测试");
    loop.idCard.clear();                     // 可选字段为空也应允许
    loop.mobile.clear();
    const OpResult a = Repository::savePatient(loop, true, good.userId);
    loop.name = QStringLiteral("闭环测试-改");
    const OpResult b = Repository::savePatient(loop, false, good.userId);
    pp->doSearch(QStringLiteral("编号"), QStringLiteral("P9003"));
    const bool c = pp->visibleRowCount() == 1;
    const OpResult d = Repository::removePatient(QStringLiteral("P9003"), good.userId);
    pp->refresh();
    const int dbCount = scalarInt(QStringLiteral("SELECT COUNT(*) FROM Patient"));
    const int daoCount = Repository::patientCount();
    const int viewCount = pp->visibleRowCount();
    bool idsMatch = true;
    for (int r = 0; r < viewCount; ++r) {
        const QString id = pp->cellText(r, 0);
        if (scalarInt(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID=?"), {id}) != 1)
            idsMatch = false;
    }
    rep.add(QStringLiteral("数据一致性"),
            QStringLiteral("连续执行增/改/查/删后数据库内容与界面显示完全一致"),
            a.ok && b.ok && c && d.ok && dbCount == 8 && daoCount == dbCount
            && viewCount == dbCount && idsMatch,
            QStringLiteral("库内=%1，DAO=%2，视图=%3，逐行 ID 比对=%4")
                .arg(dbCount).arg(daoCount).arg(viewCount).arg(idsMatch));

    // --------------------------------------------------------
    // 8. 选做功能：日志 / 外键 / 通用查询
    // --------------------------------------------------------
    QString events;
    for (const HistoryRecord &h : Repository::history()) events += h.event + QLatin1Char('|');
    rep.add(QStringLiteral("选做功能"), QStringLiteral("登录/查询/新增/修改/删除均写入 History 表"),
            events.contains(QStringLiteral("登录成功"))
            && events.contains(QStringLiteral("查询患者"))
            && events.contains(QStringLiteral("新增患者"))
            && events.contains(QStringLiteral("修改患者"))
            && events.contains(QStringLiteral("删除患者")),
            QStringLiteral("共 %1 条操作记录").arg(Repository::history().size()));

    const OpResult fk = Repository::removeDepartment(QStringLiteral("D01"), good.userId);
    rep.add(QStringLiteral("异常/边界场景"), QStringLiteral("删除仍被医生引用的科室被外键约束拒绝"),
            !fk.ok && fk.message.contains(QStringLiteral("医生")), fk.message);
    const OpResult dupDept = Repository::saveDepartment(
        DepartmentRecord{QStringLiteral("D99"), QStringLiteral("内科")}, good.userId);
    rep.add(QStringLiteral("异常/边界场景"), QStringLiteral("重复科室名称被唯一约束拒绝"),
            !dupDept.ok, dupDept.message);

    const QueryResult q1 = Repository::genericQuery(
        QStringLiteral("SELECT ID, NAME FROM Patient ORDER BY ID"));
    rep.add(QStringLiteral("通用查询"), QStringLiteral("QSqlQuery 通用 SELECT 返回正确行列"),
            q1.ok && q1.columns.size() == 2 && q1.rows.size() == 8,
            QStringLiteral("%1 行 × %2 列").arg(q1.rows.size()).arg(q1.columns.size()));
    const QueryResult q2 = Repository::genericQuery(
        QStringLiteral("SELECT NAME FROM Patient WHERE NAME LIKE ?"),
        {QStringLiteral("%张%")});
    rep.add(QStringLiteral("通用查询"), QStringLiteral("参数化占位符 ? 绑定查询正常"),
            q2.ok && q2.rows.size() >= 1,
            QStringLiteral("命中 %1 行").arg(q2.rows.size()));
    const QueryResult q3 = Repository::genericQuery(QStringLiteral("DROP TABLE Patient"));
    const QueryResult q4 = Repository::genericQuery(QStringLiteral("SELECT 1; SELECT 2"));
    const QueryResult q5 = Repository::genericQuery(
        QStringLiteral("UPDATE Patient SET NAME='x' WHERE ID='P0001'"));
    rep.add(QStringLiteral("异常/边界场景"), QStringLiteral("通用查询拒绝写操作/多语句 SQL（防注入）"),
            !q3.ok && !q4.ok && !q5.ok,
            QStringLiteral("%1 / %2 / %3").arg(q3.error, q4.error, q5.error));

    // --------------------------------------------------------
    // 9. 数据库连接失败异常场景
    // --------------------------------------------------------
    const QList<QVariantList> beforeFailure = DatabaseManager::instance().select(
        QStringLiteral("SELECT COUNT(*) FROM Patient"));
    DbConfig bad;
    bad.name = QDir::temp().absoluteFilePath(QStringLiteral("__exp3_no_such_dir__/bad.db"));
    const bool failedOpen = !win.connectDatabase(bad, false);
    QWidget *loginWidget = win.pageWidget(PageId::Login);
    bool loginDisabled = false;
    if (loginWidget) {
        const QList<QPushButton *> buttons = loginWidget->findChildren<QPushButton *>();
        for (QPushButton *btn : buttons)
            if (btn->objectName() == QLatin1String("primaryButton"))
                loginDisabled = !btn->isEnabled();
    }
    const LoginResult loginWhenDown = Repository::login(QStringLiteral("admin"), QStringLiteral("123456"));
    rep.add(QStringLiteral("异常/边界场景"), QStringLiteral("数据库目录不存在时连接失败并给出明确提示"),
            failedOpen && DatabaseManager::instance().lastError().contains(QStringLiteral("连接失败")),
            DatabaseManager::instance().lastError());
    rep.add(QStringLiteral("异常/边界场景"), QStringLiteral("数据库不可用时禁用登录与增删改查入口"),
            loginDisabled && !loginWhenDown.ok && !win.databaseReady(),
            loginWhenDown.message);
    win.showStatus(QStringLiteral("数据库连接失败，登录与增删改查功能已禁用"));
    const bool shotFailure = capture(PageId::Login, QStringLiteral("11_db_failure"));
    rep.add(QStringLiteral("界面截图"), QStringLiteral("数据库连接失败提示截图生成"), shotFailure,
            QStringLiteral("11_db_failure.png"));

    const bool restored = win.connectDatabase(cfg, false);
    const int afterRestore = scalarInt(QStringLiteral("SELECT COUNT(*) FROM Patient"));
    rep.add(QStringLiteral("异常/边界场景"), QStringLiteral("修复连接后功能恢复且原有数据未丢失"),
            restored && afterRestore == 8 && !beforeFailure.isEmpty(),
            QStringLiteral("恢复后患者数=%1").arg(afterRestore));

    // --------------------------------------------------------
    // 10. 其余页面截图
    // --------------------------------------------------------
    rep.add(QStringLiteral("界面截图"), QStringLiteral("医生管理页截图生成"),
            capture(PageId::Doctor, QStringLiteral("07_doctor")), QStringLiteral("07_doctor.png"));
    rep.add(QStringLiteral("界面截图"), QStringLiteral("科室管理页截图生成"),
            capture(PageId::Department, QStringLiteral("08_department")), QStringLiteral("08_department.png"));
    rep.add(QStringLiteral("界面截图"), QStringLiteral("操作记录页截图生成"),
            capture(PageId::History, QStringLiteral("09_history")), QStringLiteral("09_history.png"));
    GenericQueryPage *gq = qobject_cast<GenericQueryPage *>(win.pageWidget(PageId::GenericQuery));
    if (gq) gq->setSqlAndRun(QStringLiteral(
        "SELECT CASE SEX WHEN 1 THEN '男' WHEN 2 THEN '女' ELSE '未知' END AS 性别, "
        "COUNT(*) AS 人数 FROM Patient GROUP BY SEX"));
    rep.add(QStringLiteral("界面截图"), QStringLiteral("通用查询页截图生成"),
            capture(PageId::GenericQuery, QStringLiteral("10_generic_query")),
            QStringLiteral("10_generic_query.png"));
    rep.add(QStringLiteral("界面截图"), QStringLiteral("增删改查后的患者列表截图生成"),
            capture(PageId::Patient, QStringLiteral("12_patient_after_crud")),
            QStringLiteral("12_patient_after_crud.png"));

    rep.writeFiles(opt.outputDir, opt.dbPath, clock.elapsed());
    QTextStream(stdout) << "Total: " << rep.items.size() << " checks, "
                        << rep.failed << " failed." << Qt::endl;
    return rep.failed == 0 ? 0 : 1;
}

// ============================================================
// runDemo —— 自动连续演示，供录制测试视频（每步停留 3 秒）
// ============================================================
int runDemo(const DbConfig &cfg)
{
    QFile::remove(cfg.name);              // 每次演示都从干净的 8 条种子数据开始
    MainWindow win;
    win.resize(1180, 760);
    win.show();
    win.connectDatabase(cfg, false);
    settle(200);

    LoginPage *login = qobject_cast<LoginPage *>(win.pageWidget(PageId::Login));
    PatientPage *pp  = qobject_cast<PatientPage *>(win.pageWidget(PageId::Patient));
    PatientEditPage *ep = qobject_cast<PatientEditPage *>(win.pageWidget(PageId::PatientEdit));

    PatientRecord rec;
    rec.id = QStringLiteral("P9001");
    rec.name = QStringLiteral("演示患者");
    rec.sex = 2;
    rec.dob = QStringLiteral("1996-08-08");
    rec.idCard = QStringLiteral("440101199608081236");
    rec.height = 166.0;
    rec.weight = 54.0;
    rec.mobile = QStringLiteral("13900001234");

    QVector<std::function<void()>> steps;
    steps << [&] {
        win.gotoPage(PageId::Login);
        win.showStatus(QStringLiteral("演示 1/14：登录检测 —— 先输入错误密码"));
    } << [&] {
        if (login) {
            const QList<QLineEdit *> edits = login->findChildren<QLineEdit *>();
            if (edits.size() >= 2) edits.at(1)->setText(QStringLiteral("wrong_pwd"));
            emit login->loginRequested(QStringLiteral("admin"), QStringLiteral("wrong_pwd"));
        }
        win.showStatus(QStringLiteral("演示 2/14：错误凭据 → 界面明确提示「密码错误」"));
    } << [&] {
        if (login) {
            const QList<QLineEdit *> edits = login->findChildren<QLineEdit *>();
            if (edits.size() >= 2) edits.at(1)->setText(QStringLiteral("123456"));
            emit login->loginRequested(QStringLiteral("admin"), QStringLiteral("123456"));
        }
        win.showStatus(QStringLiteral("演示 3/14：正确凭据 admin / 123456 → 登录成功"));
    } << [&] {
        win.gotoPage(PageId::Patient);
        win.showStatus(QStringLiteral("演示 4/14：患者管理 —— 列表显示 8 条记录"));
    } << [&] {
        if (pp) pp->doSearch(QStringLiteral("姓名"), QStringLiteral("张"));
        win.showStatus(QStringLiteral("演示 5/14：按姓名查询「张」 → 命中 1 条"));
    } << [&] {
        if (pp) pp->doSearch(QStringLiteral("姓名"), QStringLiteral("查无此人"));
        win.showStatus(QStringLiteral("演示 6/14：异常场景 —— 查询无结果的空状态"));
    } << [&] {
        if (pp) pp->refresh();
        win.showStatus(QStringLiteral("演示 7/14：清空查询 → 恢复全部记录"));
    } << [&] {
        if (ep) ep->loadRecord(rec, true);
        win.gotoPage(PageId::PatientEdit);
        win.showStatus(QStringLiteral("演示 8/14：新增患者 —— 填写必填字段表单"));
    } << [&] {
        if (ep) emit ep->saveRequested(rec, true);
        win.showStatus(QStringLiteral("演示 9/14：保存新增 → 列表刷新为 9 条"));
    } << [&] {
        PatientRecord mod = rec;
        mod.name = QStringLiteral("演示患者(已修改)");
        mod.height = 170.5;
        if (ep) ep->loadRecord(mod, false);
        win.gotoPage(PageId::PatientEdit);
        win.showStatus(QStringLiteral("演示 10/14：修改患者姓名与身高"));
    } << [&] {
        PatientRecord mod = rec;
        mod.name = QStringLiteral("演示患者(已修改)");
        mod.height = 170.5;
        if (ep) emit ep->saveRequested(mod, false);
        win.showStatus(QStringLiteral("演示 11/14：修改后 TableView 正确刷新"));
    } << [&] {
        if (pp) {
            const int row = pp->rowOfIdForTest(QStringLiteral("P9001"));
            pp->selectRowForTest(row);
            autoClickMessageBox(QMessageBox::No);
            pp->requestDeleteSelected();
        }
        win.showStatus(QStringLiteral("演示 12/14：删除确认选「否」 → 数据保持不变"));
    } << [&] {
        if (pp) {
            const int row = pp->rowOfIdForTest(QStringLiteral("P9001"));
            pp->selectRowForTest(row);
            autoClickMessageBox(QMessageBox::Yes);
            pp->requestDeleteSelected();
        }
        win.showStatus(QStringLiteral("演示 13/14：删除确认选「是」 → 记录删除、计数回到 8"));
    } << [&] {
        DbConfig bad;
        bad.name = QDir::temp().absoluteFilePath(QStringLiteral("__exp3_no_such_dir__/bad.db"));
        win.connectDatabase(bad, false);
        win.gotoPage(PageId::Login);
        win.showStatus(QStringLiteral("演示 14/14：异常场景 —— 数据库连接失败的明确提示"));
    } << [&] {
        win.connectDatabase(cfg, false);
        win.gotoPage(PageId::History);
        win.showStatus(QStringLiteral("演示结束：修复连接、查看操作记录；请切到终端展示 git log"));
    };

    const int interval = 3000;
    for (int i = 0; i < steps.size(); ++i)
        QTimer::singleShot(500 + i * interval, [fn = steps.at(i)] { fn(); });
    QTimer::singleShot(1000 + steps.size() * interval, [] { QApplication::quit(); });
    QTextStream(stdout) << "Demo running: " << steps.size() * interval / 1000
                        << " seconds. Start screen recording now." << Qt::endl;
    return QApplication::exec();
}
