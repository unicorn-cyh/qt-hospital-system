# -*- coding: utf-8 -*-
"""根据学院模板生成实验三实验报告 DOCX。

设计要点：直接以模板 docx 为底稿打开，保留封面信息表与整行任务书（不重建表格），
再逐页追加正文；正文排版完全沿用实验二报告建立的规范：
  - 一级标题：黑体 16pt 加粗 + 2F5597 下边框
  - 二级标题：黑体 13pt 加粗，三级：黑体 11.5pt 加粗
  - 正文：宋体 10.5pt，首行缩进 21pt，行距 1.5
  - 代码块：1×1 表格，灰底 F4F6F8，Consolas 8.5pt
  - 图题：宋体 9pt 灰色，「图 N  说明」（两空格）
"""
import os

from docx import Document
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Pt, RGBColor

ROOT = r"D:\Qt_project\实验3"
TEMPLATE = os.path.join(ROOT, "实验3-QtSQL数据库模块与View-Model结构的使用_2026秋.docx")
OUTPUT = os.path.join(ROOT, "实验3-QtSQL数据库模块与View-Model结构的使用-实验报告-陈奕宏-2024414290204.docx")
SHOTS = os.path.join(ROOT, "docs", "screenshots")

doc = Document(TEMPLATE)

# 模板若在任务书之后还残留全空行，渲染时会变成占满一页的空表格行，先删掉
_cover = doc.tables[0]
while len(_cover.rows) > 5 and all(not c.text.strip() for c in _cover.rows[-1].cells):
    _cover._tbl.remove(_cover.rows[-1]._tr)

# 学号列较窄，缩小字号避免 13 位学号被折成两行
for _p in _cover.rows[1].cells[3].paragraphs:
    for _r in _p.runs:
        _r.font.size = Pt(9)

# 任务书单元格末尾残留约 20 个空段落，会把整张封面表撑出 2 页空白，删掉它们
_task_cell = _cover.rows[4].cells[0]
_paras = _task_cell.paragraphs
_keep = len(_paras)
while _keep > 0 and not _paras[_keep - 1].text.strip():
    _keep -= 1
for _p in _paras[_keep:]:
    _p._p.getparent().remove(_p._p)


# ---------------- 基础样式与辅助函数 ----------------

normal = doc.styles["Normal"]
normal.font.name = "宋体"
normal.font.size = Pt(10.5)
normal.element.rPr.rFonts.set(qn("w:eastAsia"), "宋体")
normal.paragraph_format.line_spacing = 1.5
normal.paragraph_format.space_after = Pt(3)

_fig = [0]


def _run_font(run, name="宋体", size=10.5, bold=False, color=None):
    run.font.name = name
    run.font.size = Pt(size)
    run.font.bold = bold
    run._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), name)
    if color:
        run.font.color.rgb = RGBColor(*color)


def heading(text, level=1):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(14 if level == 1 else (10 if level == 2 else 8))
    p.paragraph_format.space_after = Pt(6)
    p.paragraph_format.keep_with_next = True
    r = p.add_run(text)
    _run_font(r, "黑体", {1: 16, 2: 13, 3: 11.5}.get(level, 11.5), True)
    if level == 1:
        pPr = p._p.get_or_add_pPr()
        borders = OxmlElement("w:pBdr")
        bottom = OxmlElement("w:bottom")
        bottom.set(qn("w:val"), "single")
        bottom.set(qn("w:sz"), "8")
        bottom.set(qn("w:color"), "2F5597")
        borders.append(bottom)
        pPr.append(borders)
    return p


def para(text, indent=True, size=10.5, bold=False, color=None, space_after=4,
         align=None, line_spacing=1.5):
    p = doc.add_paragraph()
    p.paragraph_format.space_after = Pt(space_after)
    p.paragraph_format.line_spacing = line_spacing
    if indent:
        p.paragraph_format.first_line_indent = Pt(21)
    if align is not None:
        p.alignment = align
    r = p.add_run(text)
    _run_font(r, "宋体", size, bold, color)
    return p


def bullet(text, size=10.5):
    p = doc.add_paragraph()
    p.paragraph_format.left_indent = Pt(21)
    p.paragraph_format.first_line_indent = Pt(-10.5)
    p.paragraph_format.space_after = Pt(2)
    r = p.add_run("• " + text)
    _run_font(r, "宋体", size)
    return p


def _shade(cell, color):
    tcPr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), color)
    tcPr.append(shd)


def _table_borders(table, color="BFBFBF"):
    tblPr = table._tbl.tblPr
    borders = OxmlElement("w:tblBorders")
    for edge in ("top", "left", "bottom", "right", "insideH", "insideV"):
        el = OxmlElement("w:" + edge)
        el.set(qn("w:val"), "single")
        el.set(qn("w:sz"), "4")
        el.set(qn("w:color"), color)
        borders.append(el)
    tblPr.append(borders)


def _cell_margins(table, left=80, right=80, top=30, bottom=30):
    tblPr = table._tbl.tblPr
    mar = OxmlElement("w:tblCellMar")
    for name, value in (("left", left), ("right", right), ("top", top), ("bottom", bottom)):
        el = OxmlElement("w:" + name)
        el.set(qn("w:w"), str(value))
        el.set(qn("w:type"), "dxa")
        mar.append(el)
    tblPr.append(mar)


def _rows_no_split(table, header=True):
    for index, row in enumerate(table.rows):
        trPr = row._tr.get_or_add_trPr()
        trPr.append(OxmlElement("w:cantSplit"))
        if header and index == 0:
            trPr.append(OxmlElement("w:tblHeader"))


def code_block(code, keep=True):
    table = doc.add_table(rows=1, cols=1)
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    _table_borders(table)
    _cell_margins(table)
    cell = table.cell(0, 0)
    _shade(cell, "F4F6F8")
    p = cell.paragraphs[0]
    p.paragraph_format.line_spacing = 1.0
    p.paragraph_format.space_before = Pt(3)
    p.paragraph_format.space_after = Pt(3)
    lines = code.strip("\n").splitlines()
    for i, line in enumerate(lines):
        if i:
            p.add_run().add_break()
        r = p.add_run(line if line else " ")
        r.font.name = "Consolas"
        r.font.size = Pt(8.5)
        r._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), "宋体")
    if keep and len(lines) <= 16:
        trPr = table.rows[0]._tr.get_or_add_trPr()
        trPr.append(OxmlElement("w:cantSplit"))
    doc.add_paragraph().paragraph_format.space_after = Pt(0)


def figure(filename, caption, width=13.8):
    path = filename if os.path.isabs(filename) else os.path.join(SHOTS, filename)
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(4)
    p.paragraph_format.space_after = Pt(2)
    p.paragraph_format.keep_with_next = True
    p.add_run().add_picture(path, width=Cm(width))
    _fig[0] += 1
    cap = doc.add_paragraph()
    cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    cap.paragraph_format.space_after = Pt(8)
    r = cap.add_run("图 %d  %s" % (_fig[0], caption))
    _run_font(r, "宋体", 9, False, (0x59, 0x59, 0x59))


def note(text):
    p = doc.add_paragraph()
    p.paragraph_format.left_indent = Pt(14)
    p.paragraph_format.space_after = Pt(4)
    p.paragraph_format.line_spacing = 1.2
    r = p.add_run(text)
    _run_font(r, "楷体", 9.5, False, (0x40, 0x40, 0x40))
    return p


