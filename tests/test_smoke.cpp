#include <QtTest/QtTest>

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QTemporaryDir>

#include "core/AppInfo.h"
#include "ui/MainWindow.h"
#include "ui/ToolboxPanel.h"

#include <QPushButton>

class TestSmoke : public QObject
{
    Q_OBJECT

private slots:
    void appInfoValues();
    void mainWindowConstructs();
    void themeToggleSwitchesDarkAndLight();
};

void TestSmoke::appInfoValues()
{
    QCOMPARE(AppInfo::appName(), QStringLiteral("Incident Room"));
    QVERIFY(!AppInfo::organizationName().isEmpty());
    QVERIFY(!AppInfo::appVersion().isEmpty());
    QCOMPARE(AppInfo::challengesDirName(), QStringLiteral("challenges"));
}

void TestSmoke::mainWindowConstructs()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = QDir(tempDir.path()).filePath(QStringLiteral("smoke.db"));
    const QString chDir = QDir(tempDir.path()).filePath(QStringLiteral("challenges"));
    QVERIFY(QDir().mkpath(chDir));

    MainWindow window(dbPath, chDir);
    QVERIFY2(window.isInitialized(), qPrintable(window.initError()));
    QCOMPARE(window.windowTitle(), AppInfo::appName());
    QVERIFY(window.minimumWidth() >= 800);
    QVERIFY(window.minimumHeight() >= 540);
}

void TestSmoke::themeToggleSwitchesDarkAndLight()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = QDir(tempDir.path()).filePath(QStringLiteral("theme.db"));
    const QString chDir = QDir(tempDir.path()).filePath(QStringLiteral("challenges"));
    QVERIFY(QDir().mkpath(chDir));

    MainWindow window(dbPath, chDir);
    QVERIFY(window.isInitialized());
    window.show();
    QVERIFY(window.isDarkTheme());
    QVERIFY(!window.styleSheet().isEmpty());

    QAction *toggle = window.findChild<QAction *>(QStringLiteral("themeToggleAction"));
    QVERIFY(toggle != nullptr);
    toggle->trigger();
    QVERIFY(!window.isDarkTheme());
    QVERIFY(!window.styleSheet().isEmpty());

    toggle->trigger();
    QVERIFY(window.isDarkTheme());

    window.toolboxPanel()->show();
    QApplication::processEvents();
    QVERIFY(window.toolboxPanel()->isVisible());
    QTest::mouseClick(window.toolboxPanel()->closeButton(), Qt::LeftButton);
    QVERIFY(!window.toolboxPanel()->isVisible());
}

QTEST_MAIN(TestSmoke)
#include "test_smoke.moc"
