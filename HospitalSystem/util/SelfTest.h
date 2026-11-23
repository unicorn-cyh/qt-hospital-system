// ============================================================
// SelfTest.h —— 自动验证与界面截图生成（--selftest）
// ============================================================
#pragma once
#include <QString>
#include "DatabaseManager.h"

struct SelfTestOptions
{
    QString outputDir;      // 截图与日志输出目录
    QString dbPath;         // 测试用数据库
    bool    capture = true; // 是否抓取界面截图
};

// 返回 0 表示全部通过，非 0 表示存在失败项
int runSelfTest(const SelfTestOptions &opt);

// 连续演示登录 / 查询 / 新增 / 修改 / 删除 / 刷新 / 异常场景，供录制测试视频使用
int runDemo(const DbConfig &cfg);
