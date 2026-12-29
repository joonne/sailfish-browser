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
    void webAppDesktopEntryFixedArgs_data();
    void webAppDesktopEntryFixedArgs();
    void saveAsWebAppWritesDesktopFile();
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
                "Comment=Navidrome\n"
                // Calls the web app launcher service instead of starting a
                // process, so lipstick shows no empty cover while the running
                // web app comes to the front. The service name must not start
                // with org.sailfishos.browser, which lipstick takes for the
                // browser app and shows that app's loading cover
                "X-Maemo-Service=org.sailfishos.webapplauncher\n"
                "X-Maemo-Object-Path=/\n"
                "X-Maemo-Method=org.sailfishos.webapplauncher.open\n"
                "X-Maemo-Fixed-Args=https://music.home.joonne.dev/app/\n"
                // Web apps share one executable, which the launcher matches
                // running apps by
                "X-Nemo-Single-Instance=no\n");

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

void tst_desktopbookmarkwriter::webAppDesktopEntryFixedArgs_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("expectedArgument");

    // The URL goes to the launcher service as it is: no Exec field codes or
    // quoting apply, and percent-encoding leaves no string escapes to make
    QTest::newRow("query and fragment") << "https://h.example/app/?a=1&b=2#/x"
                                        << "https://h.example/app/?a=1&b=2#/x";
    QTest::newRow("percent encoded") << "https://h.example/a%20b" << "https://h.example/a%20b";
    QTest::newRow("space") << "https://h.example/a b" << "https://h.example/a%20b";
    QTest::newRow("double quote") << "https://h.example/a\"b" << "https://h.example/a%22b";
    QTest::newRow("dollar") << "https://h.example/?p=$x" << "https://h.example/?p=$x";
    // Fixed args are a ";" separated list, so a ";" would split the URL
    QTest::newRow("semicolon") << "https://h.example/a;b?c=1;2" << "https://h.example/a%3Bb?c=1%3B2";
}

void tst_desktopbookmarkwriter::webAppDesktopEntryFixedArgs()
{
    QFETCH(QString, url);
    QFETCH(QString, expectedArgument);

    const QStringList lines = DesktopBookmarkWriter::webAppDesktopEntry(url, QStringLiteral("T"), QString())
            .split(QLatin1Char('\n'));
    const QString prefix = QStringLiteral("X-Maemo-Fixed-Args=");
    const QStringList fixedArgs = lines.filter(QRegularExpression(QStringLiteral("^X-Maemo-Fixed-Args=")));
    QCOMPARE(fixedArgs.size(), 1);
    QCOMPARE(fixedArgs.first().mid(prefix.size()), expectedArgument);
}

static QString readFile(const QString &path)
{
    QFile file(path);
    return file.open(QFile::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

void tst_desktopbookmarkwriter::saveAsWebAppWritesDesktopFile()
{
    const QString url = QStringLiteral("https://music.home.joonne.dev/app/");
    const QString icon = QStringLiteral("/home/user/icon.png");

    QSignalSpy savedSpy(&writer, SIGNAL(saved(QString)));
    writer.saveAsWebApp(url, QStringLiteral("Navidrome"), icon);
    QString desktopFile = writtenDesktopFile(savedSpy);
    desktopFiles << desktopFile;

    QCOMPARE(readFile(desktopFile), DesktopBookmarkWriter::webAppDesktopEntry(url, QStringLiteral("Navidrome"), icon));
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
