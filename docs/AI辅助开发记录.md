# AI 辅助开发过程记录（代表性案例）

> 按实验要求「问题 → 提示词 → AI 方案 → 运行/数据验证 → 发现的问题 → 自己的修改」记录 1 个有代表性的过程。
> 本实验允许使用 AI Coding 工具辅助生成 SQL、数据库访问代码与 Model/View 绑定，但数据流向与实际结果必须自行验证。

## 1. 问题

患者管理页需要「输入一个关键字，同时按编号 / 姓名 / 身份证 / 手机号四个字段模糊查询」，
并且要求用 `QSqlQuery` 实现通用查询。最初版本在输入「张」时应该命中 `P0001 张伟`，
但运行结果要么返回 0 行，要么在调试输出里出现参数绑定错误；把关键字换成 `%` 时又意外返回了全部 8 条记录。

## 2. 提示词（提交给 AI Coding 工具）

> 用 Qt 6 / C++ 写一个 `QSqlQuery` 查询函数：SQLite 有一张 Patient(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP) 表，
> 需要按传入的字段名和关键字做模糊匹配，字段名未指定时同时匹配 ID、NAME、ID_CARD、MOBILEPHONE 四个字段，
> 返回命中的 ID 列表供 QSqlTableModel 设置过滤条件。要求防止 SQL 注入，并使用 Qt 的参数绑定。

## 3. AI 给出的方案（要点）

```cpp
QString sql = "SELECT ID FROM Patient WHERE "
              "(ID LIKE :kw OR NAME LIKE :kw OR ID_CARD LIKE :kw OR MOBILEPHONE LIKE :kw) "
              "ORDER BY ID";
QSqlQuery q(db);
q.prepare(sql);
q.bindValue(":kw", "%" + keyword + "%");     // 只绑定了一次
q.exec();
```

AI 同时建议把字段名直接拼进 SQL：`"... WHERE " + column + " LIKE :kw"`，并认为 `:kw` 重复出现时
「绑定一次即可复用」。

## 4. 运行 / 数据验证

把该方案接入 `Repository::searchPatientIds`，用程序自带的 `--selftest` 验证：

| 验证输入 | 期望 | AI 方案实际结果 |
| --- | --- | --- |
| 字段=姓名，关键字=`张` | 命中 1 条（P0001） | 返回 0 行，或报 `Parameter count mismatch` |
| 字段=姓名，关键字=`%` | 仅命中含 `%` 字面量的记录（0 条） | 返回全部 8 条 |
| 字段=姓名，关键字=`李'` | 不应报错、不应注入 | SQL 语法错误 |
| 字段传入 `NAME; DROP TABLE Patient--` | 必须被拒绝 | 字符串拼接直接带入 SQL |

随后直接查库核对：`SELECT COUNT(*) FROM Patient WHERE NAME LIKE '%张%'` 结果为 1，
说明数据本身没问题，问题出在查询构造与绑定方式上。

## 5. 发现的问题

1. **重复命名占位符的绑定次数不可靠**：Qt 6 + SQLite 驱动下，`:kw` 在 SQL 中出现 4 次时，
   只调用一次 `addBindValue`/`bindValue` 无法保证 4 个位置都取到值，出现「参数数量不匹配」或静默返回空集。
2. **LIKE 通配符未转义**：用户输入 `%`、`_` 会被当作通配符，导致「查 `%` 返回全表」这种看似正常实则错误的结果。
3. **字段名字符串拼接有注入风险**：AI 建议的 `column` 直接拼接没有白名单，传入恶意字段名可执行额外 SQL。
4. **AI 方案没有覆盖查询无结果的界面状态**：`QSqlTableModel::setFilter("")` 会显示旧数据，空结果时界面容易残留上一次查询结果。

## 6. 自己的修改（最终实现，见 `db/Repository.cpp`）

- 把命名占位符统一改为**位置占位符 `?`**，并按占位符个数重复绑定相同关键字：
  `binds = (字段=全部 ? 4 : 1)`，用 `QVariantList` 逐个 `addBindValue`；
- 增加 `escapeLike()`，把 `\`、`%`、`_` 转义，并在 SQL 中写 `LIKE ? ESCAPE '\'`；
- 字段名通过 `fieldColumn()` **白名单映射**（仅允许 ID / NAME / ID_CARD / MOBILEPHONE），拒绝任何其它输入；
- 新增「通用查询 SQL」页时再加一层只读白名单：仅允许 `SELECT`/`WITH` 开头的单条语句，
  拒绝 `INSERT/UPDATE/DELETE/DROP/ALTER/PRAGMA/ATTACH` 等关键字和多语句分号；
- 空结果时给 `PatientTableModel` 设置 `setFilter("0 = 1")`，界面切换为「查询无结果」提示条，
  不残留旧数据；查询成功后用 `ID IN (...)` 过滤主表格，保持表格仍可用自定义代理编辑。

## 7. 修改后的验证结果

`HospitalSystem.exe --selftest` 中与本问题直接相关的验证项全部通过：

- 「多字段参数化模糊查询命中正确」：关键字 `张` → 命中 1 条、首行 `P0001` ✅
- 「查询无结果时表格显示空状态而非报错或残留旧数据」：可见行数 0、提示正确 ✅
- 「清空查询后恢复全部 8 条记录」 ✅
- 「QSqlQuery 通用 SELECT 返回正确行列」「参数化占位符 ? 绑定查询正常」 ✅
- 「通用查询拒绝写操作/多语句 SQL（防注入）」 ✅
- 「连续执行增/改/查/删后数据库内容与界面显示完全一致」 ✅

**结论**：AI 生成的代码在「能编译」和「数据流向」上给出了可用的骨架，但参数绑定次数、
通配符语义和注入防护必须靠实际的数据库结果验证才能发现；最终以「SQL 实际执行结果 +
视图显示 + 库内 COUNT/字段值比对」三重校验确认修改正确。

## 8. 用单元测试把结论固定下来

集成验证只能证明「这一次跑对了」，为了防后续重构回退，把这次修改的四个关键结论写成了
`HospitalSystem/tests` 里的 QtTest 用例，每次构建后 50 ms 即可重跑：

| 用例 | 断言内容 |
| --- | --- |
| `escapeLikeEscapesWildcards` | `50%` → `50\%`、`a_b` → `a\_b`、`c\d` → `c\\d` |
| `searchHitsByName` | 「姓名 + 张」命中 1 条且为 `P0001` |
| `searchWithoutFieldCoversFourColumns` | 「全部 + 13800138001」也能命中 `P0001`（证明四列都参与匹配） |
| `searchWithWildcardIsLiteral` | 「姓名 + %」命中 0 条（证明 `%` 已按字面量处理） |
| `searchReturnsEmptyForNoMatch` | 「查无此人XYZ」返回空列表且不报错 |
| `genericQueryRejectsWriteStatement` / `RejectsMultipleStatements` / `RejectsForbiddenKeyword` | 三类注入写法全部被拒绝 |

这 6 条与集成验证的第 11、13、15、35、36、37 项互为印证：前者验证函数契约，后者验证 UI 链路。