def _fix_table_layout(t, widths):
    """把表格钉成固定布局：Word 里若只说 cell.width 而 tblLayout=autofit，
    列宽会被内容重新分配，这里同时写 tblW / gridCol / tblLayout 三个位置。"""
    total = int(sum(widths) * 567)          # 1 cm ≈ 567 dxa
    tblPr = t._tbl.tblPr
    for tag in ("w:tblW", "w:tblLayout"):
        for el in tblPr.findall(qn(tag)):
            tblPr.remove(el)
    tblW = OxmlElement("w:tblW")
    tblW.set(qn("w:w"), str(total))
    tblW.set(qn("w:type"), "dxa")
    tblPr.append(tblW)
    layout = OxmlElement("w:tblLayout")
    layout.set(qn("w:type"), "fixed")
    tblPr.append(layout)
    for col, w in zip(t._tbl.tblGrid.findall(qn("w:gridCol")), widths):
        col.set(qn("w:w"), str(int(w * 567)))
    for row in t.rows:
        for cell, w in zip(row.cells, widths):
            cell.width = Cm(w)


def table(rows, widths, header_fill="DEEAF6", size=9, align_first_left=True):
    """通用表格：首行为表头（加底色 + 加粗），其余行按 widths 设置列宽。"""
    t = doc.add_table(rows=len(rows), cols=len(rows[0]))
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False
    _table_borders(t)
    _cell_margins(t)
    _rows_no_split(t)
    _fix_table_layout(t, widths)
    for ri, row in enumerate(rows):
        for ci, text in enumerate(row):
            cell = t.rows[ri].cells[ci]
            cell.width = Cm(widths[ci])
            p = cell.paragraphs[0]
            p.paragraph_format.space_after = Pt(0)
            p.paragraph_format.line_spacing = 1.1
            r = p.add_run(str(text))
            _run_font(r, "宋体", size, ri == 0)
            if ri == 0:
                _shade(cell, header_fill)
            elif align_first_left and ci == 0:
                pass
    doc.add_paragraph().paragraph_format.space_after = Pt(0)
    return t


def _add_page_number():
    footer = doc.sections[0].footer
    p = footer.paragraphs[0]
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = p.add_run()
    _run_font(run, "宋体", 9, False, (0x59, 0x59, 0x59))
    begin = OxmlElement("w:fldChar"); begin.set(qn("w:fldCharType"), "begin")
    instr = OxmlElement("w:instrText"); instr.set(qn("xml:space"), "preserve"); instr.text = " PAGE "
    separate = OxmlElement("w:fldChar"); separate.set(qn("w:fldCharType"), "separate")
    text = OxmlElement("w:t"); text.text = "1"
    end = OxmlElement("w:fldChar"); end.set(qn("w:fldCharType"), "end")
    for el in (begin, instr, separate, text, end):
        run._r.append(el)


_add_page_number()
doc.add_page_break()

# ================================================================
# 一、实验目的
# ================================================================
heading("一、实验目的", 1)
para("本实验以 Qt Widgets + Qt SQL 为技术栈，实现一个采用 MVC 分层的医院诊疗系统用户信息管理应用。"
     "通过本实验达到以下目标：")
bullet("理解 View/Model 编程框架，掌握 QStackedWidget 的界面切换技巧。")
bullet("掌握 Qt SQL 数据库模块的使用，会使用数据库模块进行数据库的连接、查询等操作。")
bullet("掌握 QTableView 等视图组件的使用，会使用自定义代理完成数据的编辑功能。")
bullet("进一步熟悉工具栏的定制，会采用代码化方法添加控件。")
bullet("掌握利用 QSqlQuery 模块实现通用查询的功能。")
bullet("能够合理使用 AI Coding 工具辅助数据库与 View/Model 程序开发，并能通过数据验证、异常测试和代码分析判断生成方案是否正确。")

# ================================================================
# 二、实验环境
# ================================================================
heading("二、实验环境", 1)
para("开发与运行环境如下表所示。工程使用 qmake，可在 Qt Creator 中直接打开 HospitalSystem.pro 构建，"
     "也可在命令行使用 qmake + mingw32-make 构建。")
table([
    ("项目", "配置"),
    ("操作系统", "Windows 11 64 位（中文，2560×1600 缩放 200%）"),
    ("开发框架", "Qt 6.11.2（MinGW 13.1.0 64-bit，兼容题目要求的 Qt 6.7.3）；Qt SQL 模块 + QSQLITE 驱动"),
    ("开发工具", "Qt Creator 18、qmake 3.1、mingw32-make 4.2.1；Navicat for SQLite（查看 / 设计数据库）"),
    ("编程语言", "C++17"),
    ("数据库", "SQLite 3（免安装、可直接交付 .db）；工具栏「连接设置」可切换 QMYSQL / QODBC 对接 Navicat 设计的库"),
    ("版本管理", "Git 2.56（本地仓库 master 分支，按实验步骤分阶段提交）"),
    ("测试框架", "Qt Test（QtTest）单元测试 28 项 + 程序内置 --selftest 集成验证 46 项"),
], [3.4, 14.2], size=9.5)

para("工程目录结构如下，数据访问、Model、View、工具与测试相互分离，View 层不出现任何 SQL 语句：")
code_block("""
实验3/
├─ HospitalSystem/                 主工程（qmake）
│  ├─ HospitalSystem.pro           QT += core gui widgets sql
│  ├─ sql.qrc                      把 sql/*.sql 嵌入可执行文件，运行时自动建表
│  ├─ main.cpp                     入口 / 命令行参数 / 中文字体兜底
│  ├─ db/
│  │  ├─ DatabaseManager.h/.cpp    单例连接管理、建表、种子数据、通用执行、事务
│  │  └─ Repository.h/.cpp         五张表 DAO、字段校验、登录、日志、通用查询白名单
│  ├─ model/
│  │  ├─ PatientModel.h/.cpp       QSqlTableModel 子类 + GenericQueryModel
│  │  └─ Delegates.h/.cpp          5 个自定义 QStyledItemDelegate
│  ├─ view/
│  │  ├─ MainWindow.h/.cpp         Controller：页面调度、代码化工具栏、连接状态
│  │  ├─ PageIds.h                 页面枚举与开发者信息常量
│  │  ├─ LoginPage / WelcomePage / PatientPage / PatientEditPage
│  │  └─ ManagePages.h/.cpp        医生 / 科室 / 操作记录 / 通用查询页 + 3 个对话框
│  ├─ util/SelfTest.h/.cpp         集成验证 46 项 + 生成界面截图
│  └─ tests/                       QtTest 子工程：28 个单元测试用例
├─ sql/schema.sql                  建表脚本（含约束与索引）
├─ sql/seed.sql                    初始数据（3 用户 / 4 科室 / 4 医生 / 8 患者）
├─ data/                           运行时数据库（首次运行自动创建）
├─ docs/                           截图、验证日志、测试场景、录屏指引
└─ README.md
""")

# ================================================================
# 三、总体设计
# ================================================================
heading("三、总体设计", 1)
heading("（一）MVC 分层与类职责", 2)
para("程序按「数据访问—模型—视图—控制」四层组织：DatabaseManager 只管连接与执行，Repository 集中所有 SQL "
     "并负责字段校验与事务，PatientModel 把 QSqlDatabase 的行包装成 View 可用的模型，"
     "各个 Page 只发信号，MainWindow 作为 Controller 调度页面与数据流。")
table([
    ("类 / 文件", "层级", "职责与关键接口"),
    ("DatabaseManager", "数据访问", "Meyers 单例连接、连接探测、建表与种子导入、select/execute/scalar、事务辅助"),
    ("Repository", "数据访问", "五张表 DAO、validatePatient 字段校验、login 凭据校验、History 日志、通用查询白名单"),
    ("PatientTableModel", "Model", "QSqlTableModel 子类：中文表头、性别中文显示、主键与时间里只读、applyIdFilter 过滤"),
    ("GenericQueryModel", "Model", "QAbstractTableModel 包装 QSqlQuery 结果集，供通用查询页只读展示"),
    ("5 个 Delegate", "View", "ReadOnly / Sex / Date / Number / ValidatedText，约束表格内编辑的输入范围与格式"),
    ("PatientPage 等 8 个页面", "View", "只发信号不写 SQL；QStackedWidget 承载 8 个页面，导航历史栈实现「返回」"),
    ("MainWindow", "Controller", "代码化工具栏、页面调度、连接失败横幅与按钮禁用、状态栏、对话框调度"),
    ("SelfTest / tests", "验证", "--selftest 走完整 UI 链路的 46 项集成验证；QtTest 子工程 28 项单元测试"),
], [3.6, 2.0, 12.0], size=9)

