// SPDX-License-Identifier: GPL-3.0-or-later
#include "history/CommandCapture.h"
#include "terminal/VtScreen.h"

#include <QtTest>

using termx::CommandCapture;
using termx::VtScreen;

class TstCommandCapture : public QObject {
    Q_OBJECT
private:
    // Simulates a shell that echoes what the user types.
    static QString typeAndEnter(VtScreen &s, CommandCapture &cap, const QString &cmd)
    {
        for (QChar c : cmd) {
            cap.onKey(s, false, true, QString(c), false);
            const QByteArray b = QString(c).toUtf8();
            s.feed(b.constData(), size_t(b.size()));
        }
        const auto r = cap.onKey(s, true, false, QStringLiteral("\r"), false);
        s.feed("\r\n", 2);
        return r.valid ? r.command : QString();
    }

private slots:
    void stripsCommonPrompts_data()
    {
        QTest::addColumn<QString>("line");
        QTest::addColumn<QString>("command");
        QTest::newRow("bash") << "kien@web01:~/app$ git status" << "git status";
        QTest::newRow("root") << "root@vm:~# ls -la" << "ls -la";
        QTest::newRow("rhel") << "[admin@db01 ~]$ df -h" << "df -h";
        QTest::newRow("cisco") << "SW-CORE-01#show ip int brief" << "show ip int brief";
        QTest::newRow("cisco-cfg") << "SW-CORE-01(config-if)# shutdown" << "shutdown";
        QTest::newRow("huawei") << "<HUAWEI>display version" << "display version";
        QTest::newRow("huawei-sys") << "[~HUAWEI-GigabitEthernet0/0/1]undo shutdown" << "undo shutdown";
        QTest::newRow("powershell") << "PS C:\\Users\\kien> Get-Process" << "Get-Process";
        QTest::newRow("cmd") << "C:\\Windows\\System32>ipconfig /all" << "ipconfig /all";
    }

    void stripsCommonPrompts()
    {
        QFETCH(QString, line);
        QFETCH(QString, command);
        bool matched = false;
        QCOMPARE(CommandCapture::stripPrompt(line, CommandCapture::defaultPromptPatterns(), &matched), command);
        QVERIFY(matched);
    }

    void secretPrompts()
    {
        QVERIFY(CommandCapture::looksLikeSecretPrompt(QStringLiteral("Password: ")));
        QVERIFY(CommandCapture::looksLikeSecretPrompt(QStringLiteral("[sudo] password for kien: ")));
        QVERIFY(CommandCapture::looksLikeSecretPrompt(QStringLiteral("Enter passphrase for key '/root/.ssh/id_ed25519': ")));
        QVERIFY(!CommandCapture::looksLikeSecretPrompt(QStringLiteral("root@vm:~# ")));
        QVERIFY(!CommandCapture::looksLikeSecretPrompt(QStringLiteral("Router#show spinning")));
    }

    void secretCommandsAreNotRecorded()
    {
        QVERIFY(CommandCapture::shouldRecord(QStringLiteral("ping 8.8.8.8")));
        QVERIFY(!CommandCapture::shouldRecord(QStringLiteral("mysql -u root --password=hunter2")));
        QVERIFY(!CommandCapture::shouldRecord(QStringLiteral("export API_KEY=abc")));
        QVERIFY(!CommandCapture::shouldRecord(QStringLiteral("sshpass -p secret ssh host")));
        QVERIFY(!CommandCapture::shouldRecord(QString()));
    }

