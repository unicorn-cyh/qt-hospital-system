# 单元测试（QtTest）

本目录是实验三的**自动化单元测试**子工程，与主工程共用 `db/DatabaseManager.cpp`、`db/Repository.cpp`
与同一份 `sql/schema.sql` / `sql/seed.sql` 资源，因此测试验证的就是程序真实使用的代码路径，
不是另写一套"理想实现"。

## 目录

| 文件 | 说明 |
| --- | --- |
| `tests.pro` | qmake 子工程：`QT += core sql testlib`，不依赖 GUI |
| `tst_repository.cpp` | 28 个测试用例，覆盖连接管理、登录、字段校验、模糊查询、通用查询白名单、增删改 |

## 构建与运行

```bat
set PATH=D:\\develop\\Qt\\6.11.2\\mingw_64\\bin;D:\\develop\\Qt\\Tools\\mingw1310_64\\bin;%PATH%
cd HospitalSystem\tests
mkdir build && cd build
qmake ..\tests.pro
mingw32-make -j4
release\tst_repository.exe
```

也可以只跑某一类：

```bat
release\tst_repository.exe loginRejectsWrongPassword
release\tst_repository.exe -functions        :: 列出全部用例
```

## 用例分组

| 分组 | 用例数 | 覆盖点 |
| --- | --- | --- |
| 连接管理 | 2 | 目录不存在时 `open()` 失败并返回"目录不存在或不可访问"；种子数据只导入一次 |
| 登录控制 | 5 | 用户名不存在 / 密码错误 / 空凭据 / 正确凭据 / SHA-256 摘要稳定 |
| 字段校验 | 6 | 编号为空、编号重复、身份证非 18 位、手机号非 1 开头 11 位、出生日期非法、身高越界 |
| 模糊查询 | 5 | `escapeLike` 转义 `%` `_` `\`；按姓名命中；"全部"覆盖四列；`%` 按字面量搜索无命中；查无此人返回空 |
| 增删改 | 3 | 新增写入 `Patient` 并同事务写 `History`；删除生效；删除不存在的记录给出明确原因 |
| 通用查询 | 5 | 拒绝非 SELECT、拒绝多语句、拒绝写操作关键字、正常 SELECT 返回行列、`?` 参数绑定 |

每个用例都在 `QTemporaryDir` 内新建独立的 SQLite 库，互不影响，也不会污染 `data/` 下的实验数据库。

## 与 `--selftest` 的分工

- `tst_repository.exe`：**单元级**，直接调用 DAO 与连接管理器，验证函数级契约与错误文案，49 ms 跑完。
- `HospitalSystem.exe --selftest`：**集成级**，从真实窗口出发走完整的 UI 链路（含消息框、代理编辑、截图），共 46 项。

两者结果分别记录在 `docs/单元测试日志.txt` 与 `docs/验证日志.txt`。
