// ============================================================
// Repository.cpp
// ============================================================
#include "Repository.h"
#include "DatabaseManager.h"

#include <QDate>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QCryptographicHash>

namespace {

bool sameCardUsedByOther(const QString &card, const QString &selfId, QString *otherId)
{
    DatabaseManager &m = DatabaseManager::instance();
    QList<QVariantList> rows = m.select(
        QStringLiteral("SELECT ID FROM Patient WHERE ID_CARD = ? AND ID <> ?"),
        {card, selfId});
    if (!rows.isEmpty()) {
        if (otherId) *otherId = rows.first().first().toString();
        return true;
    }
    return false;
}

bool writeLogInTransaction(const QString &userId, const QString &event)
{
    return DatabaseManager::instance().execute(
        QStringLiteral("INSERT INTO History (USER_ID, EVENT) VALUES (?, ?)"),
        {userId.isEmpty() ? QVariant(QMetaType(QMetaType::QString)) : QVariant(userId), event});
}

} // namespace

QString Repository::hashPassword(const QString &plain)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(plain.toUtf8(), QCryptographicHash::Sha256).toHex());
}

LoginResult Repository::login(const QString &username, const QString &password)
{
    DatabaseManager &m = DatabaseManager::instance();
    if (!m.isOpen())
        return LoginResult{false, {}, {},
                           QStringLiteral("登录失败：数据库未连接，无法校验身份。%1").arg(m.lastError())};
    if (username.trimmed().isEmpty() || password.isEmpty())
        return LoginResult{false, {}, {}, QStringLiteral("登录失败：用户名和密码都不能为空。")};

    const QList<QVariantList> rows = m.select(
        QStringLiteral("SELECT ID, FULLNAME, PASSWORD FROM User WHERE USERNAME = ?"),
        {username.trimmed()});
    if (rows.isEmpty())
        return LoginResult{false, {}, {},
                           QStringLiteral("登录失败：用户名「%1」不存在，请先注册或检查拼写。").arg(username)};
    if (rows.first().size() < 3)
        return LoginResult{false, {}, {}, QStringLiteral("登录失败：用户数据不完整。")};

    const QString stored = rows.first().at(2).toString();
    if (stored != hashPassword(password))
        return LoginResult{false, {}, {},
                           QStringLiteral("登录失败：密码错误（用户名「%1」正确）。剩余尝试请谨慎。").arg(username)};

    const QString uid  = rows.first().at(0).toString();
    const QString name = rows.first().at(1).toString();
    log(uid, QStringLiteral("登录成功：%1").arg(username));
    return LoginResult{true, uid, name,
                       QStringLiteral("登录成功，欢迎 %1！").arg(name)};
}

OpResult Repository::registerUser(const QString &username,
                                  const QString &fullName,
                                  const QString &password)
{
    DatabaseManager &m = DatabaseManager::instance();
    if (!m.isOpen()) return OpResult::failure(QStringLiteral("注册失败：数据库未连接。"));
    if (username.trimmed().isEmpty() || fullName.trimmed().isEmpty() || password.isEmpty())
        return OpResult::failure(QStringLiteral("注册失败：用户名、姓名、密码均为必填项。"));
    if (password.length() < 6)
        return OpResult::failure(QStringLiteral("注册失败：密码长度不能少于 6 位。"));

    QVariant exists = m.scalar(QStringLiteral("SELECT COUNT(*) FROM User WHERE USERNAME = ?"),
                               {username.trimmed()});
    if (exists.toInt() > 0)
        return OpResult::failure(QStringLiteral("注册失败：用户名「%1」已被占用。").arg(username));

    const QString id = QStringLiteral("U%1").arg(
        m.scalar(QStringLiteral("SELECT COUNT(*) FROM User")).toInt() + 1, 3, 10, QLatin1Char('0'));
    if (!m.execute(QStringLiteral("INSERT INTO User (ID, FULLNAME, USERNAME, PASSWORD) VALUES (?,?,?,?)"),
                   {id, fullName.trimmed(), username.trimmed(), hashPassword(password)}))
        return OpResult::failure(m.lastError());
    log(id, QStringLiteral("注册新用户：%1").arg(username));
    return OpResult::success(QStringLiteral("注册成功，请使用新账号登录。"));
}

