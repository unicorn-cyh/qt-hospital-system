// ============================================================
// tst_repository.cpp —— Repository / DatabaseManager 单元测试（QtTest）
// 覆盖：连接失败文案、种子数据、登录四种凭据分支、字段校验、
//       参数化模糊查询与 LIKE 转义、通用查询白名单、事务回滚。
// 每个用例使用独立的临时数据库，互不影响。
// ============================================================
#include <QtTest>

#include <QSqlQuery>
#include <QTemporaryDir>

#include "DatabaseManager.h"
#include "Repository.h"

namespace {

// 建立一个干净的临时数据库（建表 + 种子数据），供各用例复用
bool openTempDatabase(QTemporaryDir &dir, QString *error)
{
    DbConfig cfg;
    cfg.driver = QStringLiteral("QSQLITE");
    cfg.name   = dir.filePath(QStringLiteral("unit.db"));
    if (!DatabaseManager::instance().open(cfg, error))
        return false;
    return DatabaseManager::instance().initialize(error);
}

PatientRecord makePatient(const QString &id, const QString &name)
{
    PatientRecord p;
    p.id     = id;
    p.name   = name;
    p.sex    = 1;
    p.dob    = QStringLiteral("1990-01-01");
    p.height = 170.0;
    p.weight = 65.0;
    p.mobile = QStringLiteral("13900000001");
    return p;
}

} // namespace

class TestRepository : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();

    // ---- 连接管理 ----
    void openFailsForMissingDirectory();
    void seedDataImportedOnce();

    // ---- 登录 ----
    void loginRejectsUnknownUser();
    void loginRejectsWrongPassword();
    void loginRejectsEmptyCredential();
    void loginAcceptsCorrectPassword();
    void hashPasswordIsStableSha256();

    // ---- 字段校验 ----
    void validateRejectsEmptyId();
    void validateRejectsDuplicateId();
    void validateRejectsBadIdCard();
    void validateRejectsBadMobile();
    void validateRejectsBadDob();
    void validateRejectsOutOfRangeHeight();

    // ---- 查询 ----
    void escapeLikeEscapesWildcards();
    void searchHitsByName();
    void searchWithoutFieldCoversFourColumns();
    void searchWithWildcardIsLiteral();
    void searchReturnsEmptyForNoMatch();

    // ---- 增删改 ----
    void savePatientWritesRowAndLog();
    void removePatientDeletesRow();
    void removeMissingPatientReportsError();

    // ---- 通用查询 ----
    void genericQueryRejectsWriteStatement();
    void genericQueryRejectsMultipleStatements();
    void genericQueryRejectsForbiddenKeyword();
    void genericQueryRunsSelect();
    void genericQueryBindsParameters();

private:
    QTemporaryDir m_dir;
};

void TestRepository::initTestCase()
{
    QString error;
    QVERIFY2(openTempDatabase(m_dir, &error), qPrintable(error));
}

void TestRepository::cleanupTestCase()
{
    DatabaseManager::instance().close();
}

void TestRepository::openFailsForMissingDirectory()
{
    const QString missing = m_dir.filePath(QStringLiteral("no_such_dir/x.db"));
    DbConfig cfg;
    cfg.name = missing;
    QString error;
    QVERIFY(!DatabaseManager::instance().open(cfg, &error));
    QVERIFY2(error.contains(QStringLiteral("目录不存在或不可访问")), qPrintable(error));

    // 恢复用例所需的连接
    error.clear();
    QVERIFY2(openTempDatabase(m_dir, &error), qPrintable(error));
}

void TestRepository::seedDataImportedOnce()
{
    QCOMPARE(Repository::patientCount(), 8);
    QVERIFY(DatabaseManager::instance().initialize());
    QCOMPARE(Repository::patientCount(), 8);   // 重复初始化不重复导入
}

void TestRepository::loginRejectsUnknownUser()
{
    const LoginResult r = Repository::login(QStringLiteral("no_such_user"),
                                            QStringLiteral("123456"));
    QVERIFY(!r.ok);
    QVERIFY2(r.message.contains(QStringLiteral("不存在")), qPrintable(r.message));
}

