/****************************************************************************
**
** Copyright (c) 2014 - 2021 Jolla Ltd.
**
****************************************************************************/

/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "desktopbookmarkwriter.h"
#include "browserpaths.h"
#include "faviconmanager.h"

#include <MDesktopEntry>
#include <QtTest>
#include <QStringList>

class tst_desktopbookmarkwriter : public QObject
{
    Q_OBJECT

public:
    tst_desktopbookmarkwriter(QObject *parent = 0);

    QString writtenDesktopFile(QSignalSpy &spy);

private slots:
    void invalidInput_data();
    void invalidInput();
    void writeDesktopFile_data();
    void writeDesktopFile();
    void webAppId_data();
    void webAppId();
    void webAppDesktopEntry_data();
    void webAppDesktopEntry();
    void webAppDBusService_data();
    void webAppDBusService();
    void saveAsWebAppWritesDesktopAndServiceFiles();
    void saveAsWebAppWarnsWhenServiceFileFails();
    void cleanupTestCase();

private:
    QStringList desktopFiles;
    DesktopBookmarkWriter writer;
};


tst_desktopbookmarkwriter::tst_desktopbookmarkwriter(QObject *parent)
    : QObject(parent)
{
    DesktopBookmarkWriter::setTestModeEnabled(true);
}

QString tst_desktopbookmarkwriter::writtenDesktopFile(QSignalSpy &spy)
{
    if (spy.count() == 0) {
        spy.wait();
    }

    if (spy.count() == 1) {
        QList<QVariant> arguments = spy.takeFirst();
        return arguments.at(0).toString();
    }

    return QString();
}

void tst_desktopbookmarkwriter::invalidInput_data()
{
    QTest::addColumn<QString>("title");
    QTest::addColumn<QString>("link");
    QTest::newRow("empty title") << "" << "http://www.test1.jolla.com";
    QTest::newRow("empty link") << "Test1" << "";
    QTest::newRow("link and title empty") << "" << "";
}

void tst_desktopbookmarkwriter::invalidInput()
{
    QFETCH(QString, title);
    QFETCH(QString, link);
    QSignalSpy savedSpy(&writer, SIGNAL(saved(QString)));
    writer.save(link, title, "hello.png");
    QString desktopFile = writtenDesktopFile(savedSpy);
    QVERIFY(desktopFile.isEmpty());
}

void tst_desktopbookmarkwriter::writeDesktopFile_data()
{
    QTest::addColumn<QString>("inputTitle");
    QTest::addColumn<QString>("outputTitle");
    QTest::addColumn<QString>("inputLink");
    QTest::addColumn<QString>("outputLink");
    QTest::addColumn<QString>("inputIcon");
    QTest::addColumn<QString>("outputIcon");
    QTest::addColumn<QString>("savedDesktopFile");

    QString testPath = BrowserPaths::dataLocation() + '/';

    QTest::newRow("basic default icon") << "Jolla" << "Jolla"
                            << "http://www.test1.jolla.com" << "http://www.test1.jolla.com"
                            << "" << FaviconManager::defaultDesktopBookmarkIcon()
                            << testPath + DesktopBookmarkWriter::desktopFilePattern().arg("Jolla", "0");
    QTest::newRow("duplicate basic default icon") << "Jolla" << "Jolla"
                            << "http://www.test1.jolla.com" << "http://www.test1.jolla.com"
                            << "" << FaviconManager::defaultDesktopBookmarkIcon()
                            << testPath + DesktopBookmarkWriter::desktopFilePattern().arg("Jolla", "1");
    QTest::newRow("title surrounded with spaces") << "   HelloWorld   " << "HelloWorld"
                            << "http://www.test1.jolla.com" << "http://www.test1.jolla.com"
                            << "" << FaviconManager::defaultDesktopBookmarkIcon()
                            << testPath + DesktopBookmarkWriter::desktopFilePattern().arg("HelloWorld", "0");
    QTest::newRow("title spaces inside word") << "   W  o   r  l  d   " << "W  o   r  l  d"
                            << "http://www.test1.jolla.com" << "http://www.test1.jolla.com"
                            << "" << FaviconManager::defaultDesktopBookmarkIcon()
                            << testPath + DesktopBookmarkWriter::desktopFilePattern().arg("W-o-r-l-d", "0");
    QTest::newRow("link surrounded with spaces") << "World" << "World"
                            << "   http://www.test1.jolla.com    " << "http://www.test1.jolla.com"
                            << "" << FaviconManager::defaultDesktopBookmarkIcon()
                            << testPath + DesktopBookmarkWriter::desktopFilePattern().arg("World", "0");
}

void tst_desktopbookmarkwriter::writeDesktopFile()
{
    QFETCH(QString, inputTitle);
    QFETCH(QString, outputTitle);
    QFETCH(QString, inputLink);
    QFETCH(QString, outputLink);
    QFETCH(QString, inputIcon);
    QFETCH(QString, outputIcon);
    QFETCH(QString, savedDesktopFile);

    QSignalSpy savedSpy(&writer, SIGNAL(saved(QString)));
    writer.save(inputLink, inputTitle, inputIcon);
    QString desktopFile = writtenDesktopFile(savedSpy);

    desktopFiles << desktopFile;
    QCOMPARE(savedDesktopFile, desktopFile);

    MDesktopEntry desktopEntry(desktopFile);
    QCOMPARE(desktopEntry.name(), outputTitle);
    QCOMPARE(desktopEntry.url(), outputLink);
    QVERIFY(desktopEntry.icon().startsWith(outputIcon));
    QCOMPARE(desktopEntry.comment(), outputTitle);
}

