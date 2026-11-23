// ============================================================
// Repository.h
// Model 层的数据访问对象：所有 SQL 集中于此，View 不直接写 SQL
// ============================================================
#pragma once

#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QList>
#include <QMetaType>

struct OpResult
{
    bool    ok = false;
    QString message;
    static OpResult success(const QString &msg = {}) { return OpResult{true, msg}; }
    static OpResult failure(const QString &msg)      { return OpResult{false, msg}; }
};

struct LoginResult
{
    bool    ok = false;
    QString userId;
    QString fullName;
    QString message;
};

struct PatientRecord
{
    QString id;
    QString idCard;
    QString name;
    int     sex = 0;              // 0 未知 / 1 男 / 2 女
    QString dob;                  // yyyy-MM-dd
    double  height = 0.0;
    double  weight = 0.0;
    QString mobile;
    int     age = 0;
    QString created;
};

struct DepartmentRecord
{
    QString id;
    QString name;
};

struct DoctorRecord
{
    QString id;
    QString employeeNo;
    QString name;
    QString departmentId;
    QString departmentName;
};

struct HistoryRecord
{
    int     id = 0;
    QString userId;
    QString event;
    QString timestamp;
};

struct QueryResult
{
    bool         ok = false;
    QStringList  columns;
    QList<QVariantList> rows;
    QString      error;
    QString      sql;
};

class Repository
{
public:
    // ---- 登录 / 用户 ----
    static LoginResult login(const QString &username, const QString &password);
    static OpResult    registerUser(const QString &username,
                                    const QString &fullName,
                                    const QString &password);
    static QString     hashPassword(const QString &plain);

    // ---- 患者：校验 + 增删改查 ----
    static OpResult     validatePatient(const PatientRecord &p, bool creating);
    static OpResult     savePatient(const PatientRecord &p, bool creating,
                                    const QString &operatorId);
    static OpResult     removePatient(const QString &id, const QString &operatorId);
    static bool         patientExists(const QString &id);
    static PatientRecord getPatient(const QString &id);
    static int          patientCount();
    static QString      nextPatientId();

    // 利用 QSqlQuery 做参数化通用查询，返回命中记录的 ID 列表
    static QStringList  searchPatientIds(const QString &field,
                                         const QString &keyword,
                                         QString *error = nullptr);
    static QString      searchSql(const QString &field);
    static QString      escapeLike(const QString &keyword);

    // 面向「通用查询」窗口的只读 SELECT，带白名单校验
    static QueryResult  genericQuery(const QString &sql,
                                     const QVariantList &params = {});

    // ---- 选做：科室 / 医生 ----
    static QList<DepartmentRecord> departments();
    static QList<DoctorRecord>     doctors();
    static OpResult saveDepartment(const DepartmentRecord &d, const QString &operatorId);
    static OpResult removeDepartment(const QString &id, const QString &operatorId);
    static OpResult saveDoctor(const DoctorRecord &d, bool creating, const QString &operatorId);
    static OpResult removeDoctor(const QString &id, const QString &operatorId);

    // ---- 选做：操作记录 ----
    static void log(const QString &userId, const QString &event);
    static QList<HistoryRecord> history(const QString &keyword = {});

private:
    static QString fieldColumn(const QString &field);
};

// 信号/槽中传递的自定义结构体需要声明为元类型
Q_DECLARE_METATYPE(PatientRecord)
Q_DECLARE_METATYPE(LoginResult)
Q_DECLARE_METATYPE(OpResult)