    void secretPatterns_data()
    {
        QTest::addColumn<QString>("cmd");
        QTest::addColumn<bool>("record");
        // Network devices (Cisco IOS/NX-OS, Huawei, Juniper, FortiGate)
        QTest::newRow("enable secret") << "enable secret 5 $1$abcd$xyz" << false;
        QTest::newRow("enable password") << "enable password cisco123" << false;
        QTest::newRow("username secret") << "username admin privilege 15 secret S3cret!" << false;
        QTest::newRow("username password") << "username admin password 0 hunter2" << false;
        QTest::newRow("line password") << "password 7 0822455D0A16" << false;
        QTest::newRow("snmp community") << "snmp-server community public RO" << false;
        QTest::newRow("tacacs key") << "tacacs-server host 10.0.0.5 key T4cacs" << false;
        QTest::newRow("radius key") << "key 7 045802150C2E" << false;
        QTest::newRow("key-string") << "key-string MyKey" << false;
        QTest::newRow("isakmp key") << "crypto isakmp key vpnkey address 1.2.3.4" << false;
        QTest::newRow("bgp password") << "neighbor 10.1.1.1 password bgpSecret" << false;
        QTest::newRow("ospf md5") << "ip ospf message-digest-key 1 md5 ospfkey" << false;
        QTest::newRow("huawei local-user") << "local-user admin password irreversible-cipher Huawei@123" << false;
        QTest::newRow("huawei snmp") << "snmp-agent community read cipher Public@123" << false;
        QTest::newRow("juniper") << "set system login user ops authentication encrypted-password \"$6$x\"" << false;
        QTest::newRow("fortigate psk") << "set psksecret Fort1Psk" << false;
        QTest::newRow("wifi psk") << "pre-shared-key ascii wifi-pass" << false;
        // Shells and tools
        QTest::newRow("aws env") << "export AWS_SECRET_ACCESS_KEY=abc123" << false;
        QTest::newRow("token env") << "GITHUB_TOKEN=ghp_x git push" << false;
        QTest::newRow("token flag") << "vault login --token s.abcdef" << false;
        QTest::newRow("api-key flag") << "tool --api-key=xyz run" << false;
        QTest::newRow("mysql inline") << "mysql -u root -pHunter2 db" << false;
        QTest::newRow("url creds") << "git clone https://bob:pa55@git.example.com/x.git" << false;
        QTest::newRow("curl user") << "curl -u admin:admin http://10.0.0.1/api" << false;
        QTest::newRow("bearer") << "curl -H 'Authorization: Bearer eyJ' https://api" << false;
        // Ordinary commands stay in the history
        QTest::newRow("show run") << "show running-config" << true;
        QTest::newRow("include password") << "show running-config | include password" << true;
        QTest::newRow("ssh port") << "ssh -p 2222 admin@10.0.0.1" << true;
        QTest::newRow("mysql prompt") << "mysql -u root -p mydb" << true;
        QTest::newRow("sudo -u") << "sudo -u postgres psql" << true;
        QTest::newRow("docker -u") << "docker run -u 1000:1000 alpine" << true;
        QTest::newRow("libsecret") << "sudo apt install libsecret-1-dev" << true;
        QTest::newRow("apt-key") << "apt-key list" << true;
        QTest::newRow("ssh-keygen") << "ssh-keygen -t ed25519 -f ~/.ssh/id_ed25519" << true;
        QTest::newRow("show snmp community") << "show snmp community" << true;
        QTest::newRow("git push") << "git push origin main" << true;
        QTest::newRow("plain url") << "curl https://example.com/a:b" << true;
    }

    void secretPatterns()
    {
        QFETCH(QString, cmd);
        QFETCH(bool, record);
        QCOMPARE(CommandCapture::shouldRecord(cmd), record);
    }

    void capturesFromScreen()
    {
        VtScreen s(24, 80, 1000);
        CommandCapture cap;
        s.feed("root@vm:~# ", 11);
        QCOMPARE(typeAndEnter(s, cap, QStringLiteral("uname -a")), QStringLiteral("uname -a"));
        s.feed("Linux\r\nroot@vm:~# ", 18);
        QCOMPARE(typeAndEnter(s, cap, QStringLiteral("show run")), QStringLiteral("show run"));
    }

    void tabCompletionIsReadFromScreen()
    {
        VtScreen s(24, 80, 1000);
        CommandCapture cap;
        s.feed("Router#", 7);
        cap.onKey(s, false, true, QStringLiteral("s"), false);
        s.feed("s", 1);
        cap.onKey(s, false, true, QStringLiteral("h"), false);
        s.feed("h", 1);
        cap.onKey(s, false, false, QStringLiteral("\t"), true);
        s.feed("ow ", 3);   // device completes the word
        cap.onKey(s, false, true, QStringLiteral("v"), false);
        s.feed("v", 1);
        const auto r = cap.onKey(s, true, false, QStringLiteral("\r"), false);
        QVERIFY(r.valid);
        QCOMPARE(r.command, QStringLiteral("show v"));
    }

    void noEchoInputIsSkipped()
    {
        VtScreen s(24, 80, 1000);
        CommandCapture cap;
        s.feed("Password: ", 10);
        for (QChar c : QStringLiteral("hunter2"))
            cap.onKey(s, false, true, QString(c), false);   // nothing echoed
        const auto r = cap.onKey(s, true, false, QStringLiteral("\r"), false);
        QVERIFY(!r.valid);
    }

    void ctrlCResets()
    {
        VtScreen s(24, 80, 1000);
        CommandCapture cap;
        s.feed("$ ", 2);
        cap.onKey(s, false, true, QStringLiteral("x"), false);
        QVERIFY(cap.hasAnchor());
        cap.onKey(s, false, false, QStringLiteral("\x03"), false);
        QVERIFY(!cap.hasAnchor());
    }
};

QTEST_GUILESS_MAIN(TstCommandCapture)
#include "tst_commandcapture.moc"