OpResult Repository::validatePatient(const PatientRecord &p, bool creating)
{
    if (p.id.trimmed().isEmpty())
        return OpResult::failure(QStringLiteral("校验失败：患者编号（ID）为必填项。"));
    if (p.name.trimmed().isEmpty())
        return OpResult::failure(QStringLiteral("校验失败：患者姓名为必填项。"));
    if (creating && patientExists(p.id))
        return OpResult::failure(QStringLiteral("校验失败：患者编号「%1」已存在，不允许重复新增。").arg(p.id));

    if (!p.idCard.trimmed().isEmpty()) {
        static const QRegularExpression re(QStringLiteral("^[0-9]{17}[0-9Xx]$"));
        if (!re.match(p.idCard.trimmed()).hasMatch())
            return OpResult::failure(QStringLiteral("校验失败：身份证号必须为 18 位（最后一位可为 X）。"));
        QString other;
        if (sameCardUsedByOther(p.idCard.trimmed(), p.id, &other))
            return OpResult::failure(QStringLiteral("校验失败：身份证号已被患者「%1」使用，不允许重复。").arg(other));
    }
    if (!p.mobile.trimmed().isEmpty()) {
        static const QRegularExpression re(QStringLiteral("^1[0-9]{10}$"));
        if (!re.match(p.mobile.trimmed()).hasMatch())
            return OpResult::failure(QStringLiteral("校验失败：手机号必须为 1 开头的 11 位数字。"));
    }
    if (!p.dob.trimmed().isEmpty() && !QDate::fromString(p.dob, Qt::ISODate).isValid())
        return OpResult::failure(QStringLiteral("校验失败：出生日期格式应为 yyyy-MM-dd。"));
    if (p.height < 0 || p.height > 300)
        return OpResult::failure(QStringLiteral("校验失败：身高应在 0 ~ 300 cm 之间。"));
    if (p.weight < 0 || p.weight > 500)
        return OpResult::failure(QStringLiteral("校验失败：体重应在 0 ~ 500 kg 之间。"));
    if (p.sex < 0 || p.sex > 2)
        return OpResult::failure(QStringLiteral("校验失败：性别取值不合法。"));
    return OpResult::success();
}

OpResult Repository::savePatient(const PatientRecord &p, bool creating,
                                 const QString &operatorId)
{
    OpResult valid = validatePatient(p, creating);
    if (!valid.ok) return valid;

    DatabaseManager &m = DatabaseManager::instance();
    const int age = QDate::fromString(p.dob, Qt::ISODate).isValid()
                    ? QDate::fromString(p.dob, Qt::ISODate).daysTo(QDate::currentDate()) / 365
                    : p.age;

    QString err;
    if (!m.beginTransaction(&err)) return OpResult::failure(err);

    const QString sql = creating
        ? QStringLiteral("INSERT INTO Patient "
          "(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP) "
          "VALUES (?,?,?,?,?,?,?,?,?,datetime('now','localtime'))")
        : QStringLiteral("UPDATE Patient SET ID_CARD=?, NAME=?, SEX=?, DOB=?, HEIGHT=?, "
          "WEIGHT=?, MOBILEPHONE=?, AGE=? WHERE ID=?");

    QVariantList params;
    if (creating) {
        params = {p.id, p.idCard.trimmed(), p.name.trimmed(), p.sex, p.dob,
                  p.height, p.weight, p.mobile.trimmed(), age};
    } else {
        params = {p.idCard.trimmed(), p.name.trimmed(), p.sex, p.dob,
                  p.height, p.weight, p.mobile.trimmed(), age, p.id};
    }

    bool ok = m.execute(sql, params, &err);
    if (ok)
        ok = writeLogInTransaction(operatorId,
             QStringLiteral("%1患者 %2 %3").arg(creating ? QStringLiteral("新增") : QStringLiteral("修改"),
                                                p.id, p.name.trimmed()));
    if (!ok) {
        if (err.isEmpty()) err = m.lastError();
        m.rollback();
        return OpResult::failure(QStringLiteral("%1失败，已回滚：%2")
                                 .arg(creating ? QStringLiteral("新增") : QStringLiteral("修改"), err));
    }
    if (!m.commit(&err)) {
        m.rollback();
        return OpResult::failure(err);
    }
    return OpResult::success(QStringLiteral("%1患者 %2 成功。")
                             .arg(creating ? QStringLiteral("新增") : QStringLiteral("修改"), p.id));
}

