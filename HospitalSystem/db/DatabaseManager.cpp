// ============================================================
// DatabaseManager.cpp
// ============================================================
#include "DatabaseManager.h"

#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QTextStream>
#include <QVariant>

QString DbConfig::describe() const
{
    if (driver == QLatin1String("QSQLITE"))
        return QStringLiteral("SQLite 文件：%1").arg(name);
    return QStringLiteral("%1 / %2@%3:%4 / %5")
        .arg(driver, name, host, QString::number(port), user);
}

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent) {}

DatabaseManager::~DatabaseManager() { close(); }

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager s_instance;
    return s_instance;
}

QString DatabaseManager::humanError(const QString &context, const QString &detail)
{
    QString msg = context;
    if (!detail.trimmed().isEmpty())
        msg += QStringLiteral("（%1）").arg(detail.trimmed());
    return msg;
}

void DatabaseManager::close()
{
    const QString conn = m_cfg.connectionName;
    if (QSqlDatabase::contains(conn)) {
        {
            QSqlDatabase d = QSqlDatabase::database(conn, false);
            if (d.isOpen())
                d.close();
        }
        QSqlDatabase::removeDatabase(conn);
    }
    m_open = false;
}

QSqlDatabase DatabaseManager::db() const
{
    return QSqlDatabase::database(m_cfg.connectionName, false);
}

bool DatabaseManager::isOpen() const
{
    return m_open && QSqlDatabase::contains(m_cfg.connectionName)
           && QSqlDatabase::database(m_cfg.connectionName, false).isOpen();
}

bool DatabaseManager::open(const DbConfig &cfg, QString *error)
{
    close();
    m_cfg = cfg;
    m_open = false;

    auto fail = [this, error](const QString &msg) -> bool {
        m_lastError = msg;
        if (error) *error = msg;
        emit connectionStateChanged(false, msg);
        return false;
    };

    if (!QSqlDatabase::isDriverAvailable(cfg.driver))
        return fail(QStringLiteral("数据库连接失败：Qt 未提供 %1 驱动，请检查 Qt SQL 插件或改用 QSQLITE。").arg(cfg.driver));

    if (cfg.driver == QLatin1String("QSQLITE")) {
        if (cfg.name.trimmed().isEmpty())
            return fail(QStringLiteral("数据库连接失败：数据库文件路径为空。"));
        QFileInfo fi(cfg.name);
        if (!fi.dir().exists())
            return fail(QStringLiteral("数据库连接失败：目录不存在或不可访问 [%1]。请检查路径后重试。")
                        .arg(fi.dir().absolutePath()));
        if (fi.exists() && !fi.isWritable())
            return fail(QStringLiteral("数据库连接失败：数据库文件只读 [%1]。").arg(cfg.name));
    }

    QSqlDatabase d = QSqlDatabase::addDatabase(cfg.driver, cfg.connectionName);
    if (cfg.driver == QLatin1String("QSQLITE")) {
        d.setDatabaseName(cfg.name);
    } else {
        d.setDatabaseName(cfg.name);
        d.setHostName(cfg.host);
        d.setPort(cfg.port);
        d.setUserName(cfg.user);
        d.setPassword(cfg.password);
    }

    if (!d.open()) {
        const QString detail = d.lastError().text();
        QSqlDatabase::removeDatabase(cfg.connectionName);
        return fail(humanError(QStringLiteral("数据库连接失败：无法打开 %1，请检查配置、服务状态与访问权限。")
                               .arg(cfg.describe()), detail));
    }

    // 连通性探测：确认连接确实可用，而不是仅仅 isOpen() 为真
    QSqlQuery probe(d);
    if (!probe.exec(QStringLiteral("SELECT 1")) || !probe.next()) {
        const QString detail = probe.lastError().text();
        d.close();
        QSqlDatabase::removeDatabase(cfg.connectionName);
        return fail(humanError(QStringLiteral("数据库连接失败：连接探测未通过。"), detail));
    }

    if (cfg.driver == QLatin1String("QSQLITE")) {
        QSqlQuery fk(d);
        fk.exec(QStringLiteral("PRAGMA foreign_keys = ON"));   // 启用外键约束
    }

    m_open = true;
    m_lastError.clear();
    emit connectionStateChanged(true, QStringLiteral("数据库连接成功：%1").arg(cfg.describe()));
    if (error) error->clear();
    return true;
}