heading("（二）数据流", 2)
para("以「按姓名查询」为例，一次操作的数据流向是：LineEdit 文本 → PatientPage 发出信号 → "
     "Repository::searchPatientIds 用参数化 SQL 取出命中 ID → PatientTableModel::applyIdFilter 把 ID 列表转成"
     "「ID IN (...)」过滤条件 → QSqlTableModel 重新 select() → QTableView 重绘。整条链路上 View 只接触模型，"
     "模型只接触 QSqlDatabase，SQL 全部收敛在 Repository 一处，便于逐个环节验证。")
para("写操作的数据流方向相反：表单/代理 → Repository::validatePatient 校验 → 事务内执行数据语句与 History 日志 → "
     "commit 成功后统一 select() 刷新视图。任一步失败即 rollback，界面与数据库不会出现「一半成功」的中间态。")

heading("（三）数据库设计", 2)
para("按题目给出的 ER 图设计 5 张表，把 text(-1,-1) 调整为合适长度，并补齐主键、唯一、非空、CHECK 与外键约束。")
table([
    ("数据表", "字段（类型 / 长度）", "约束与作用"),
    ("Patient", "ID VARCHAR(32)、ID_CARD VARCHAR(18)、NAME VARCHAR(40)、SEX INTEGER、DOB DATE、HEIGHT REAL、"
                "WEIGHT REAL、MOBILEPHONE VARCHAR(20)、AGE INTEGER、CREATEDTIMESTAMP DATETIME",
     "ID 主键；身份证唯一且可空；姓名非空；身高 0~300、体重 0~500、年龄 0~150 CHECK"),
    ("User", "ID VARCHAR(32)、FULLNAME VARCHAR(40)、USERNAME VARCHAR(40)、PASSWORD VARCHAR(64)",
     "ID 主键；用户名唯一非空；口令存 SHA-256 摘要（64 位十六进制）"),
    ("Department", "ID VARCHAR(32)、NAME VARCHAR(60)", "主键 + 名称唯一（选做）"),
    ("Doctor", "ID VARCHAR(32)、EMPLOYEENO VARCHAR(40)、NAME VARCHAR(40)、DEPARTMENT_ID VARCHAR(32)",
     "主键 + 工号唯一；DEPARTMENT_ID 外键引用 Department(ID)（选做）"),
    ("History", "ID INTEGER AUTOINCREMENT、USER_ID VARCHAR(32)、EVENT VARCHAR(255)、TIMESTAMP DATETIME",
     "主键自增；USER_ID 外键引用 User(ID)；记录登录与全部写操作（选做）"),
], [2.6, 8.6, 6.4], size=8.5)
para("连接建立后执行 PRAGMA foreign_keys = ON 启用外键，并为 NAME、TIMESTAMP、DEPARTMENT_ID 建立索引。"
     "建表与种子脚本同时嵌入 sql.qrc，可执行文件第一次运行即自动建库，不依赖任何外部数据库服务；"
     "若要在 Navicat 中查看，直接用 Navicat for SQLite 打开 data/hospital.db 即可。")

heading("（四）界面与交互", 2)
para("全部界面用代码构建（无 .ui 文件），统一采用浅色卡片式风格：白底卡片、#2563eb 主色按钮、圆角输入框。"
     "主窗口尺寸 1120×720、最小 940×620，工具栏由 addAction / addWidget 添加返回、页面标题、当前用户、"
     "数据库状态灯、连接设置、重试连接、退出登录、关于共 8 类控件。")
para("欢迎页以 6 张功能卡片导航到患者管理、医生管理、科室管理、操作记录、通用查询与患者检索。"
     "所有页面的右下角与状态栏都固定显示「陈奕宏 2024414290204」，满足「界面显示开发者学号姓名」的要求。")

# ================================================================
# 四、实验步骤及结果
# ================================================================
heading("四、实验步骤及结果", 1)
para("下面按照任务书给出的 7 个步骤，依次说明实现方法、关键代码与运行结果。"
     "所有截图均由程序真实运行后自动抓取（--selftest 生成，非手绘），代码片段直接摘自工程源码。")

# ---- 步骤 1 ----
heading("1. 设计数据库（Navicat 中设计表结构）", 3)
para("新建 SQLite 数据库，按 ER 图建 5 张表：Patient 为主表，User 承载登录账号，Department 与 Doctor "
     "构成科室—医生引用关系，History 记录操作日志。字段长度按实际业务调整，并为容易写错的数值列补 CHECK 约束：")
code_block("""
CREATE TABLE IF NOT EXISTS Patient (
    ID               VARCHAR(32)  PRIMARY KEY NOT NULL,   -- 患者编号 P0001
    ID_CARD          VARCHAR(18)  UNIQUE,                 -- 身份证，可空但不允许重复
    NAME             VARCHAR(40)  NOT NULL,               -- 姓名（必填）
    SEX              INTEGER      NOT NULL DEFAULT 0,     -- 0未知 1男 2女
    DOB              DATE,                                -- 出生日期 yyyy-MM-dd
    HEIGHT           REAL         CHECK (HEIGHT IS NULL OR HEIGHT BETWEEN 0 AND 300),
    WEIGHT           REAL         CHECK (WEIGHT IS NULL OR WEIGHT BETWEEN 0 AND 500),
    MOBILEPHONE      VARCHAR(20),
    AGE              INTEGER      CHECK (AGE IS NULL OR AGE BETWEEN 0 AND 150),
    CREATEDTIMESTAMP DATETIME     NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE IF NOT EXISTS Doctor (
    ID            VARCHAR(32) PRIMARY KEY NOT NULL,
    EMPLOYEENO    VARCHAR(40) NOT NULL UNIQUE,
    NAME          VARCHAR(40) NOT NULL,
    DEPARTMENT_ID VARCHAR(32),
    FOREIGN KEY (DEPARTMENT_ID) REFERENCES Department(ID)
);
""")
para("建表脚本与种子数据（3 个用户、4 个科室、4 名医生、8 名患者）都放进 sql.qrc，程序启动时由 "
     "DatabaseManager::initialize() 依次执行；已有数据则跳过种子导入，避免覆盖实验结果。"
     "下图为在程序「通用查询」页执行 SELECT 后看到的表内容，可见建表与数据导入都正确。")
figure("10_generic_query.png", "通用查询页执行 SELECT 验证建表结果（男 4 人、女 4 人）")

# ---- 步骤 2 ----
heading("2. 设计初步 UI", 3)
para("初版界面先把「框架」搭出来：一个 QMainWindow + QStackedWidget，工具栏先用占位按钮，"
     "把登录页、欢迎页、患者页、编辑页四个主要页面画出来，确认窗口缩放、字体与配色在 200% 缩放下仍正常，"
     "再补选做的三个页面。所有控件都通过 new + addWidget 代码化添加，没有使用 .ui 文件。")
code_block("""
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("%1　—　%2").arg(AppInfo::appTitle(), AppInfo::course()));
    resize(1120, 720);
    setMinimumSize(940, 620);
    applyStyleSheet();     // 统一字体、卡片、按钮、表格样式
    buildUi();             // new 8 个页面塞进 QStackedWidget
    buildToolBar();        // addAction / addWidget 代码化工具栏
    wireSignals();         // 页面信号 → Controller 槽
    gotoPage(PageId::Login, false);
}
""")
para("样式表统一写在 applyStyleSheet() 里，用 objectName 区分控件类别，避免逐个子控件设样式：")
code_block("""
QPushButton#primaryButton {
    background:#2563eb; color:#ffffff; border:none; border-radius:6px;
    padding:9px 22px; font-weight:600; }
QPushButton#primaryButton:hover   { background:#1d4ed8; }
QPushButton#primaryButton:disabled{ background:#94a3b8; }
QTableView#dataTable { background:#ffffff; border:none; gridline-color:#eef2f7;
    selection-background-color:#dbeafe; selection-color:#0f172a; }
QHeaderView::section { background:#f1f5f9; color:#475569; font-weight:600;
    border:none; border-bottom:1px solid #e2e8f0; padding:8px 6px; }
""")
para("登录页把表单、提示与按钮都放进一张 460 像素宽的卡片，底部的「演示账号 + 开发者学号姓名」"
     "既是功能要求，也方便答辩时直接演示。")
