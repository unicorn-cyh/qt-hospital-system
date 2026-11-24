# 实验三　QtSQL 数据库模块与 View-Model 结构的使用

> 医院诊疗系统 · 用户信息管理应用
> 课程：Qt 应用程序开发　|　姓名：陈奕宏　学号：2024414290204　班级：24软卓2班
> 开发环境：Qt 6.11.2 + MinGW 13.1.0（64 位）+ Windows 11；兼容题目要求的 Qt 6.7.3

---

## 一、功能一览（对照实验要求）

| 实验要求 | 实现方式 |
| --- | --- |
| 采用 MVC 模式分离数据处理与界面 | `db/`（Model 数据访问）、`model/`（Qt SQL Model）、`view/`（界面）、`MainWindow` 作 Controller；View 不直接写 SQL |
| 理解 View/Model 框架、QStackedWidget | `QStackedWidget` 管理 8 个页面，导航历史栈实现「返回」；`QSqlTableModel` / `QAbstractTableModel` 与 `QTableView` 绑定 |
| 掌握 Qt SQL 模块的连接与查询 | `DatabaseManager` 单例（参考资料的 Singleton 模式），QSQLITE 驱动，连接失败有明确提示，可用「连接设置」切换 QMYSQL/QODBC |
| TableView + 自定义代理完成编辑 | `SexDelegate`（下拉）、`DateDelegate`（日期）、`NumberDelegate`（数值范围）、`ValidatedTextDelegate`（正则）、`ReadOnlyDelegate`（主键/时间） |
| 代码化方法添加控件、定制工具栏 | 全部界面纯 C++ 代码构建（无 `.ui`）；主工具栏用 `addAction` / `addWidget` 代码化添加返回、标题、用户、数据库状态、连接设置、重试、退出、关于 |
| QSqlQuery 实现通用查询 | `Repository::searchPatientIds` 用参数化 `LIKE ? ESCAPE '\'` 做多字段模糊查询；「通用查询 SQL」页支持任意只读 SELECT 并显示行列结果 |
| 支持用户登录检测 | `Repository::login` 区分「用户名不存在 / 密码错误 / 空凭据 / 数据库不可用」，口令存 SHA-256 摘要，支持注册 |
| 患者信息列表显示、查询、增、删、改 | 患者页完整 CRUD；新增/修改走表单页，表格内也可双击编辑后批量提交 |
| 界面显示开发者学号姓名 | 登录页、欢迎页、各功能页、状态栏、关于对话框均显示「陈奕宏 2024414290204」 |
| 医生 / 科室管理（选做） | `DoctorPage` / `DepartmentPage`，含科室外键引用完整性校验 |
| 用户操作记录保存和查询（选做） | `History` 表 + `HistoryPage`；登录、查询、增删改均写入日志，可按关键字检索 |
| 数据完整性与操作闭环 | 见下文第五节 |

## 二、目录结构

```text
实验3/
├─ HospitalSystem/                 主工程（qmake）
│  ├─ HospitalSystem.pro           Qt 6 工程文件：QT += core gui widgets sql
│  ├─ sql.qrc                      把 sql/*.sql 嵌入可执行文件，运行时自动建表
│  ├─ main.cpp                     程序入口 / 命令行参数 / 中文字体兜底
│  ├─ db/
│  │  ├─ DatabaseManager.h/.cpp   单例连接管理、建表、种子数据、QSqlQuery 通用执行、事务
│  │  └─ Repository.h/.cpp        五张表的 DAO、字段校验、登录、日志、通用查询白名单
│  ├─ model/
│  │  ├─ PatientModel.h/.cpp      QSqlTableModel 子类（中文表头/性别显示/只读列）+ GenericQueryModel
│  │  └─ Delegates.h/.cpp         5 个自定义 QStyledItemDelegate
│  ├─ view/
│  │  ├─ MainWindow.h/.cpp        Controller：页面调度、代码化工具栏、状态栏、连接状态
│  │  ├─ PageIds.h                页面枚举与开发者信息常量
│  │  ├─ LoginPage / WelcomePage / PatientPage / PatientEditPage
│  │  └─ ManagePages.h/.cpp       医生/科室/操作记录/通用查询页 + 3 个对话框
│  ├─ util/SelfTest.h/.cpp        自动验证 46 项 + 生成界面截图
│  └─ tests/                      QtTest 子工程：28 个单元测试用例（见 tests/README.md）
├─ sql/
│  ├─ schema.sql                   建表脚本（可用 Navicat 直接执行）
│  └─ seed.sql                     初始数据（3 用户 / 4 科室 / 4 医生 / 8 患者）
├─ data/                           运行时数据库（ hospital.db / selftest.db，自动创建）
├─ docs/
│  ├─ screenshots/                 12 张界面截图（--selftest 自动生成）
│  ├─ 验证日志.txt                 46 项验证的逐项记录
│  ├─ 测试场景结果.md              测试场景表格（可直接用于实验报告）
│  ├─ AI辅助开发记录.md            代表性 AI 辅助过程（问题→提示词→方案→验证→修改）
│  ├─ 单元测试日志.txt             28 项 QtTest 单元测试输出
│  └─ 录屏指引.md                  测试视频录制步骤
└─ README.md                       本文件
```

