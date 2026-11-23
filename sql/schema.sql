-- ============================================================
-- 实验3  医院诊疗系统 - 用户信息管理
-- 数据库：SQLite（QSQLITE），同时可切换 MySQL / Navicat 设计
-- 参考题目给出的 ER 图，把 text(-1,-1) 调整为合适的长度，
-- 并补充主键、唯一约束、非空约束、检查约束与外键。
-- ============================================================

PRAGMA foreign_keys = ON;

-- 患者表 -------------------------------------------------------
CREATE TABLE IF NOT EXISTS Patient (
    ID               VARCHAR(32)  PRIMARY KEY NOT NULL,   -- 患者编号 P0001
    ID_CARD          VARCHAR(18)  UNIQUE,                 -- 身份证，允许为空但不允许重复
    NAME             VARCHAR(40)  NOT NULL,               -- 姓名（必填）
    SEX              INTEGER      NOT NULL DEFAULT 0,     -- 0未知 1男 2女
    DOB              DATE,                                -- 出生日期 yyyy-MM-dd
    HEIGHT           REAL         CHECK (HEIGHT IS NULL OR HEIGHT BETWEEN 0 AND 300),
    WEIGHT           REAL         CHECK (WEIGHT IS NULL OR WEIGHT BETWEEN 0 AND 500),
    MOBILEPHONE      VARCHAR(20),                         -- 手机号
    AGE              INTEGER      CHECK (AGE IS NULL OR AGE BETWEEN 0 AND 150),
    CREATEDTIMESTAMP DATETIME     NOT NULL DEFAULT CURRENT_TIMESTAMP
);

-- 用户表（登录） -----------------------------------------------
-- PASSWORD 存 SHA-256 十六进制摘要，不存明文；见 README 中的对照表
CREATE TABLE IF NOT EXISTS User (
    ID       VARCHAR(32) PRIMARY KEY NOT NULL,
    FULLNAME VARCHAR(40) NOT NULL,
    USERNAME VARCHAR(40) NOT NULL UNIQUE,
    PASSWORD VARCHAR(64) NOT NULL
);

-- 科室表（选做） -----------------------------------------------
CREATE TABLE IF NOT EXISTS Department (
    ID   VARCHAR(32) PRIMARY KEY NOT NULL,
    NAME VARCHAR(60) NOT NULL UNIQUE
);

-- 医生表（选做） -----------------------------------------------
CREATE TABLE IF NOT EXISTS Doctor (
    ID            VARCHAR(32) PRIMARY KEY NOT NULL,
    EMPLOYEENO    VARCHAR(40) NOT NULL UNIQUE,
    NAME          VARCHAR(40) NOT NULL,
    DEPARTMENT_ID VARCHAR(32),
    FOREIGN KEY (DEPARTMENT_ID) REFERENCES Department(ID)
);

-- 操作记录表（选做） -------------------------------------------
CREATE TABLE IF NOT EXISTS History (
    ID        INTEGER      PRIMARY KEY AUTOINCREMENT,
    USER_ID   VARCHAR(32),
    EVENT     VARCHAR(255) NOT NULL,
    TIMESTAMP DATETIME     NOT NULL DEFAULT (datetime('now','localtime')),
    FOREIGN KEY (USER_ID) REFERENCES User(ID)
);

CREATE INDEX IF NOT EXISTS idx_patient_name  ON Patient(NAME);
CREATE INDEX IF NOT EXISTS idx_history_time ON History(TIMESTAMP);
CREATE INDEX IF NOT EXISTS idx_doctor_dept  ON Doctor(DEPARTMENT_ID);