figure("01_login.png", "登录页：卡片式表单、注册 / 登录按钮与开发者学号姓名")
figure("02_welcome.png", "欢迎页：6 张功能卡片导航，工具栏与底部均显示开发者信息")

# ---- 步骤 3 ----
heading("3. 实现界面切换", 3)
para("页面切换由 QStackedWidget 完成，MainWindow 额外维护一个 m_navHistory 栈来支持「返回」。"
     "切页时统一更新标题、返回按钮可用状态，并按页面类型做一次轻量刷新，避免看到过期数据：")
code_block("""
void MainWindow::gotoPage(PageId page, bool recordHistory)
{
    const int target = pageIndex(page);
    if (target < 0 || target >= m_stack->count()) return;
    const int current = m_stack->currentIndex();
    if (recordHistory && current != target)
        m_navHistory.append(current);              // 记录来路，供「返回」使用
    if (recordHistory && m_navHistory.size() > 32)
        m_navHistory.removeFirst();
    m_stack->setCurrentIndex(target);
    m_titleLabel->setText(pageTitle(page));
    m_backAction->setEnabled(!m_navHistory.isEmpty());
    if (page == PageId::Patient) m_patientPage->refresh();
    if (page == PageId::History) m_historyPage->refresh();
}

void MainWindow::back()
{
    if (m_navHistory.isEmpty()) return;
    const int prev = m_navHistory.takeLast();
    m_stack->setCurrentIndex(prev);
    m_titleLabel->setText(pageTitle(static_cast<PageId>(prev)));
    m_backAction->setEnabled(!m_navHistory.isEmpty());
}
""")
para("工具栏完全代码化，元素顺序与实验二一致（返回｜标题｜弹性空间｜用户｜数据库状态｜连接设置｜重试｜退出｜关于）：")
code_block("""
m_backAction = m_toolBar->addAction(style()->standardIcon(QStyle::SP_ArrowBack),
                                    QStringLiteral("返回"));
m_toolBar->addSeparator();
m_titleLabel = new QLabel(QStringLiteral("用户登录"), m_toolBar);
m_titleLabel->setObjectName(QStringLiteral("toolbarTitle"));
m_toolBar->addWidget(m_titleLabel);

auto *spacer = new QWidget(m_toolBar);                 // 把右侧按钮顶到最右边
spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
m_toolBar->addWidget(spacer);

m_userLabel = new QLabel(QStringLiteral("未登录"), m_toolBar);
m_userLabel->setObjectName(QStringLiteral("userChip"));
m_toolBar->addWidget(m_userLabel);
m_dbLabel = new QLabel(QStringLiteral("● 数据库未连接"), m_toolBar);
m_toolBar->addWidget(m_dbLabel);
""")
para("下图为切换到选做功能页面的效果，可以看到工具栏标题、当前用户与数据库状态灯同步变化。")
figure("07_doctor.png", "医生管理页：QStackedWidget 页面切换与代码化工具栏")
figure("08_department.png", "科室管理页（选做）：删除仍被医生引用的科室会被外键拒绝")

# ---- 步骤 4 ----
heading("4. 添加数据库支持", 3)
para("数据库支持分三块：连接管理、模型绑定、代理编辑。连接用参考资料中的 Singleton 模式，"
     "connect 只做一次，失败时把可直接展示的原因通过信号抛给界面：")
code_block("""
DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager s_instance;          // Meyers 单例，线程安全且无需显式销毁
    return s_instance;
}

bool DatabaseManager::open(const DbConfig &cfg, QString *error)
{
    close();
    m_cfg = cfg;
    auto fail = [this, error](const QString &msg) -> bool {
        m_lastError = msg;
        if (error) *error = msg;
        emit connectionStateChanged(false, msg);
        return false;
    };
    if (!QSqlDatabase::isDriverAvailable(cfg.driver))
        return fail(QStringLiteral("数据库连接失败：Qt 未提供 %1 驱动…").arg(cfg.driver));
    if (cfg.driver == QLatin1String("QSQLITE")) {
        QFileInfo fi(cfg.name);
        if (!fi.dir().exists())
            return fail(QStringLiteral("数据库连接失败：目录不存在或不可访问 [%1]。")
                        .arg(fi.dir().absolutePath()));
    }
    QSqlDatabase d = QSqlDatabase::addDatabase(cfg.driver, cfg.connectionName);
    d.setDatabaseName(cfg.name);
    if (!d.open()) { /* 拼上驱动原始错误后 fail(...) */ }
    QSqlQuery probe(d);                          // 连通性探测：确认连接真的可用
    if (!probe.exec(QStringLiteral("SELECT 1")) || !probe.next()) { /* 关闭并 fail(...) */ }
    m_open = true;
    emit connectionStateChanged(true, QStringLiteral("数据库连接成功：%1").arg(cfg.describe()));
    return true;
}
""")
para("模型层继承 QSqlTableModel，只重写少量行为：中文表头、性别显示成「男/女/未知」、主键与创建时间禁止在表格里改：")
code_block("""
PatientTableModel::PatientTableModel(QObject *parent, const QSqlDatabase &db)
    : QSqlTableModel(parent, db.isValid() ? db : QSqlDatabase::database(
                         DatabaseManager::instance().config().connectionName, false))
{
    setTable(QStringLiteral("Patient"));
    setEditStrategy(QSqlTableModel::OnManualSubmit);   // 手动提交，便于「保存 / 撤销」闭环
    setSort(0, Qt::AscendingOrder);
}

QVariant PatientTableModel::data(const QModelIndex &index, int role) const
{
    if (role == Qt::DisplayRole && index.column() == columnOf(QStringLiteral("SEX"))) {
        const int v = QSqlTableModel::data(index, Qt::EditRole).toInt();
        return v == 1 ? QStringLiteral("男") : v == 2 ? QStringLiteral("女")
                                                     : QStringLiteral("未知");
    }
    if (role == Qt::TextAlignmentRole)
        return QVariant(Qt::AlignVCenter | Qt::AlignLeft);
    return QSqlTableModel::data(index, role);
}

Qt::ItemFlags PatientTableModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags f = QSqlTableModel::flags(index);
    if (index.column() == columnOf(QStringLiteral("ID")) ||
        index.column() == columnOf(QStringLiteral("CREATEDTIMESTAMP")) ||
        index.column() == columnOf(QStringLiteral("AGE")))
        f &= ~Qt::ItemIsEditable;                  // 主键与系统维护字段只读
    return f;
}
""")
para("编辑能力交给 5 个自定义代理，把「用键盘敲任意字符」变成「只能选/只能输入合法值」，"
     "这是本题「使用自定义代理完成数据编辑」的核心考点：")
code_block("""
m_model = new PatientTableModel(this);       // QSqlTableModel 子类，OnManualSubmit
m_table->setModel(m_model);
m_table->setItemDelegateForColumn(0, new ReadOnlyDelegate(m_table));                 // 主键只读
m_table->setItemDelegateForColumn(1, new ValidatedTextDelegate(
    QStringLiteral("^([0-9]{17}[0-9Xx])?$"), 18, m_table));                         // 身份证
m_table->setItemDelegateForColumn(3, new SexDelegate(m_table));                     // 性别下拉
m_table->setItemDelegateForColumn(4, new DateDelegate(m_table));                    // 日期选择
m_table->setItemDelegateForColumn(5, new NumberDelegate(0, 300, 1, {}, m_table));   // 身高
m_table->setItemDelegateForColumn(7, new ValidatedTextDelegate(
    QStringLiteral("^(1[0-9]{10})?$"), 11, m_table));                               // 手机号
""")
para("绑定完成后表格展示 8 条患者记录，底部实时显示「当前显示 N 条 | 数据库共 M 条患者」，"
     "便于一眼看出视图与数据库是否同步。")