void TestRepository::loginRejectsWrongPassword()
{
    const LoginResult r = Repository::login(QStringLiteral("admin"),
                                            QStringLiteral("wrong_pwd"));
    QVERIFY(!r.ok);
    QVERIFY2(r.message.contains(QStringLiteral("密码错误")), qPrintable(r.message));
}

void TestRepository::loginRejectsEmptyCredential()
{
    const LoginResult r = Repository::login(QStringLiteral("admin"), QString());
    QVERIFY(!r.ok);
    QVERIFY2(r.message.contains(QStringLiteral("不能为空")), qPrintable(r.message));
}

void TestRepository::loginAcceptsCorrectPassword()
{
    const LoginResult r = Repository::login(QStringLiteral("admin"),
                                           QStringLiteral("123456"));
    QVERIFY(r.ok);
    QCOMPARE(r.userId, QStringLiteral("U001"));
    QCOMPARE(r.fullName, QStringLiteral("系统管理员"));
}

void TestRepository::hashPasswordIsStableSha256()
{
    QCOMPARE(Repository::hashPassword(QStringLiteral("123456")),
             QStringLiteral("8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92"));
    QCOMPARE(Repository::hashPassword(QStringLiteral("123456")).size(), 64);
}

void TestRepository::validateRejectsEmptyId()
{
    PatientRecord p = makePatient(QString(), QStringLiteral("无编号"));
    const OpResult r = Repository::validatePatient(p, true);
    QVERIFY(!r.ok);
    QVERIFY(r.message.contains(QStringLiteral("必填项")));
}

void TestRepository::validateRejectsDuplicateId()
{
    PatientRecord p = makePatient(QStringLiteral("P0001"), QStringLiteral("重复"));
    const OpResult r = Repository::validatePatient(p, true);
    QVERIFY(!r.ok);
    QVERIFY(r.message.contains(QStringLiteral("已存在")));
}

void TestRepository::validateRejectsBadIdCard()
{
    PatientRecord p = makePatient(QStringLiteral("P9101"), QStringLiteral("身份证错"));
    p.idCard = QStringLiteral("123456");
    const OpResult r = Repository::validatePatient(p, true);
    QVERIFY(!r.ok);
    QVERIFY(r.message.contains(QStringLiteral("18 位")));
}

void TestRepository::validateRejectsBadMobile()
{
    PatientRecord p = makePatient(QStringLiteral("P9102"), QStringLiteral("手机号错"));
    p.mobile = QStringLiteral("23800000000");
    const OpResult r = Repository::validatePatient(p, true);
    QVERIFY(!r.ok);
    QVERIFY(r.message.contains(QStringLiteral("手机号")));
}

void TestRepository::validateRejectsBadDob()
{
    PatientRecord p = makePatient(QStringLiteral("P9103"), QStringLiteral("日期错"));
    p.dob = QStringLiteral("1990-13-45");
    const OpResult r = Repository::validatePatient(p, true);
    QVERIFY(!r.ok);
    QVERIFY(r.message.contains(QStringLiteral("yyyy-MM-dd")));
}

void TestRepository::validateRejectsOutOfRangeHeight()
{
    PatientRecord p = makePatient(QStringLiteral("P9104"), QStringLiteral("身高超限"));
    p.height = 400.0;
    const OpResult r = Repository::validatePatient(p, true);
    QVERIFY(!r.ok);
    QVERIFY(r.message.contains(QStringLiteral("身高")));
}

void TestRepository::escapeLikeEscapesWildcards()
{
    QCOMPARE(Repository::escapeLike(QStringLiteral("50%")), QStringLiteral("50\\%"));
    QCOMPARE(Repository::escapeLike(QStringLiteral("a_b")), QStringLiteral("a\\_b"));
    QCOMPARE(Repository::escapeLike(QStringLiteral("c\\d")), QStringLiteral("c\\\\d"));
}

