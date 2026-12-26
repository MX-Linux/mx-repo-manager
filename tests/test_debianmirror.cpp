#include <QTest>

#include "debianmirror.h"

class TestDebianMirror : public QObject
{
    Q_OBJECT

private slots:
    void legacyListKeepsCommentsAndUnrelatedSources()
    {
        const QByteArray unchanged =
            "deb http://deb.debian.org/debian trixie-security main\n"
            "deb [signed-by=/usr/share/keyrings/vendor.gpg] https://vendor.example/debian trixie main\n"
            "deb https://third.example/debian trixie main\n";
        const QByteArray input =
            "  # deb-src [arch=amd64] http://deb.debian.org/debian/  trixie main # disabled\r\n"
            "deb https://old.example/archive trixie-updates main\n";
        const QByteArray expected =
            "  # deb-src [arch=amd64] https://new.example/debian/  trixie main # disabled\r\n"
            "deb https://new.example/debian trixie-updates main\n";
        QCOMPARE(switchDebianMirror(input + unchanged, false, "https://new.example/debian",
                                    "https://old.example/archive/", false), expected + unchanged);
    }

    void deb822RewritesOnlyArchiveUrisAcrossContinuations()
    {
        const QByteArray header = "Types: deb deb-src\nEnabled: no\n";
        const QByteArray input =
            "URIs: http://ftp.debian.org/debian   https://deb.debian.org/debian/\n"
            "# keep this comment\n"
            "  https://mirror.example/debian\n";
        const QByteArray expected =
            "URIs: https://new.example.org/mirror   https://new.example.org/mirror/\n"
            "# keep this comment\n"
            "  https://new.example.org/mirror\n";
        const QByteArray rest =
            "Suites: trixie trixie-updates\nComponents: main\n"
            "Signed-By: /usr/share/keyrings/debian-archive-keyring.gpg\n\n"
            "Types: deb\nURIs: http://deb.debian.org/debian\nSuites:\n trixie-security\nComponents: main\n\n"
            "Types: deb\nURIs: https://vendor.example/debian\nSuites: trixie\nComponents: main\n"
            "Signed-By: /usr/share/keyrings/vendor.gpg";
        QCOMPARE(switchDebianMirror(header + input + rest, true, "https://new.example.org/mirror", {}, true),
                 header + expected + rest);
    }

    void dedicatedFileRequiresStandardComponentsForUnknownMirrors()
    {
        const QByteArray input =
            "deb https://mirror.example/debian trixie main non-free-firmware\n"
            "deb https://other.example/debian trixie main vendor\n";
        const QByteArray expected =
            "deb https://new.example/debian trixie main non-free-firmware\n"
            "deb https://other.example/debian trixie main vendor\n";
        QCOMPARE(switchDebianMirror(input, false, "https://new.example/debian", {}, true), expected);
        QCOMPARE(switchDebianMirror(input, false, "https://new.example/debian", {}, false), input);
    }
};

QTEST_APPLESS_MAIN(TestDebianMirror)
#include "test_debianmirror.moc"
