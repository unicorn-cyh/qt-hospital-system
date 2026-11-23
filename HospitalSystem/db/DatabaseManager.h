// ============================================================
// DatabaseManager.h
// 单例数据库连接管理（参考资料中的 Singleton 设计模式）
// 负责：连接/断开、建表与种子数据初始化、参数化通用查询、错误描述
// ============================================================
#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QVariant>
#include <QVariantList>
#include <QList>

// 连接配置：默认 QSQLITE，可切换 QMYSQL / QODBC 以配合 Navicat 设计的库
struct DbConfig
{
    QString driver = QStringLiteral("QSQLITE");
    QString name;                 // SQLite: 文件路径；MySQL: 数据库名
    QString host = QStringLiteral("127.0.0.1");
    int     port = 3306;
    QString user;
    QString password;
    QString connectionName = QStringLiteral("hospital_conn");

    QString describe() const;
};

class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    static DatabaseManager &instance();
    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    // 打开连接。失败时 error 返回可直接展示给用户的明确原因
    bool open(const DbConfig &cfg, QString *error = nullptr);
    void close();
    bool isOpen() const;
    QSqlDatabase db() const;
    QString lastError() const { return m_lastError; }
    DbConfig config() const { return m_cfg; }

    // 首次运行建表 + 导入种子数据；已有数据则跳过，不覆盖用户数据
    bool initialize(QString *error = nullptr);

    // ---- 基于 QSqlQuery 的通用查询接口（全部使用占位符绑定，杜绝拼接注入）----
    // 执行 SELECT，返回行列组成的二维结果
    QList<QVariantList> select(const QString &sql,
                               const QVariantList &params = {},
                               QString *error = nullptr);
    // 执行 INSERT / UPDATE / DELETE，返回是否成功
    bool execute(const QString &sql,
                 const QVariantList &params = {},
                 QString *error = nullptr);
    // 取单值（COUNT / MAX 等）
    QVariant scalar(const QString &sql,
                    const QVariantList &params = {},
                    QString *error = nullptr);
    // 事务辅助
    bool beginTransaction(QString *error = nullptr);
    bool commit(QString *error = nullptr);
    bool rollback(QString *error = nullptr);

signals:
    void connectionStateChanged(bool ok, const QString &message);

private:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;

    bool runSqlScript(const QString &resourcePath, QString *error);
    static QString humanError(const QString &context, const QString &detail);

    DbConfig m_cfg;
    QString  m_lastError;
    bool     m_open = false;
};
