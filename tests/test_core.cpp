#include "core/Countries.h"
#include "core/NmParse.h"
#include "core/Ovpn.h"

#include <QtTest>

using namespace ghostlink;

class CoreTest : public QObject
{
    Q_OBJECT
private slots:
    void countryFromHost()
    {
        QCOMPARE(countryCodeFromHost("87-1-fr.cg-dialup.net"), QString("FR"));
        QCOMPARE(countryCodeFromHost("12-3-DE.cg-dialup.net"), QString("DE"));
        QCOMPARE(countryCodeFromHost("example.com"), QString());
        QCOMPARE(countryName("fr"), QString("France"));
        QCOMPARE(countryName("ZZ"), QString("ZZ"));
        QCOMPARE(flagEmoji("FR"), QString::fromUtf8("🇫🇷"));
        QCOMPARE(flagEmoji("UK"), QString::fromUtf8("🇬🇧"));
        QCOMPARE(flagEmoji(""), QString::fromUtf8("🌐"));
    }

    void terseSplit()
    {
        QCOMPARE(splitTerse("a:b\\:c:d"), (QStringList{"a", "b:c", "d"}));
        QCOMPARE(splitTerse("x\\\\:y"), (QStringList{"x\\", "y"}));
    }

    void profiles()
    {
        const QString out =
            "08fd4a13-a2a3-499a-8437-0c6ece557cc6\n"
            "CyberGhost-FR\n"
            "auth = SHA256, ca = /x/ca.crt, password-flags = 1, remote = 87-1-fr.cg-dialup.net\\:443, "
            "remote-cert-tls = server\n"
            "\n"
            "85f6957c-ab49-4f74-adcc-b0f0358a7518\n"
            "Other VPN\n"
            "ca = /y/ca.crt, remote = vpn.example.org\\:1194\n";
        const auto list = parseProfiles(out);
        QCOMPARE(list.size(), 1);
        QCOMPARE(list[0].uuid, QString("08fd4a13-a2a3-499a-8437-0c6ece557cc6"));
        QCOMPARE(list[0].name, QString("CyberGhost-FR"));
        QCOMPARE(list[0].host, QString("87-1-fr.cg-dialup.net"));
        QCOMPARE(list[0].countryCode, QString("FR"));
        QCOMPARE(remoteFromVpnData("remote-cert-tls = server, remote = h.cg-dialup.net\\:443"),
                 QString("h.cg-dialup.net"));
    }

    void active()
    {
        const auto list = parseActive("aaa:vpn:activated\nbbb:802-11-wireless:activated\n");
        QCOMPARE(list.size(), 2);
        QCOMPARE(list[0].type, QString("vpn"));
        QCOMPARE(list[0].state, QString("activated"));
    }

    void importUuid()
    {
        QCOMPARE(uuidFromImportOutput("Connection 'x' (C94E5194-0ac1-4a20-aa39-d29a795d1185) successfully added."),
                 QString("c94e5194-0ac1-4a20-aa39-d29a795d1185"));
        QCOMPARE(uuidFromImportOutput("Error"), QString());
    }

    void sanitizeGood()
    {
        const QString cfg =
            "client\nremote 87-1-fr.cg-dialup.net 443\ndev tun\nproto udp\nauth-user-pass\n"
            "script-security 2\nca ca.crt\ncert client.crt\nkey client.key\n";
        const auto r = sanitizeOvpn(cfg);
        QVERIFY2(r.ok, qPrintable(r.error));
        QCOMPARE(r.info.remoteHost, QString("87-1-fr.cg-dialup.net"));
        QCOMPARE(r.info.remotePort, 443);
        QCOMPARE(r.info.proto, QString("udp"));
        QCOMPARE(r.info.referencedFiles, (QStringList{"ca.crt", "client.crt", "client.key"}));
        QVERIFY(!r.text.contains("script-security"));
    }

    void sanitizeInline()
    {
        const QString cfg = "client\r\nremote h.cg-dialup.net 443\r\n<ca>\r\nup /bin/sh\r\n</ca>\r\n";
        const auto r = sanitizeOvpn(cfg);
        QVERIFY2(r.ok, qPrintable(r.error)); // "up" inside an inline block is data
    }

    void sanitizeRejects_data()
    {
        QTest::addColumn<QString>("cfg");
        QTest::newRow("up") << "client\nremote h.cg-dialup.net 443\nup /tmp/evil.sh\n";
        QTest::newRow("plugin") << "client\nremote h 443\nplugin /lib/x.so\n";
        QTest::newRow("path") << "client\nremote h 443\nca /etc/shadow\n";
        QTest::newRow("dotdot") << "client\nremote h 443\nkey ../key\n";
        QTest::newRow("noremote") << "client\ndev tun\n";
        QTest::newRow("noclient") << "remote h 443\n";
        QTest::newRow("badhost") << "client\nremote h;rm 443\n";
        QTest::newRow("unclosed") << "client\nremote h 443\n<ca>\nxx\n";
    }
    void sanitizeRejects()
    {
        QFETCH(QString, cfg);
        QVERIFY(!sanitizeOvpn(cfg).ok);
    }

    void archiveEntries()
    {
        QVERIFY(isSafeArchiveEntry("openvpn.ovpn"));
        QVERIFY(isSafeArchiveEntry("client.key"));
        QVERIFY(!isSafeArchiveEntry("../client.key"));
        QVERIFY(!isSafeArchiveEntry("dir/client.key"));
        QVERIFY(!isSafeArchiveEntry(".hidden.crt"));
        QVERIFY(!isSafeArchiveEntry("run.sh"));
    }
};

QTEST_GUILESS_MAIN(CoreTest)
#include "test_core.moc"