void tst_desktopbookmarkwriter::webAppId_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("expectedId");

    // First 12 hex digits of SHA-1 over the origin "scheme://host[:port]"
    QTest::newRow("origin") << "https://music.home.joonne.dev" << "14077666a0b5";
    QTest::newRow("path, query and fragment ignored")
            << "https://music.home.joonne.dev/app/#/album?x=1" << "14077666a0b5";
    QTest::newRow("scheme is part of origin") << "http://music.home.joonne.dev" << "801c0de545b2";
    QTest::newRow("port is part of origin") << "https://music.home.joonne.dev:8443/app" << "ef448d21a7bf";
    QTest::newRow("other host") << "https://example.com/" << "327c3fda87ce";
}

void tst_desktopbookmarkwriter::webAppId()
{
    QFETCH(QString, url);
    QFETCH(QString, expectedId);

    QCOMPARE(DesktopBookmarkWriter::webAppId(QUrl(url)), expectedId);
}

void tst_desktopbookmarkwriter::webAppDesktopEntry_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("title");
    QTest::addColumn<QString>("icon");
    QTest::addColumn<QString>("expected");

    const QString navidrome = QStringLiteral(
                "[Desktop Entry]\n"
                "Type=Application\n"
                "Name=Navidrome\n"
                "Icon=/home/user/icon.png\n"
                "Exec=/usr/bin/sailfish-browser -webapp https://music.home.joonne.dev/app/\n"
                "Comment=Navidrome\n"
                "X-Maemo-Service=org.sailfishos.browser.webapp.w14077666a0b5\n"
                "X-Maemo-Object-Path=/ui\n"
                "X-Maemo-Method=org.sailfishos.browser.webapp.w14077666a0b5.openUrl\n"
                "X-Nemo-Application-Type=no-invoker\n"
                "\n"
                "[X-Sailjail]\n"
                "Permissions=WebView;Audio;Internet\n"
                "OrganizationName=org.sailfishos\n"
                "ApplicationName=webapp-14077666a0b5\n");

    QTest::newRow("web app") << "https://music.home.joonne.dev/app/" << "Navidrome"
                             << "/home/user/icon.png" << navidrome;
    QTest::newRow("url and title surrounded with spaces")
            << "  https://music.home.joonne.dev/app/  " << "  Navidrome  "
            << "/home/user/icon.png" << navidrome;
}

void tst_desktopbookmarkwriter::webAppDesktopEntry()
{
    QFETCH(QString, url);
    QFETCH(QString, title);
    QFETCH(QString, icon);
    QFETCH(QString, expected);

    QCOMPARE(DesktopBookmarkWriter::webAppDesktopEntry(url, title, icon), expected);
}

void tst_desktopbookmarkwriter::webAppDBusService_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("expected");

    const QString navidrome = QStringLiteral(
                "[D-BUS Service]\n"
                "Name=org.sailfishos.browser.webapp.w14077666a0b5\n"
                "Exec=/usr/bin/sailfish-browser -webapp https://music.home.joonne.dev/app/\n");

    QTest::newRow("web app") << "https://music.home.joonne.dev/app/" << navidrome;
    QTest::newRow("url surrounded with spaces") << "  https://music.home.joonne.dev/app/  " << navidrome;
}

void tst_desktopbookmarkwriter::webAppDBusService()
{
    QFETCH(QString, url);
    QFETCH(QString, expected);

    QCOMPARE(DesktopBookmarkWriter::webAppDBusService(url), expected);
}

static QString readFile(const QString &path)
{
    QFile file(path);
    return file.open(QFile::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

void tst_desktopbookmarkwriter::saveAsWebAppWritesDesktopAndServiceFiles()
{
    const QString url = QStringLiteral("https://music.home.joonne.dev/app/");
    const QString icon = QStringLiteral("/home/user/icon.png");
    const QString serviceFile = BrowserPaths::dataLocation()
            + QStringLiteral("/dbus-1/services/org.sailfishos.browser.webapp.w14077666a0b5.service");

    QSignalSpy savedSpy(&writer, SIGNAL(saved(QString)));
    writer.saveAsWebApp(url, QStringLiteral("Navidrome"), icon);
    QString desktopFile = writtenDesktopFile(savedSpy);
    desktopFiles << desktopFile << serviceFile;

    QCOMPARE(readFile(desktopFile), DesktopBookmarkWriter::webAppDesktopEntry(url, QStringLiteral("Navidrome"), icon));
    QCOMPARE(readFile(serviceFile), DesktopBookmarkWriter::webAppDBusService(url));
}

void tst_desktopbookmarkwriter::saveAsWebAppWarnsWhenServiceFileFails()
{
    // A plain file where the dbus-1 directory should be makes the .service write fail
    const QString dbusDir = BrowserPaths::dataLocation() + QStringLiteral("/dbus-1");
    QDir(dbusDir).removeRecursively();
    QFile blocker(dbusDir);
    QVERIFY(blocker.open(QFile::WriteOnly));
    blocker.close();

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(
                             QStringLiteral("^Could not write web app D-Bus service file .*"
                                            "org\\.sailfishos\\.browser\\.webapp\\.w14077666a0b5\\.service")));

    QSignalSpy savedSpy(&writer, SIGNAL(saved(QString)));
    writer.saveAsWebApp(QStringLiteral("https://music.home.joonne.dev/app/"), QStringLiteral("Navidrome"),
                        QStringLiteral("/home/user/icon.png"));
    desktopFiles << writtenDesktopFile(savedSpy);

    blocker.remove();
}

void tst_desktopbookmarkwriter::cleanupTestCase()
{
    for (const QString &desktopFile : desktopFiles) {
        QFile file(desktopFile);
        file.remove();
    }
}

QTEST_GUILESS_MAIN(tst_desktopbookmarkwriter)

#include "tst_desktopbookmarkwriter.moc"
