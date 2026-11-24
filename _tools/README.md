# 报告生成与结构检查工具

| 文件 | 作用 |
| --- | --- |
| `make_report.py` | 以 `实验3-...-_2026秋.docx` 模板为底稿，生成完整实验报告 DOCX |
| `outline.py` | 把 docx 的 `word/document.xml` 逐元素列出（表格/P 类型/字号/字体/图/分页），用于校验版式 |
| `show.py` | 打印 docx 中第 N 个 body 元素的原始 XML，用于排查样式 |
| `unz.py` | 用 zipfile 解包 docx（Windows 下没有 unzip 时用） |

## 生成报告

```bat
set PYTHONIOENCODING=utf-8
python _tools\make_report.py
```

脚本直接打开学院模板，保留封面表与整行任务书，只做三处清理：

1. 删除任务书单元格末尾约 20 个空段落（否则会把封面撑出 2 页空白）；
2. 学号列字号缩到 9pt，避免 13 位学号折行；
3. 模板若残留全空行则移除。

正文排版沿用实验二报告建立的规范：一级标题黑体 16pt 加粗 + 2F5597 下边框，
二级 13pt、三级 11.5pt；正文宋体 10.5pt 首行缩进 21pt 行距 1.5；
代码块为 1×1 灰底表格（F4F6F8）配 Consolas 8.5pt；图题宋体 9pt 灰色「图 N  说明」。

## 校验版式

```bat
python _tools\unz.py 报告.docx _tmp\docx
python _tools\outline.py _tmp\docx\word\document.xml
```

依赖 `python-docx`（DSH 自带运行时已包含）。