## 三、构建与运行

### Qt Creator（推荐）

打开 `HospitalSystem/HospitalSystem.pro`，选择 `Desktop Qt 6.x MinGW 64-bit` Kit，构建并运行。

### 命令行

```bat
set PATH=D:\develop\Qt\6.11.2\mingw_64\bin;D:\develop\Qt\Tools\mingw1310_64\bin;%PATH%
cd HospitalSystem
mkdir build && cd build
qmake ..\HospitalSystem.pro
mingw32-make -j4
release\HospitalSystem.exe
```

首次运行会自动在 `data/hospital.db` 建表并导入种子数据，**无需手工配置数据库或安装服务**。
若要在 Navicat 中查看/设计，用 Navicat for SQLite 打开该 `.db` 文件即可；也可执行 `sql/schema.sql` 在 MySQL 中建库，
再通过工具栏「连接设置」切换到 `QMYSQL` 并填写主机/端口/用户名/密码。

### 单元测试

```bat
cd HospitalSystem\tests
mkdir build && cd build
qmake ..\tests.pro
mingw32-make -j4
release\tst_repository.exe            :: 28 项单元测试
```

### 命令行参数

| 参数 | 作用 |
| --- | --- |
| `--db <path>` | 指定 SQLite 数据库文件路径 |
| `--selftest --out <dir>` | 自动执行 46 项验证并生成界面截图与日志（返回 0 表示全通过） |
| `--demo` | 自动连续演示登录、查询、新增、修改、删除、刷新与异常场景（45 秒），供录制测试视频 |
| `--offscreen` | 使用 Qt offscreen 平台（无桌面环境时） |

默认演示账号：`admin / 123456`（另有 `doctor / 888888`、`test / abc123`）。
口令以 SHA-256 摘要存库，`sql/seed.sql` 中给出了明文与摘要对照。

## 四、数据库设计（参考题目 ER 图，字段长度已调整）

| 表 | 字段 | 说明 |
| --- | --- | --- |
| `Patient` | `ID VARCHAR(32) PK`、`ID_CARD VARCHAR(18) UNIQUE`、`NAME VARCHAR(40) NOT NULL`、`SEX INTEGER`、`DOB DATE`、`HEIGHT REAL`、`WEIGHT REAL`、`MOBILEPHONE VARCHAR(20)`、`AGE INTEGER`、`CREATEDTIMESTAMP DATETIME` | 患者主表，含 CHECK 身高 0~300、体重 0~500、年龄 0~150 |
| `User` | `ID VARCHAR(32) PK`、`FULLNAME VARCHAR(40)`、`USERNAME VARCHAR(40) UNIQUE NOT NULL`、`PASSWORD VARCHAR(64)` | 登录用户，口令存 SHA-256 hex |
| `Department` | `ID VARCHAR(32) PK`、`NAME VARCHAR(60) UNIQUE NOT NULL` | 科室（选做） |
| `Doctor` | `ID VARCHAR(32) PK`、`EMPLOYEENO VARCHAR(40) UNIQUE`、`NAME VARCHAR(40)`、`DEPARTMENT_ID VARCHAR(32) FK→Department.ID` | 医生（选做），外键保证引用完整性 |
| `History` | `ID INTEGER PK AUTOINCREMENT`、`USER_ID VARCHAR(32) FK→User.ID`、`EVENT VARCHAR(255)`、`TIMESTAMP DATETIME` | 操作日志（选做） |