bool DatabaseManager::runSqlScript(const QString &resourcePath, QString *error)
{
    QFile f(resourcePath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_lastError = QStringLiteral("无法读取 SQL 脚本：%1").arg(resourcePath);
        if (error) *error = m_lastError;
        return false;
    }

    QTextStream in(&f);
    in.setEncoding(QStringConverter::Utf8);
    QString statement;
    QSqlDatabase d = db();
    int executed = 0;

    while (!in.atEnd()) {
        const QString line = in.readLine();
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QLatin1String("--")))
            continue;
        statement += line + QLatin1Char('\n');
        if (trimmed.endsWith(QLatin1Char(';'))) {
            QSqlQuery q(d);
            if (!q.exec(statement)) {
                m_lastError = humanError(QStringLiteral("初始化数据库失败，执行 SQL 出错"), q.lastError().text());
                if (error) *error = m_lastError;
                return false;
            }
            ++executed;
            statement.clear();
        }
    }
    if (!statement.trimmed().isEmpty()) {
        QSqlQuery q(d);
        if (!q.exec(statement)) {
            m_lastError = humanError(QStringLiteral("初始化数据库失败，执行 SQL 出错"), q.lastError().text());
            if (error) *error = m_lastError;
            return false;
        }
        ++executed;
    }
    return executed > 0;
}

bool DatabaseManager::initialize(QString *error)
{
    if (!isOpen()) {
        m_lastError = QStringLiteral("初始化失败：数据库尚未连接。");
        if (error) *error = m_lastError;
        return false;
    }
    if (!runSqlScript(QStringLiteral(":/sql/schema.sql"), error))
        return false;

    // 已有数据时不重复导入种子，避免覆盖学生自己的实验结果
    QVariant cnt = scalar(QStringLiteral("SELECT COUNT(*) FROM User"));
    if (cnt.isValid() && cnt.toInt() == 0) {
        if (!runSqlScript(QStringLiteral(":/sql/seed.sql"), error))
            return false;
    }
    if (error) error->clear();
    return true;
}

QList<QVariantList> DatabaseManager::select(const QString &sql,
                                            const QVariantList &params,
                                            QString *error)
{
    QList<QVariantList> rows;
    if (!isOpen()) {
        m_lastError = QStringLiteral("查询失败：数据库未连接。");
        if (error) *error = m_lastError;
        return rows;
    }
    QSqlQuery q(db());
    if (!q.prepare(sql)) {
        m_lastError = humanError(QStringLiteral("查询失败：SQL 预处理错误"), q.lastError().text());
        if (error) *error = m_lastError;
        return rows;
    }
    for (const QVariant &v : params)
        q.addBindValue(v);
    if (!q.exec()) {
        m_lastError = humanError(QStringLiteral("查询失败：SQL 执行错误"), q.lastError().text());
        if (error) *error = m_lastError;
        return rows;
    }
    const int cols = q.record().count();
    while (q.next()) {
        QVariantList row;
        row.reserve(cols);
        for (int i = 0; i < cols; ++i)
            row.append(q.value(i));
        rows.append(row);
    }
    if (error) error->clear();
    return rows;
}

bool DatabaseManager::execute(const QString &sql,
                              const QVariantList &params,
                              QString *error)
{
    if (!isOpen()) {
        m_lastError = QStringLiteral("操作失败：数据库未连接。");
        if (error) *error = m_lastError;
        return false;
    }
    QSqlQuery q(db());
    if (!q.prepare(sql)) {
        m_lastError = humanError(QStringLiteral("操作失败：SQL 预处理错误"), q.lastError().text());
        if (error) *error = m_lastError;
        return false;
    }
    for (const QVariant &v : params)
        q.addBindValue(v);
    if (!q.exec()) {
        m_lastError = humanError(QStringLiteral("操作失败：SQL 执行错误"), q.lastError().text());
        if (error) *error = m_lastError;
        return false;
    }
    if (error) error->clear();
    return true;
}

QVariant DatabaseManager::scalar(const QString &sql,
                                 const QVariantList &params,
                                 QString *error)
{
    const QList<QVariantList> rows = select(sql, params, error);
    if (rows.isEmpty() || rows.first().isEmpty())
        return QVariant();
    return rows.first().first();
}

bool DatabaseManager::beginTransaction(QString *error)
{
    if (!db().transaction()) {
        m_lastError = humanError(QStringLiteral("开启事务失败"), db().lastError().text());
        if (error) *error = m_lastError;
        return false;
    }
    return true;
}

bool DatabaseManager::commit(QString *error)
{
    if (!db().commit()) {
        m_lastError = humanError(QStringLiteral("提交事务失败"), db().lastError().text());
        if (error) *error = m_lastError;
        return false;
    }
    return true;
}

bool DatabaseManager::rollback(QString *error)
{
    if (!db().rollback()) {
        m_lastError = humanError(QStringLiteral("回滚事务失败"), db().lastError().text());
        if (error) *error = m_lastError;
        return false;
    }
    return true;
}