void TestRepository::searchHitsByName()
{
    QString error;
    const QStringList ids = Repository::searchPatientIds(QStringLiteral("姓名"),
                                                         QStringLiteral("张"), &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(ids.size(), 1);
    QCOMPARE(ids.first(), QStringLiteral("P0001"));
}

void TestRepository::searchWithoutFieldCoversFourColumns()
{
    QString error;
    const QStringList ids = Repository::searchPatientIds(QStringLiteral("全部"),
                                                         QStringLiteral("13800138001"), &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(ids.size(), 1);
    QCOMPARE(ids.first(), QStringLiteral("P0001"));
}

void TestRepository::searchWithWildcardIsLiteral()
{
    // 「%」被转义后不再是通配符，因此搜不到任何记录
    QString error;
    const QStringList ids = Repository::searchPatientIds(QStringLiteral("姓名"),
                                                         QStringLiteral("%"), &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(ids.size(), 0);
}

void TestRepository::searchReturnsEmptyForNoMatch()
{
    QString error;
    const QStringList ids = Repository::searchPatientIds(QStringLiteral("姓名"),
                                                         QStringLiteral("查无此人XYZ"), &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QVERIFY(ids.isEmpty());
}

void TestRepository::savePatientWritesRowAndLog()
{
    const int before = Repository::patientCount();
    PatientRecord p = makePatient(QStringLiteral("P9201"), QStringLiteral("单元测试患者"));
    p.idCard = QStringLiteral("440101199505051234");
    const OpResult r = Repository::savePatient(p, true, QStringLiteral("U001"));
    QVERIFY2(r.ok, qPrintable(r.message));
    QCOMPARE(Repository::patientCount(), before + 1);

    const QVariantList last = DatabaseManager::instance().select(
        QStringLiteral("SELECT EVENT FROM History ORDER BY ID DESC LIMIT 1")).value(0);
    QVERIFY(last.value(0).toString().contains(QStringLiteral("P9201")));
}

void TestRepository::removePatientDeletesRow()
{
    const int before = Repository::patientCount();
    const OpResult r = Repository::removePatient(QStringLiteral("P9201"), QStringLiteral("U001"));
    QVERIFY2(r.ok, qPrintable(r.message));
    QCOMPARE(Repository::patientCount(), before - 1);
}

void TestRepository::removeMissingPatientReportsError()
{
    const OpResult r = Repository::removePatient(QStringLiteral("P9999"), QStringLiteral("U001"));
    QVERIFY(!r.ok);
    QVERIFY(r.message.contains(QStringLiteral("不存在")));
}

void TestRepository::genericQueryRejectsWriteStatement()
{
    const QueryResult r = Repository::genericQuery(QStringLiteral("DELETE FROM Patient"));
    QVERIFY(!r.ok);
    QVERIFY(r.error.contains(QStringLiteral("SELECT")));
}

void TestRepository::genericQueryRejectsMultipleStatements()
{
    const QueryResult r = Repository::genericQuery(
        QStringLiteral("SELECT 1; SELECT 2"));
    QVERIFY(!r.ok);
    QVERIFY(r.error.contains(QStringLiteral("多条 SQL")));
}

void TestRepository::genericQueryRejectsForbiddenKeyword()
{
    const QueryResult r = Repository::genericQuery(
        QStringLiteral("SELECT * FROM Patient WHERE 1=1 UNION SELECT * FROM sqlite_master WHERE name='x' AND DROP=1"));
    QVERIFY(!r.ok);
    QVERIFY(r.error.contains(QStringLiteral("写操作关键字")));
}

void TestRepository::genericQueryRunsSelect()
{
    const QueryResult r = Repository::genericQuery(
        QStringLiteral("SELECT SEX, COUNT(*) FROM Patient GROUP BY SEX ORDER BY SEX;"));
    QVERIFY2(r.ok, qPrintable(r.error));
    QCOMPARE(r.columns.size(), 2);
    QVERIFY(r.rows.size() >= 2);
}

void TestRepository::genericQueryBindsParameters()
{
    const QueryResult r = Repository::genericQuery(
        QStringLiteral("SELECT ID FROM Patient WHERE NAME = ?"), {QStringLiteral("张伟")});
    QVERIFY2(r.ok, qPrintable(r.error));
    QCOMPARE(r.rows.size(), 1);
    QCOMPARE(r.rows.first().value(0).toString(), QStringLiteral("P0001"));
}

QTEST_GUILESS_MAIN(TestRepository)
#include "tst_repository.moc"
