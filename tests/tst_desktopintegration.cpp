#include "desktopintegration.h"

#include <QTest>

// Quoting a program path for the autostart entry's Exec key.
class TestDesktopIntegration : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void execArgument_data()
    {
        QTest::addColumn<QString>("arg");
        QTest::addColumn<QString>("expected");
        QTest::newRow("plain") << QStringLiteral("/home/u/.local/bin/app") << QStringLiteral("/home/u/.local/bin/app");
        QTest::newRow("space") << QStringLiteral("/opt/My Apps/app") << QStringLiteral(R"("/opt/My Apps/app")");
        // Inside quotes " ` $ \ take a backslash, which the string value then doubles.
        QTest::newRow("quote and dollar") << QStringLiteral(R"(/a "b"/$c)") << QStringLiteral(R"("/a \\"b\\"/\\$c")");
        QTest::newRow("backslash") << QStringLiteral(R"(/a\b)") << QStringLiteral(R"("/a\\\\b")");
        QTest::newRow("percent") << QStringLiteral("/a%b") << QStringLiteral("/a%%b");
        QTest::newRow("newline") << QStringLiteral("/a\nb") << QStringLiteral(R"("/a\nb")");
    }

    void execArgument()
    {
        QFETCH(QString, arg);
        QFETCH(QString, expected);
        QCOMPARE(DesktopIntegration::execArgument(arg), expected);
    }
};

QTEST_GUILESS_MAIN(TestDesktopIntegration)
#include "tst_desktopintegration.moc"