figure("03_patient_list.png", "患者列表：QTableView + QSqlTableModel + 中文表头与自定义代理")

# ---- 步骤 5 ----
heading("5. 实现登录控制", 3)
para("登录不能只判「成功/失败」两种情况，题目要求区分正确与错误凭据。因此 login() 分成四条分支："
     "数据库未连接、凭据为空、用户名不存在、密码错误，各自给出可操作的提示文案；口令以 SHA-256 摘要入库，"
     "数据库里看不到明文：")
code_block("""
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

    const QString stored = rows.first().at(2).toString();
    if (stored != hashPassword(password))
        return LoginResult{false, {}, {},
            QStringLiteral("登录失败：密码错误（用户名「%1」正确）。剩余尝试请谨慎。").arg(username)};

    const QString uid = rows.first().at(0).toString();
    log(uid, QStringLiteral("登录成功：%1").arg(username));
    return LoginResult{true, uid, rows.first().at(1).toString(),
                       QStringLiteral("登录成功，欢迎 %1！").arg(rows.first().at(1).toString())};
}

QString Repository::hashPassword(const QString &plain)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(plain.toUtf8(), QCryptographicHash::Sha256).toHex());
}
""")
para("数据库不可用时，主窗口把状态灯变红、顶部弹出红色横幅，并禁用登录与增删改查入口，"
     "同时保留「连接设置」「重试连接」两个修复入口，保证异常状态可恢复而不是死界面。")
figure("11_db_failure.png", "数据库连接失败：红色横幅明确原因、状态灯变红、登录按钮禁用")

# ---- 步骤 6 ----
heading("6. 实现患者信息列表显示、查询、删除", 3)
para("查询是本实验的重点。题目要求用 QSqlQuery 实现通用查询，同时要让主表格仍可编辑，"
     "因此采用「先查 ID、再设过滤」的两段式：QSqlQuery 只负责取回命中记录的 ID 列表，"
     "过滤条件交给 QSqlTableModel::setFilter()，表格的编辑与代理能力不受影响。")
code_block("""
QString Repository::escapeLike(const QString &keyword)
{
    // 把用户输入的通配符转义，避免「%」把查询变成全表扫描
    QString s = keyword;
    s.replace(QLatin1String("\\\\"), QLatin1String("\\\\\\\\"));
    s.replace(QLatin1String("%"),  QLatin1String("\\\\%"));
    s.replace(QLatin1String("_"),  QLatin1String("\\\\_"));
    return s;
}

QString Repository::searchSql(const QString &field)
{
    // 统一使用位置占位符 ?，避免同名占位符在不同 Qt/SQLite 版本下绑定次数不一致
    const QString col = fieldColumn(field);
    if (col.isEmpty())
        return QStringLiteral("SELECT ID FROM Patient WHERE "
               "(ID LIKE ? ESCAPE '\\\\' OR NAME LIKE ? ESCAPE '\\\\' OR "
               "ID_CARD LIKE ? ESCAPE '\\\\' OR MOBILEPHONE LIKE ? ESCAPE '\\\\') ORDER BY ID");
    return QStringLiteral("SELECT ID FROM Patient WHERE %1 LIKE ? ESCAPE '\\\\' ORDER BY ID").arg(col);
}

QStringList Repository::searchPatientIds(const QString &field, const QString &keyword,
                                         QString *error)
{
    QStringList ids;
    DatabaseManager &m = DatabaseManager::instance();
    const QString sql = searchSql(field);
    const int binds = fieldColumn(field).isEmpty() ? 4 : 1;     // 占位符个数 → 绑定次数
    QVariantList params;
    for (int i = 0; i < binds; ++i)
        params << QStringLiteral("%%1%").arg(escapeLike(keyword.trimmed()));

    const QList<QVariantList> rows = m.select(sql, params, error);
    for (const QVariantList &r : rows)
        ids << r.first().toString();
    return ids;
}
""")
para("命中 ID 交给模型转成过滤条件；空结果时用「0 = 1」把视图清空并显示空状态提示条，"
     "而不是留着上一次的旧数据：")
code_block("""
void PatientTableModel::applyIdFilter(const QStringList &ids)
{
    if (ids.isEmpty()) {
        setFilter(QStringLiteral("0 = 1"));       // 查询无结果时的合理空状态
        m_filterDesc = QStringLiteral("查询无结果");
    } else {
        QStringList quoted;
        for (const QString &id : ids)
            quoted << QStringLiteral("'%1'").arg(QString(id).replace(QLatin1Char('\\''),
                                                                     QLatin1String("''")));
        setFilter(QStringLiteral("ID IN (%1)").arg(quoted.join(QLatin1String(", "))));
        m_filterDesc = QStringLiteral("命中 %1 条").arg(ids.size());
    }
    select();
}
""")
para("「全部」字段时一条 SQL 同时匹配编号、姓名、身份证、手机号，下图为按姓名查「张」命中 1 条的结果。")
figure("04_search_hit.png", "按姓名查询「张」命中 1 条（P0001 张伟）")
para("查询无结果时，表格被空状态提示条取代，计数栏显示「当前显示 0 条记录」，不报错、不残留旧数据。")
figure("05_search_empty.png", "查询无结果：显示空状态提示而非报错或残留旧数据")
para("删除必须先确认。确认框里把待删除记录的编号、姓名、身份证都列出来，默认按钮是「否」，"
     "只有明确点「是」才执行删除，删除成功后立即刷新表格与计数：")
code_block("""
void PatientPage::onDelete()
{
    const QString id = selectedPatientId();
    if (id.isEmpty()) { /* 提示先选中一条记录 */ return; }
    const PatientRecord p = Repository::getPatient(id);

    const QMessageBox::StandardButton answer = QMessageBox::question(
        this, QStringLiteral("确认删除"),
        QStringLiteral("确定要删除以下患者记录吗？\\n\\n编号：%1\\n姓名：%2\\n身份证：%3\\n\\n"
                       "此操作不可撤销。")
            .arg(p.id, p.name, p.idCard.isEmpty() ? QStringLiteral("(空)") : p.idCard),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);     // 默认「否」，防误删
    if (answer != QMessageBox::Yes) {
        emit statusMessage(QStringLiteral("已取消删除操作，数据未发生变化。"));
        return;
    }
    const OpResult r = Repository::removePatient(id, m_operatorId);
    if (!r.ok) { /* 显示失败原因 */ return; }
    refresh();                     // 删除后刷新表格，保持库表一致
    emit statusMessage(r.message + QStringLiteral(" 表格已刷新。"));
}
""")

# ---- 步骤 7 ----
heading("7. 实现患者信息的添加和修改", 3)
para("新增与修改共用同一个表单页：进入时按 id 是否为空决定标题与按钮文案，年龄由出生日期自动计算并置灰。"
     "保存前先过 Repository::validatePatient，把「必填、格式、唯一、范围」四类规则集中在一个函数里，"
     "保证表单与表格代理走的是同一套校验：")
