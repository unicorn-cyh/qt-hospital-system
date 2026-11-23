// ============================================================
// main.cpp —— 程序入口
// 用法：
//   HospitalSystem.exe                         正常运行
//   HospitalSystem.exe --db <path>             指定 SQLite 数据库文件
//   HospitalSystem.exe --selftest --out <dir>  自动验证 + 生成界面截图
//   HospitalSystem.exe --offscreen             无界面平台（自动化截图用）
// ============================================================
#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QStringList>
#include <QByteArray>
#include <QFontDatabase>
#include <QGuiApplication>

#include "MainWindow.h"
#include "DatabaseManager.h"
#include "SelfTest.h"

namespace {

QString projectRoot()
{
    QDir dir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 6; ++i) {
        if (QFileInfo::exists(dir.filePath(QStringLiteral("sql/schema.sql"))))
            return dir.absolutePath();
        if (!dir.cdUp()) break;
    }
    return QCoreApplication::applicationDirPath();
}

// offscreen 平台不会自动加载系统字体，中文会渲染成方块，需要手动注册
void ensureChineseFonts()
{
    if (!QGuiApplication::platformName().contains(QLatin1String("offscreen"),
                                                  Qt::CaseInsensitive))
        return;
    if (qEnvironmentVariableIsEmpty("QT_QPA_FONTDIR")) {
        const QString winDir = QString::fromLocal8Bit(qgetenv("WINDIR"));
        if (!winDir.isEmpty())
            qputenv("QT_QPA_FONTDIR", (winDir + QStringLiteral("/Fonts")).toLocal8Bit());
    }
    const QString fontsDir = QString::fromLocal8Bit(qgetenv("QT_QPA_FONTDIR"));
    for (const QString &f : {QStringLiteral("msyh.ttc"), QStringLiteral("simhei.ttf"),
                             QStringLiteral("simsun.ttc"), QStringLiteral("Deng.ttf"),
                             QStringLiteral("msyhbd.ttc")}) {
        const QString path = fontsDir + QLatin1Char('/') + f;
        if (QFileInfo::exists(path))
            QFontDatabase::addApplicationFont(path);
    }
}

QString argValue(const QStringList &args, const QString &key, const QString &fallback = {})
{
    const int i = args.indexOf(key);
    return (i >= 0 && i + 1 < args.size()) ? args.at(i + 1) : fallback;
}

} // namespace

int main(int argc, char *argv[])
{
    // --offscreen 必须在 QApplication 创建之前设置；--selftest 默认使用真实 windows
    // 平台，以获得正确的中文字体渲染和更真实的界面截图。
    for (int i = 1; i < argc; ++i) {
        if (QString::fromLocal8Bit(argv[i]) == QLatin1String("--offscreen"))
            qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
    }

    QApplication app(argc, argv);
    ensureChineseFonts();
    QApplication::setApplicationName(QStringLiteral("HospitalSystem"));
    QApplication::setApplicationVersion(QStringLiteral("1.0"));
    QApplication::setOrganizationName(QStringLiteral("DGUT"));

    const QStringList args = QApplication::arguments();
    const QString root = projectRoot();
    const bool selfTest = args.contains(QStringLiteral("--selftest"));

    if (selfTest) {
        SelfTestOptions opt;
        opt.outputDir = argValue(args, QStringLiteral("--out"),
                                 root + QStringLiteral("/docs"));
        opt.dbPath    = argValue(args, QStringLiteral("--db"),
                                 root + QStringLiteral("/data/selftest.db"));
        opt.capture   = !args.contains(QStringLiteral("--no-capture"));
        return runSelfTest(opt);
    }

    const QString dataDir = root + QStringLiteral("/data");
    QDir().mkpath(dataDir);

    if (args.contains(QStringLiteral("--demo"))) {
        DbConfig demoCfg;
        demoCfg.name = argValue(args, QStringLiteral("--db"),
                                dataDir + QStringLiteral("/demo.db"));
        return runDemo(demoCfg);
    }

    DbConfig cfg;
    cfg.name = argValue(args, QStringLiteral("--db"),
                        dataDir + QStringLiteral("/hospital.db"));

    MainWindow win;
    win.show();
    win.connectDatabase(cfg, true);      // 失败时弹出明确提示并进入「数据库不可用」状态
    return QApplication::exec();
}