OpResult Repository::removePatient(const QString &id, const QString &operatorId)
{
    DatabaseManager &m = DatabaseManager::instance();
    if (!m.isOpen()) return OpResult::failure(QStringLiteral("删除失败：数据库未连接。"));
    if (!patientExists(id))
        return OpResult::failure(QStringLiteral("删除失败：患者 %1 不存在或已被删除。").arg(id));

    QString err;
    if (!m.beginTransaction(&err)) return OpResult::failure(err);
    PatientRecord p = getPatient(id);
    bool ok = m.execute(QStringLiteral("DELETE FROM Patient WHERE ID = ?"), {id}, &err);
    if (ok)
        ok = writeLogInTransaction(operatorId,
             QStringLiteral("删除患者 %1 %2").arg(id, p.name));
    if (!ok) {
        if (err.isEmpty()) err = m.lastError();
        m.rollback();
        return OpResult::failure(QStringLiteral("删除失败，已回滚：%1").arg(err));
    }
    if (!m.commit(&err)) { m.rollback(); return OpResult::failure(err); }
    return OpResult::success(QStringLiteral("已删除患者 %1 %2。").arg(id, p.name));
}

bool Repository::patientExists(const QString &id)
{
    QVariant v = DatabaseManager::instance().scalar(
        QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID = ?"), {id});
    return v.toInt() > 0;
}

PatientRecord Repository::getPatient(const QString &id)
{
    PatientRecord p;
    const QList<QVariantList> rows = DatabaseManager::instance().select(
        QStringLiteral("SELECT ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
                       "MOBILEPHONE, AGE, CREATEDTIMESTAMP FROM Patient WHERE ID = ?"), {id});
    if (rows.isEmpty()) return p;
    const QVariantList &r = rows.first();
    p.id      = r.value(0).toString();
    p.idCard  = r.value(1).toString();
    p.name    = r.value(2).toString();
    p.sex     = r.value(3).toInt();
    p.dob     = r.value(4).toString();
    p.height  = r.value(5).toDouble();
    p.weight  = r.value(6).toDouble();
    p.mobile  = r.value(7).toString();
    p.age     = r.value(8).toInt();
    p.created = r.value(9).toString();
    return p;
}

int Repository::patientCount()
{
    return DatabaseManager::instance().scalar(QStringLiteral("SELECT COUNT(*) FROM Patient")).toInt();
}

QString Repository::nextPatientId()
{
    const int n = DatabaseManager::instance().scalar(
        QStringLiteral("SELECT COALESCE(MAX(CAST(SUBSTR(ID,2) AS INTEGER)),0) + 1 FROM Patient")).toInt();
    return QStringLiteral("P%1").arg(n, 4, 10, QLatin1Char('0'));
}

QString Repository::fieldColumn(const QString &field)
{
    if (field == QStringLiteral("编号"))   return QStringLiteral("ID");
    if (field == QStringLiteral("姓名"))   return QStringLiteral("NAME");
    if (field == QStringLiteral("身份证")) return QStringLiteral("ID_CARD");
    if (field == QStringLiteral("手机号")) return QStringLiteral("MOBILEPHONE");
    return {};
}

QString Repository::escapeLike(const QString &keyword)
{
    // 把用户输入的通配符转义，避免「%」把查询变成全表扫描
    QString s = keyword;
    s.replace(QLatin1String("\\"), QLatin1String("\\\\"));
    s.replace(QLatin1String("%"),  QLatin1String("\\%"));
    s.replace(QLatin1String("_"),  QLatin1String("\\_"));
    return s;
}

QString Repository::searchSql(const QString &field)
{
    // 统一使用位置占位符 ?，避免同名占位符在不同 Qt/SQLite 版本下绑定次数不一致
    const QString col = fieldColumn(field);
    if (col.isEmpty())
        return QStringLiteral("SELECT ID FROM Patient WHERE "
               "(ID LIKE ? ESCAPE '\\' OR NAME LIKE ? ESCAPE '\\' OR "
               "ID_CARD LIKE ? ESCAPE '\\' OR MOBILEPHONE LIKE ? ESCAPE '\\') "
               "ORDER BY ID");
    return QStringLiteral("SELECT ID FROM Patient WHERE %1 LIKE ? ESCAPE '\\' ORDER BY ID").arg(col);
}

QStringList Repository::searchPatientIds(const QString &field,
                                         const QString &keyword,
                                         QString *error)
{
    QStringList ids;
    DatabaseManager &m = DatabaseManager::instance();
    if (!m.isOpen()) {
        if (error) *error = QStringLiteral("查询失败：数据库未连接。");
        return ids;
    }
    const QString sql = searchSql(field);
    const int binds = fieldColumn(field).isEmpty() ? 4 : 1;
    QVariantList params;
    for (int i = 0; i < binds; ++i)
        params << QStringLiteral("%%1%").arg(escapeLike(keyword.trimmed()));

    const QList<QVariantList> rows = m.select(sql, params, error);
    for (const QVariantList &r : rows)
        ids << r.first().toString();
    return ids;
}

QueryResult Repository::genericQuery(const QString &sql, const QVariantList &params)
{
    QueryResult out;
    out.sql = sql.trimmed();
    const QString upper = out.sql.toUpper();
    // 只读白名单：仅允许 SELECT / WITH 开头的单条语句
    if (!upper.startsWith(QLatin1String("SELECT")) && !upper.startsWith(QLatin1String("WITH"))) {
        out.error = QStringLiteral("通用查询仅允许执行 SELECT 只读语句。");
        return out;
    }
    QString body = out.sql;
    if (body.endsWith(QLatin1Char(';'))) body.chop(1);
    if (body.contains(QLatin1Char(';'))) {
        out.error = QStringLiteral("不允许一次执行多条 SQL 语句。");
        return out;
    }
    static const QStringList forbidden = {
        QStringLiteral("INSERT"), QStringLiteral("UPDATE"), QStringLiteral("DELETE"),
        QStringLiteral("DROP"),   QStringLiteral("ALTER"),  QStringLiteral("CREATE"),
        QStringLiteral("PRAGMA"), QStringLiteral("ATTACH"), QStringLiteral("VACUUM")
    };
    for (const QString &w : forbidden) {
        if (upper.contains(w)) {
            out.error = QStringLiteral("通用查询中检测到写操作关键字 %1，已拒绝执行。").arg(w);
            return out;
        }
    }

    DatabaseManager &m = DatabaseManager::instance();
    if (!m.isOpen()) { out.error = QStringLiteral("数据库未连接。"); return out; }

    QSqlQuery q(m.db());
    if (!q.prepare(body)) {
        out.error = QStringLiteral("SQL 预处理失败：%1").arg(q.lastError().text());
        return out;
    }
    for (const QVariant &v : params) q.addBindValue(v);
    if (!q.exec()) {
        out.error = QStringLiteral("SQL 执行失败：%1").arg(q.lastError().text());
        return out;
    }
    const QSqlRecord rec = q.record();
    for (int i = 0; i < rec.count(); ++i) out.columns << rec.fieldName(i);
    while (q.next()) {
        QVariantList row;
        for (int i = 0; i < rec.count(); ++i) row << q.value(i);
        out.rows << row;
    }
    out.ok = true;
    return out;
}

QList<DepartmentRecord> Repository::departments()
{
    QList<DepartmentRecord> list;
    const QList<QVariantList> rows = DatabaseManager::instance().select(
        QStringLiteral("SELECT ID, NAME FROM Department ORDER BY ID"));
    for (const QVariantList &r : rows)
        list << DepartmentRecord{r.value(0).toString(), r.value(1).toString()};
    return list;
}

QList<DoctorRecord> Repository::doctors()
{
    QList<DoctorRecord> list;
    const QList<QVariantList> rows = DatabaseManager::instance().select(
        QStringLiteral("SELECT d.ID, d.EMPLOYEENO, d.NAME, d.DEPARTMENT_ID, "
                       "COALESCE(p.NAME,'') FROM Doctor d "
                       "LEFT JOIN Department p ON p.ID = d.DEPARTMENT_ID ORDER BY d.ID"));
    for (const QVariantList &r : rows)
        list << DoctorRecord{r.value(0).toString(), r.value(1).toString(), r.value(2).toString(),
                             r.value(3).toString(), r.value(4).toString()};
    return list;
}

OpResult Repository::saveDepartment(const DepartmentRecord &d, const QString &operatorId)
{
    if (d.id.trimmed().isEmpty() || d.name.trimmed().isEmpty())
        return OpResult::failure(QStringLiteral("科室编号与名称均为必填项。"));
    DatabaseManager &m = DatabaseManager::instance();
    QVariant dup = m.scalar(QStringLiteral("SELECT COUNT(*) FROM Department WHERE ID <> ? AND NAME = ?"),
                            {d.id, d.name.trimmed()});
    if (dup.toInt() > 0) return OpResult::failure(QStringLiteral("科室名称「%1」已存在。").arg(d.name));
    if (!m.execute(QStringLiteral("INSERT INTO Department (ID, NAME) VALUES (?, ?) "
                                  "ON CONFLICT(ID) DO UPDATE SET NAME = excluded.NAME"),
                   {d.id, d.name.trimmed()}))
        return OpResult::failure(m.lastError());
    log(operatorId, QStringLiteral("保存科室 %1 %2").arg(d.id, d.name.trimmed()));
    return OpResult::success(QStringLiteral("科室已保存。"));
}

OpResult Repository::removeDepartment(const QString &id, const QString &operatorId)
{
    DatabaseManager &m = DatabaseManager::instance();
    QVariant used = m.scalar(QStringLiteral("SELECT COUNT(*) FROM Doctor WHERE DEPARTMENT_ID = ?"), {id});
    if (used.toInt() > 0)
        return OpResult::failure(QStringLiteral("删除失败：该科室下仍有 %1 名医生，请先调整医生所属科室。")
                                 .arg(used.toInt()));
    if (!m.execute(QStringLiteral("DELETE FROM Department WHERE ID = ?"), {id}))
        return OpResult::failure(m.lastError());
    log(operatorId, QStringLiteral("删除科室 %1").arg(id));
    return OpResult::success(QStringLiteral("科室已删除。"));
}

OpResult Repository::saveDoctor(const DoctorRecord &d, bool creating, const QString &operatorId)
{
    if (d.id.trimmed().isEmpty() || d.employeeNo.trimmed().isEmpty() || d.name.trimmed().isEmpty())
        return OpResult::failure(QStringLiteral("医生编号、工号、姓名均为必填项。"));
    DatabaseManager &m = DatabaseManager::instance();
    if (creating) {
        QVariant c = m.scalar(QStringLiteral("SELECT COUNT(*) FROM Doctor WHERE ID = ?"), {d.id});
        if (c.toInt() > 0) return OpResult::failure(QStringLiteral("医生编号「%1」已存在。").arg(d.id));
    }
    const QString sql = creating
        ? QStringLiteral("INSERT INTO Doctor (ID, EMPLOYEENO, NAME, DEPARTMENT_ID) VALUES (?,?,?,?)")
        : QStringLiteral("UPDATE Doctor SET EMPLOYEENO=?, NAME=?, DEPARTMENT_ID=? WHERE ID=?");
    const QVariantList params = creating
        ? QVariantList{d.id, d.employeeNo, d.name, d.departmentId}
        : QVariantList{d.employeeNo, d.name, d.departmentId, d.id};
    if (!m.execute(sql, params)) return OpResult::failure(m.lastError());
    log(operatorId, QStringLiteral("%1医生 %2 %3")
        .arg(creating ? QStringLiteral("新增") : QStringLiteral("修改"), d.id, d.name));
    return OpResult::success(QStringLiteral("医生信息已保存。"));
}

OpResult Repository::removeDoctor(const QString &id, const QString &operatorId)
{
    if (!DatabaseManager::instance().execute(QStringLiteral("DELETE FROM Doctor WHERE ID = ?"), {id}))
        return OpResult::failure(DatabaseManager::instance().lastError());
    log(operatorId, QStringLiteral("删除医生 %1").arg(id));
    return OpResult::success(QStringLiteral("医生已删除。"));
}

void Repository::log(const QString &userId, const QString &event)
{
    DatabaseManager::instance().execute(
        QStringLiteral("INSERT INTO History (USER_ID, EVENT) VALUES (?, ?)"),
        {userId.isEmpty() ? QVariant(QMetaType(QMetaType::QString)) : QVariant(userId), event});
}

QList<HistoryRecord> Repository::history(const QString &keyword)
{
    QList<HistoryRecord> list;
    const QString sql = keyword.trimmed().isEmpty()
        ? QStringLiteral("SELECT ID, COALESCE(USER_ID,''), EVENT, TIMESTAMP FROM History ORDER BY ID DESC LIMIT 300")
        : QStringLiteral("SELECT ID, COALESCE(USER_ID,''), EVENT, TIMESTAMP FROM History "
                         "WHERE EVENT LIKE ? OR USER_ID LIKE ? OR TIMESTAMP LIKE ? "
                         "ORDER BY ID DESC LIMIT 300");
    const QVariantList params = keyword.trimmed().isEmpty()
        ? QVariantList{}
        : QVariantList{QStringLiteral("%%1%").arg(escapeLike(keyword)),
                       QStringLiteral("%%1%").arg(escapeLike(keyword)),
                       QStringLiteral("%%1%").arg(escapeLike(keyword))};
    const QList<QVariantList> rows = DatabaseManager::instance().select(sql, params);
    for (const QVariantList &r : rows)
        list << HistoryRecord{r.value(0).toInt(), r.value(1).toString(),
                              r.value(2).toString(), r.value(3).toString()};
    return list;
}