code_block("""
OpResult Repository::validatePatient(const PatientRecord &p, bool creating)
{
    if (p.id.trimmed().isEmpty())
        return OpResult::failure(QStringLiteral("校验失败：患者编号（ID）为必填项。"));
    if (p.name.trimmed().isEmpty())
        return OpResult::failure(QStringLiteral("校验失败：患者姓名为必填项。"));
    if (creating && patientExists(p.id))
        return OpResult::failure(QStringLiteral("校验失败：患者编号「%1」已存在，不允许重复新增。")
                                 .arg(p.id));
    if (!p.idCard.trimmed().isEmpty()) {
        static const QRegularExpression re(QStringLiteral("^[0-9]{17}[0-9Xx]$"));
        if (!re.match(p.idCard.trimmed()).hasMatch())
            return OpResult::failure(QStringLiteral("校验失败：身份证号必须为 18 位（最后一位可为 X）。"));
        QString other;
        if (sameCardUsedByOther(p.idCard.trimmed(), p.id, &other))
            return OpResult::failure(QStringLiteral("校验失败：身份证号已被患者「%1」使用，不允许重复。")
                                     .arg(other));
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
    return OpResult::success();
}
""")
para("校验通过后，写操作在事务里同时完成「业务数据」与「操作日志」，任一步失败就整体回滚，"
     "不会出现「数据改了但日志没记」或「日志记了但数据没改」的中间态：")
code_block("""
OpResult Repository::savePatient(const PatientRecord &p, bool creating, const QString &operatorId)
{
    OpResult valid = validatePatient(p, creating);
    if (!valid.ok) return valid;

    DatabaseManager &m = DatabaseManager::instance();
    QString err;
    if (!m.beginTransaction(&err)) return OpResult::failure(err);

    const QString sql = creating
        ? QStringLiteral("INSERT INTO Patient (ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
                         "MOBILEPHONE, AGE, CREATEDTIMESTAMP) "
                         "VALUES (?,?,?,?,?,?,?,?,?,datetime('now','localtime'))")
        : QStringLiteral("UPDATE Patient SET ID_CARD=?, NAME=?, SEX=?, DOB=?, HEIGHT=?, "
                         "WEIGHT=?, MOBILEPHONE=?, AGE=? WHERE ID=?");

    bool ok = m.execute(sql, params, &err);
    if (ok)
        ok = writeLogInTransaction(operatorId,
             QStringLiteral("%1患者 %2 %3").arg(creating ? QStringLiteral("新增")
                                                         : QStringLiteral("修改"),
                                                p.id, p.name.trimmed()));
    if (!ok) {
        m.rollback();
        return OpResult::failure(QStringLiteral("%1失败，已回滚：%2")
                                 .arg(creating ? QStringLiteral("新增") : QStringLiteral("修改"), err));
    }
    if (!m.commit(&err)) { m.rollback(); return OpResult::failure(err); }
    return OpResult::success(QStringLiteral("%1患者 %2 成功。")
                             .arg(creating ? QStringLiteral("新增") : QStringLiteral("修改"), p.id));
}
""")
para("表单保存成功后返回列表并刷新；表格内也可以双击单元格直接用代理编辑，改完点「保存表格修改」批量提交，"
     "提交前逐行复校验，任何一行不合法就 revertAll() 整体撤销，避免半批数据入库。")
figure("06_patient_edit.png", "新增患者信息表单：必填标记、日期选择、年龄自动计算")
figure("12_patient_after_crud.png", "连续增删改查后的患者列表：库内与视图行数一致")

# ================================================================
# 五、边界与异常场景测试
# ================================================================
heading("五、边界与异常场景测试", 1)
para("除正常流程外，重点测试了以下 9 个数据与异常场景。表中「验证结果」均来自程序实际运行与自动验证输出，"
     "不是预期值；每一条都可以在 docs/验证日志.txt 与 docs/单元测试日志.txt 中逐项核对。")
table([
    ("场景", "验证操作与输入", "验证结果"),
    ("缺失必填字段", "新增时姓名为空、编号为空", "全部被拒绝：「患者姓名为必填项。」「患者编号（ID）为必填项。」，数据库无脏数据（PASS）"),
    ("重复数据", "主键重复填 P0001；身份证与他人重复", "被拒绝：「患者编号「P0001」已存在，不允许重复新增。」「身份证号已被患者「P0001」使用。」（PASS）"),
    ("格式非法数据", "身份证填 123456；手机号填 23800000000", "被正则校验拒绝：「身份证号必须为 18 位（最后一位可为 X）。」「手机号必须为 1 开头的 11 位数字。」（PASS）"),
    ("查询无结果", "按姓名查询「查无此人XYZ」", "可见行数 0，表格切换为空状态提示条，不残留旧数据、不报错（PASS）"),
    ("数据库连接失败", "把库路径指向不存在的目录后重连",
     "提示「目录不存在或不可访问 [路径]」，状态灯变红、登录与增删改查入口禁用；修复后 8 条数据完好（PASS）"),
    ("修改后刷新", "修改 P0001 的姓名与身高并保存", "视图姓名 = 库内姓名 = 「张伟(已修改)」，身高 178.5，TableView 立即刷新（PASS）"),
    ("删除确认", "删除时分别选择「否」与「是」", "选「否」后数据不变；选「是」后记录删除、计数由 9 变回 8（PASS）"),
    ("表格代理编辑回滚", "把姓名改成空后点「保存表格修改」", "校验失败并 revertAll()，库表与视图均未被污染（PASS）"),
    ("SQL 注入防护", "通用查询里执行 DROP / 多语句 / UPDATE",
     "全部被拒绝：「仅允许执行 SELECT 只读语句。」「不允许一次执行多条 SQL 语句。」「检测到写操作关键字」（PASS）"),
], [2.6, 5.6, 9.4], size=8.5)

para("其中「连续增删改查后一致性」单独用一个闭环用例验证：连续执行新增 → 修改 → 查询 → 删除，"
     "结束后同时比对四个数字——库内 COUNT(*)、DAO 计数、视图行数与逐行 ID 序列，"
     "四者必须完全相同才算通过。自动验证结果为「库内=8，DAO=8，视图=8，逐行 ID 比对=1」，说明整条写入链路没有遗漏。")
para("操作记录页可以追溯每一步登录与写操作，是核对数据变更闭环的另一个视角："
     "图中可见登录、查询（命中 1 条 / 命中 0 条）、新增、修改、删除等事件及其时间戳。")
figure("09_history.png", "操作记录页：登录、查询、增删改事件完整可查（选做功能）")

# ================================================================
# 六、AI 辅助开发过程
# ================================================================
heading("六、AI 辅助开发过程", 1)
para("本实验选择「多字段模糊查询的占位符绑定与通配符转义」作为完整的 AI 辅助案例，"
     "按「问题 → 提示词 → AI 方案 → 运行验证 → 发现的问题 → 自己的修改」六步记录，不粘贴完整对话。")

heading("（一）问题", 2)
para("患者页需要「输入一个关键字，同时按编号 / 姓名 / 身份证 / 手机号四个字段模糊查询」，并要求用 QSqlQuery 实现。"
     "参考 AI 建议写完后，输入「张」本应命中 P0001 张伟，运行时却返回 0 行、控制台还报参数数量不匹配；"
     "把关键字换成「%」时又意外返回了全部 8 条记录。先用最原始的办法定位：直接在数据库里执行 "
     "SELECT COUNT(*) FROM Patient WHERE NAME LIKE '%张%' 得到 1，说明数据本身没问题，问题出在查询构造上。")

heading("（二）提示词", 2)
note("提示词：用 Qt 6 / C++ 写一个 QSqlQuery 查询函数。SQLite 有一张 Patient(ID, ID_CARD, NAME, SEX, DOB, "
     "HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP) 表，需要按传入的字段名与关键字做模糊匹配；"
     "字段名未指定时同时匹配 ID、NAME、ID_CARD、MOBILEPHONE 四个字段，返回命中的 ID 列表供 "
     "QSqlTableModel 设置过滤条件。要求防止 SQL 注入并使用 Qt 的参数绑定。")

heading("（三）AI 给出的方案", 2)
para("AI 给出的骨架是命名占位符写法，并明确说「同一个 :kw 出现多次时只需要绑定一次」；"
     "同时建议字段名用字符串拼接直接塞进 SQL：")