连接后执行 `PRAGMA foreign_keys = ON` 启用外键。建表 SQL 同时嵌入 `.qrc`，保证 exe 独立运行。

## 五、数据完整性与异常闭环（题目要求逐条落实）

| 要求 | 实现与验证 |
| --- | --- |
| 数据库连接失败有明确提示 | 顶部红色横幅 + 弹窗 + 工具栏状态灯 + 登录页禁用；提供「连接设置 / 重试连接」修复入口；自动验证第 38、39、41 项 |
| 登录区分正确与错误凭据 | 分别提示「用户名不存在」「密码错误（用户名正确）」「不能为空」；自动验证第 4~7 项 |
| 新增检查必要字段 | 编号、姓名必填；身份证 18 位且唯一；手机号 11 位；身高/体重/年龄范围；重复主键拒绝；自动验证第 16~22 项 |
| 修改后 TableView 正确刷新 | `onSavePatient` 与 `onSaveTableEdits` 均调用 `select()` 重新查询；自动验证第 26 项（走完整 UI 链路） |
| 删除操作进行确认 | `QMessageBox::question` 显示待删除编号/姓名/身份证，选「否」不改动数据；自动验证第 29、30 项 |
| 查询无结果界面状态合理 | 表格显示空状态提示条，不残留旧数据、不报错；自动验证第 13 项 |
| 连续增删改查后库表一致 | DAO 写操作用事务包裹「数据 + 操作日志」，失败回滚；最终比对库内 `COUNT(*)`、DAO 计数、视图行数及逐行 ID；自动验证第 31 项 |

## 六、自动验证结果

验证分两层：**QtTest 单元测试**（28 项，毫秒级）与 **`--selftest` 集成验证**（46 项，走完整 UI 链路）。

```
HospitalSystem/tests/build/release/tst_repository.exe
→ Totals: 28 passed, 0 failed, 0 skipped.

HospitalSystem.exe --selftest --out docs
→ Total: 46 checks, 0 failed.
```

集成层覆盖：连接与建表、登录凭据、多字段模糊查询、查询无结果、缺失/重复/非法数据、修改刷新、
表格代理编辑提交与回滚、删除确认两条路径、连续 CRUD 一致性、操作日志、外键约束、
通用查询 SQL 注入防护、数据库连接失败与恢复，以及 12 张界面截图。
单元层覆盖：连接失败文案、种子数据幂等、登录四分支、六类字段校验、`LIKE` 转义与四列命中、
增删改与日志同事务、通用查询白名单与参数绑定。
详见 `docs/验证日志.txt`、`docs/测试场景结果.md`、`docs/单元测试日志.txt`。

## 七、代表性 AI 辅助开发过程

见 `docs/AI辅助开发记录.md`：记录了「多字段模糊查询的占位符绑定」这一问题从
提示词、AI 方案、运行验证、发现问题到自己修改的完整闭环。

## 八、Git 提交历史

按实验步骤分阶段提交，可用 `git log --oneline --graph` 查看；报告中的「Github 日志」章节即取自该历史。

## 九、实验报告

`实验3-QtSQL数据库模块与View-Model结构的使用-实验报告-陈奕宏-2024414290204.docx` 由
`_tools/make_report.py` 直接以学院模板为底稿生成：保留模板封面表与整行任务书，
正文按实验二报告建立的规范排版（黑体加粗标题 + 2F5597 下边框、宋体 10.5pt 首行缩进、
灰底 Consolas 代码块、宋体 9pt 灰色图题、固定列宽表格）。共 9 章、7 张内容表 + 18 段代码块、12 张图，
32 页 PDF 预览见 `docs/实验报告预览.pdf`。

## 十、说明

- 测试视频需按 `docs/录屏指引.md` 用录屏软件录制并作为附件提交；执行 `HospitalSystem.exe --demo` 会每 3 秒自动演示一步（共 14 步），连续展示登录、查询、新增、修改、删除确认、刷新、操作记录与数据库连接失败异常，录屏时无需手动点击。
- 界面全部采用代码化方式构建，未使用 `.ui` 文件；所有中文源码保存为 UTF-8。
