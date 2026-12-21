// SPDX-License-Identifier: GPL-3.0-or-later
#include "terminal/SessionLogger.h"

#include <QFileInfo>

#include <QtTest>

using termx::SessionLogger;

class TstSessionLogger : public QObject {
    Q_OBJECT
private slots:
    void stampsEachLine()
    {
        QByteArray out;
        bool atStart = true;
        SessionLogger::appendStamped("a\nb", "[T] ", atStart, out);
        QCOMPARE(out, QByteArray("[T] a\n[T] b"));
        QVERIFY(!atStart);
        // A line continued in the next chunk is not stamped twice.
        SessionLogger::appendStamped("c\n", "[U] ", atStart, out);
        QCOMPARE(out, QByteArray("[T] a\n[T] bc\n"));
        QVERIFY(atStart);
        SessionLogger::appendStamped("\n", "[V] ", atStart, out);
        QCOMPARE(out, QByteArray("[T] a\n[T] bc\n[V] \n"));
    }

    void writesStampedFile()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("s.log"));
        {
            SessionLogger log;
            log.setTimestamps(true);
            QVERIFY(log.start(path));
            log.write("\x1b[32mshow version\x1b[0m\r\nCisco IOS\r\n");
            log.stop();
        }
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QList<QByteArray> lines = f.readAll().split('\n');
        static const QRegularExpression stamp(QStringLiteral(R"(^\[\d{4}-\d\d-\d\d \d\d:\d\d:\d\d\.\d{3}\] )"));
        int stamped = 0;
        for (const QByteArray &l : lines) {
            if (l.contains("show version") || l.contains("Cisco IOS")) {
                QVERIFY2(stamp.match(QString::fromUtf8(l)).hasMatch(), l.constData());
                ++stamped;
            }
        }
        QCOMPARE(stamped, 2);
    }

    void defaultPathIsAValidFileName()
    {
        // Session names come from users, imports and OSC titles: control characters
        // (ESC, BEL, DEL...) are not allowed in Windows file names, so logging failed.
        const QString path = SessionLogger::defaultPath(QStringLiteral("/logs"),
                                                        QStringLiteral("R1\x1b[31m\x07" "core\x7f sw:1/2\tA"));
        const QString name = QFileInfo(path).fileName();
        for (const QChar c : name)
            QVERIFY2(c.unicode() >= 0x20 && c.unicode() != 0x7f, qPrintable(name));
        for (const char *bad : {"\\", "/", ":", "*", "?", "\"", "<", ">", "|", " "})
            QVERIFY2(!name.contains(QLatin1String(bad)), qPrintable(name));
        QVERIFY2(name.startsWith(QLatin1String("R1_[31m_core_sw_1_2_A_")), qPrintable(name));
        QVERIFY(name.endsWith(QLatin1String(".log")));
        QCOMPARE(QFileInfo(path).path(), QStringLiteral("/logs"));

        // Only separators: still a usable name.
        QVERIFY(QFileInfo(SessionLogger::defaultPath(QStringLiteral("/logs"), QStringLiteral("\x01\x02")))
                    .fileName().startsWith(QLatin1String("session_")));
    }
};

QTEST_GUILESS_MAIN(TstSessionLogger)
#include "tst_sessionlogger.moc"