code_block("""
QString sql = "SELECT ID FROM Patient WHERE "
              "(ID LIKE :kw OR NAME LIKE :kw OR ID_CARD LIKE :kw OR MOBILEPHONE LIKE :kw) "
              "ORDER BY ID";
QSqlQuery q(db);
q.prepare(sql);
q.bindValue(":kw", "%" + keyword + "%");     // 只绑定了一次
q.exec();

// 指定字段时，AI 建议这样拼接
sql = "SELECT ID FROM Patient WHERE " + column + " LIKE :kw";
""")

heading("（四）运行与数据验证", 2)
para("把方案接进 Repository::searchPatientIds 后，用四种输入逐一跑，并直接查库对照，结果如下表。"
     "「AI 方案实际结果」一栏是当时真实跑出来的现象，不是推测。")
table([
    ("验证输入", "期望结果", "AI 方案实际结果"),
    ("字段=姓名，关键字=张", "命中 1 条（P0001）", "返回 0 行，或报 Parameter count mismatch"),
    ("字段=姓名，关键字=%", "命中 0 条（无记录含字面量 %）", "返回全部 8 条"),
    ("字段=姓名，关键字=李'", "正常返回 0 条，不报语法错误", "SQL 语法错误"),
    ("字段名传入 NAME; DROP TABLE Patient--", "必须被拒绝", "字符串拼接直接拼入 SQL，存在注入风险"),
], [6.2, 5.4, 6.0], size=9)

heading("（五）发现的问题", 2)
bullet("重复命名占位符的绑定次数不可靠：Qt 6 + SQLite 驱动下 :kw 在 SQL 中出现 4 次，只绑定一次无法保证 4 个位置都取到值，"
       "轻则参数数量不匹配，重则静默返回空集——这正是「输入张返回 0 行」的直接原因。")
bullet("LIKE 通配符未转义：用户输入的 % 与 _ 会被当成通配符，于是「查 % 返回全表」这种看似成功实则错误的结果出现了。")
bullet("字段名拼接没有白名单：AI 建议的 column 直接拼进 SQL，传入恶意字段名即可执行额外语句。")
bullet("没有处理查询无结果的界面状态：空字符串过滤条件会退回显示全部数据，用户以为「没查到」其实看到的是旧结果。")

heading("（六）自己的修改", 2)
para("针对四个问题逐条改，改动都落在 Repository 与 PatientTableModel 两个文件里，View 层不需要动：")
bullet("把命名占位符统一改为位置占位符 ?，并按占位符个数重复绑定同一个关键字（全部字段绑 4 次、指定字段绑 1 次）；")
bullet("新增 escapeLike()，把 \\、%、_ 三个字符转义，并在 SQL 中显式写 LIKE ? ESCAPE '\\'；")
bullet("字段名走 fieldColumn() 白名单映射，只认编号 / 姓名 / 身份证 / 手机号，其余一律按「全部」处理；")
bullet("通用查询页再加一层只读白名单：只允许 SELECT / WITH 开头的单条语句，拒绝写操作关键字与多语句分号；")
bullet("查询无结果时把过滤条件设为 0 = 1，让视图清空并显示空状态提示条，而不是残留上一次的结果。")
para("改完后用 --selftest 与 QtTest 双重验证：单元测试里 searchWithWildcardIsLiteral 断言输入 % 命中 0 条、"
     "searchHitsByName 断言命中 P0001、escapeLikeEscapesWildcards 断言 % _ \\ 三个字符都正确转义；"
     "集成测试里「多字段参数化模糊查询命中正确」「查询无结果时显示空状态」「通用查询拒绝写操作」等项全部 PASS。"
     "完整的记录另见 docs/AI辅助开发记录.md。")

# ================================================================
# 七、自动化测试与版本管理
# ================================================================
heading("七、自动化测试与版本管理", 1)
heading("（一）QtTest 单元测试", 2)
para("测试子工程位于 HospitalSystem/tests，通过 qmake 构建，与主工程共用 db/DatabaseManager.cpp、"
     "db/Repository.cpp 和同一份 sql.qrc 资源，因此断言的就是程序真正运行的代码路径，不是另写一套理想实现。"
     "共 6 组 28 个用例，每个用例都在 QTemporaryDir 里新建独立数据库，互不影响、也不污染 data/ 下的实验库。")
table([
    ("分组", "用例数", "覆盖点"),
    ("连接管理", "2", "目录不存在时 open() 失败并返回「目录不存在或不可访问」；重复 initialize() 仍为 8 条种子数据"),
    ("登录控制", "5", "用户名不存在 / 密码错误 / 空凭据 / 正确凭据 / SHA-256 摘要与预期值逐字节相同"),
    ("字段校验", "6", "编号为空、编号重复、身份证非 18 位、手机号非 1 开头 11 位、出生日期非法、身高越界"),
    ("模糊查询", "5", "escapeLike 对 % _ \\ 的转义；按姓名命中；「全部」覆盖四列；搜 % 按字面量命中 0；查无此人返回空"),
    ("增删改", "3", "新增同时写入 Patient 与 History；删除生效；删除不存在的记录给出明确原因"),
    ("通用查询", "5", "拒绝非 SELECT、拒绝多语句、拒绝写操作关键字、SELECT 返回行列、? 参数绑定"),
], [2.6, 1.8, 13.2], size=9)
para("运行结果为「Totals: 28 passed, 0 failed, 0 skipped」，耗时约 50 ms，输出见 docs/单元测试日志.txt。"
     "它与集成验证的分工是：单元测试验证函数级契约与错误文案，--selftest 验证完整 UI 链路（含消息框、"
     "代理编辑与截图），两者互补，不能互相替代。")

heading("（二）集成验证 --selftest", 2)
para("程序内置 --selftest 参数，从真实的 MainWindow 出发自动走完连接、登录、查询、增删改、代理编辑、"
     "删除确认、连接失败与恢复等 46 项检查，并顺带抓取 12 张界面截图。执行结果：")
code_block("""
HospitalSystem.exe --selftest --out docs
  [PASS] 13. 查询无结果时表格显示空状态而非报错或残留旧数据
  [PASS] 26. 修改后 TableView 正确刷新且与数据库一致
  [PASS] 29. 删除确认框选择「否」时数据保持不变
  [PASS] 31. 连续执行增/改/查/删后数据库内容与界面显示完全一致
  [PASS] 38. 数据库目录不存在时连接失败并给出明确提示
  [PASS] 41. 修复连接后功能恢复且原有数据未丢失
  ...
Total: 46 checks, 0 failed.
""")
para("逐项记录见 docs/验证日志.txt，表格版见 docs/测试场景结果.md。这两份文件与报告第五章的表格是同一次运行的产物。")

heading("（三）Git 版本管理", 2)
para("工程使用本地 Git 仓库（master 分支），按「骨架 → 数据库 → 模型 → 界面 → 功能闭环 → 文档 → 测试 → 报告」"
     "分阶段提交，提交信息采用 init / feat / docs / test 前缀，便于回溯每一次改动对应的功能点。"
     "提交历史如下：")
table([
    ("提交", "时间", "提交说明"),
    ("898f791", "2026-11-24 11:41", "docs: README 增加实验报告说明与 PDF 预览"),
    ("5761031", "2026-11-24 11:39", "chore: 忽略 AI 工具自身的记忆目录"),
    ("a8aa391", "2026-11-24 11:36", "docs: 实验报告按学院模板重排，新增报告生成脚本与结构检查工具"),
    ("a523768", "2026-11-24 11:11", "docs: README 补充单元测试章节，重跑 selftest 刷新日志与 12 张截图"),
    ("f736b0b", "2026-11-24 11:10", "test: 新增 QtTest 单元测试子工程，28 项用例覆盖连接 / 登录 / 校验 / 查询 / 事务"),
    ("2411b3e", "2026-11-23 20:46", "docs: 提交完整实验报告、Git 提交历史与演示模式说明"),
    ("81a53c7", "2026-11-23 20:38", "docs: README、AI 辅助开发记录、测试日志、界面截图与录屏指引"),
    ("826cb8c", "2026-11-23 20:38", "feat: 登录校验、增删改查闭环、异常处理与 46 项自动验证"),
    ("0f6e567", "2026-11-23 20:38", "feat(ui): QStackedWidget 八页面切换、登录 / 患者 / 选做页面与代码化工具栏"),
    ("6226107", "2026-11-23 20:38", "feat(model): QSqlTableModel 中文表头与五类自定义编辑代理"),
    ("6cd0899", "2026-11-23 20:38", "feat(db): 单例连接管理、DAO、字段校验与 QSqlQuery 参数化通用查询"),
    ("8deee8e", "2026-11-23 20:38", "init: 搭建 qmake 工程骨架与五张数据表的 SQL 设计"),
], [2.0, 3.6, 12.0], size=8.5)
para("完整输出见 docs/Git提交历史.txt。.gitignore 排除了 build/、运行时 .db 文件、Qt Creator 的 .pro.user "
     "与 Office 临时文件，因此仓库里只有源码、SQL、文档与截图，克隆后可直接构建。")

# ================================================================
# 八、演示视频
# ================================================================
heading("八、测试视频说明", 1)
para("程序提供 --demo 参数作为录制辅助：执行 HospitalSystem.exe --demo 后，程序每隔 3 秒自动前进一步，"
     "共 14 步，依次演示「错误密码 → 正确凭据登录 → 按姓名查询 → 新增患者 → 修改 → 删除确认选否/选是 → "
     "刷新列表 → 查看操作记录 → 数据库连接失败 → 修复连接」的完整链路，每步左下角状态栏都有一行文字说明，"
     "录制时无需手动点击，画面不会因为操作失误而中断。")
code_block("""
HospitalSystem.exe --demo
  演示 1/14：登录检测 —— 先输入错误密码
  演示 2/14：错误凭据 → 界面明确提示「密码错误」
  演示 3/14：正确凭据 admin / 123456 → 登录成功
  ...
  演示 14/14：修复连接 → 数据完好，共 8 条患者
""")
para("视频按 1280×800 分辨率录制，画面中同时可见表格数据与状态栏计数，能够看出操作前后数据库或视图数据的变化；"
     "视频末尾切到终端执行 git log --oneline --graph，简要展示提交历史。录制步骤见 docs/录屏指引.md，"
     "成片以 MP4 附件形式提交到作业系统。")

# ================================================================
# 九、实验总结
# ================================================================
heading("九、实验总结", 1)
heading("（一）完成情况", 2)
para("任务书要求的 7 个步骤与全部必做功能均已完成：MVC 分层、用户登录检测、患者信息列表显示与查询、"
     "增删改、界面显示开发者学号姓名；选做的医生管理、科室管理与操作记录也全部实现。"
     "在此基础上补充了题目「任务完成度」段落要求的七项完整性约束——连接失败提示、登录区分凭据错误类型、"
     "新增必填校验、修改后刷新、删除确认、查询无结果状态、连续增删改查一致性，并全部纳入自动验证。"
     "最终以 28 项单元测试 + 46 项集成验证全部通过作为完成依据。")

heading("（二）出错分析与解决", 2)
bullet("重复命名占位符绑定次数导致查询返回空集：Qt 6 + SQLite 下 :kw 出现 4 次只绑定一次并不可靠，"
       "改为位置占位符 ? 并按占位符个数循环绑定后解决；单元测试 searchHitsByName 现在能稳定命中 P0001。")
bullet("LIKE 通配符未转义，输入 % 会返回全表：增加 escapeLike() 并在 SQL 中写 ESCAPE '\\'，"
       "单元测试 searchWithWildcardIsLiteral 断言输入 % 命中 0 条。")
bullet("QSqlTableModel 在数据库重连后持有失效连接，切换连接设置后表格空白：增加 PatientPage::rebindModel()，"
       "重连后重建模型并恢复列宽与代理绑定；集成验证第 41 项「修复连接后功能恢复且原有数据未丢失」通过。")
bullet("History.USER_ID 是外键，未登录时写空字符串会触发外键约束错误：改用 QVariant(QMetaType(QMetaType::QString)) "
       "绑定 SQL NULL（Qt 6 已废弃 QVariant::String 枚举），日志写入恢复正常。")
bullet("Qt offscreen 平台下界面截图中文全渲染成方块：改为默认使用 windows 平台渲染，并增加 ensureChineseFonts() "
       "在 offscreen 时手动注册 msyh/simhei/simsun 等字体作为兜底。")
bullet("中文路径的数据库文件在部分 API 下打不开：统一用 QFileInfo/QDir 处理路径，并在错误信息里回显绝对路径，"
       "便于定位是路径问题还是权限问题。")
para("这六类问题的共同点是「编译能过、运行时才出问题」，因此定位手段不是看编译告警，而是三条并行验证："
     "运行程序观察界面、直接查库看真实数据、跑自动测试看断言结果。三者对照才能确认是界面没刷新、"
     "模型没重新查询，还是 SQL 本身没取到数据。")

heading("（三）数据一致性", 2)
para("写操作全部收敛在 Repository，并用事务把「业务数据 + 操作日志」包在一起，任一步失败即 rollback；"
     "新增、修改、删除后统一调用 select() 重新查询，保证 QTableView 刷新的是数据库真实值而不是内存里的中间态。"
     "最终以库内 COUNT(*)、DAO 计数、视图行数与逐行 ID 四重比对确认一致性——这是集成验证第 31 项的内容，"
     "也是本实验最花时间但最有价值的验证。")

heading("（四）异常处理", 2)
para("数据库连接失败、错误凭据、必填项缺失、重复主键与身份证、格式非法、查询无结果、删除确认、外键约束、"
     "SQL 注入等九类场景都有明确的用户提示与可恢复路径。异常处理的原则是：既要告诉用户「哪里错了」，"
     "也要告诉用户「怎么修」——比如连接失败时同时给出「连接设置」「重试连接」两个入口，而不是只弹一个错误框。")

heading("（五）对 AI 生成代码的验证", 2)
para("AI 生成的 SQL 与 Model/View 绑定代码只当作骨架使用，是否可用必须回到数据流向上验证："
     "从界面输入 → 参数化 SQL → 数据库实际行 → Model → 视图，每一跳都要有可观察的证据。"
     "本实验的做法是：先用直接查库的 SQL 确认数据本身没问题，再用 --selftest 的集成项确认 UI 链路，"
     "最后用 QtTest 的单元用例把错误文案与边界行为固定下来，防止后续重构时回退。"
     "第六节记录的案例就是典型——AI 给的绑定方式「看起来合理」，但只有在 SQLite 上实际执行、"
     "并用 % 与引号做对抗性输入，才会暴露绑定次数与转义的问题。")

heading("（六）收获与不足", 2)
para("通过本实验，我掌握了 QSqlDatabase / QSqlQuery / QSqlTableModel 三者的分工边界，理解了自定义 Delegate "
     "在「编辑器—模型—数据库」之间的数据交换过程，也把 QStackedWidget 的页面调度与代码化工具栏做了一遍完整实现。"
     "更重要的是形成了两个习惯：一是把 SQL 全部收敛到 DAO 一层，界面层不出现任何 SQL 字符串；"
     "二是任何「改完看起来对了」的结论，都必须有库内数据或自动测试作为证据。")
para("不足与改进方向：当前只做到单表编辑，患者与医生、科室之间还没有建立业务关联（比如患者的主治医生）；"
     "通用查询页只支持只读 SELECT，没有做查询计划与耗时展示；口令用了 SHA-256 单次摘要，"
     "真实系统应当加盐并使用 bcrypt/PBKDF2 这类慢哈希；界面适配了 200% 缩放，但尚未做多语言与深色主题。"
     "后续可以补上患者—医生关联、查询耗时统计与更规范的密码存储。")

doc.save(OUTPUT)
print("saved:", OUTPUT)
print("figures:", _fig[0])
