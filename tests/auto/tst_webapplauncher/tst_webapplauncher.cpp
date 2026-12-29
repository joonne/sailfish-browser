/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "webapplauncher.h"
#include "browserappinfo.h"

#include <QtTest>

class tst_webapplauncher : public QObject
{
    Q_OBJECT

private slots:
    void url_data();
    void url();
    void startCommand();
    void instanceSocket();
    void openWithoutUrlDoesNothing();
    void openHandsOverToRunningWebApp();
    void openStartsWebAppThatIsNotRunning();
};

void tst_webapplauncher::url_data()
{
    QTest::addColumn<QStringList>("arguments");
    QTest::addColumn<QString>("expectedUrl");

    QTest::newRow("none") << QStringList() << "";
    // The launcher's X-Maemo-Fixed-Args
    QTest::newRow("web app") << QStringList{"https://music.home.joonne.dev/app/"}
                             << "https://music.home.joonne.dev/app/";
}

void tst_webapplauncher::url()
{
    QFETCH(QStringList, arguments);
    QFETCH(QString, expectedUrl);

    QCOMPARE(WebAppLauncher::url(arguments), expectedUrl);
}

// Runs under the sandbox sailfish-browser-webapp.desktop declares, which only
// accepts its "sailfish-browser-webapp %U" command line
void tst_webapplauncher::startCommand()
{
    QCOMPARE(WebAppLauncher::startCommand(QStringLiteral("https://music.home.joonne.dev/app/")),
             (QStringList{"/usr/bin/sailjail", "--profile=sailfish-browser-webapp", "--",
                          "/usr/bin/sailfish-browser-webapp", "webapp:https://music.home.joonne.dev/app/"}));
}

// The socket the running web app listens on, which it derives from its own
// URL and data location
void tst_webapplauncher::instanceSocket()
{
    const QString url = QStringLiteral("https://music.home.joonne.dev/app/#/album/recentlyAdded");
    const QString dataLocation = QStringLiteral("/home/user/.local/share");

    QCOMPARE(WebAppLauncher::instanceSocket(dataLocation, url),
             BrowserAppInfo::webAppInstanceSocket(
                 BrowserAppInfo::webAppProfile(dataLocation, BrowserAppInfo::webAppId(QUrl(url)))));
}

void tst_webapplauncher::openWithoutUrlDoesNothing()
{
    int handOvers = 0;
    int starts = 0;

    const bool opened = WebAppLauncher::open(QStringList(), QStringLiteral("/home/user/.local/share"),
                                             [&](const QString &) { ++handOvers; return true; },
                                             [&](const QStringList &) { ++starts; return true; });

    QVERIFY(!opened);
    QCOMPARE(handOvers, 0);
    QCOMPARE(starts, 0);
}

void tst_webapplauncher::openHandsOverToRunningWebApp()
{
    const QString url = QStringLiteral("https://music.home.joonne.dev/app/");
    const QString dataLocation = QStringLiteral("/home/user/.local/share");
    QStringList handedOverTo;
    int starts = 0;

    const bool opened = WebAppLauncher::open(QStringList{url}, dataLocation,
                                             [&](const QString &socket) { handedOverTo << socket; return true; },
                                             [&](const QStringList &) { ++starts; return true; });

    QVERIFY(opened);
    QCOMPARE(handedOverTo, QStringList{WebAppLauncher::instanceSocket(dataLocation, url)});
    QCOMPARE(starts, 0);
}

void tst_webapplauncher::openStartsWebAppThatIsNotRunning()
{
    const QString url = QStringLiteral("https://music.home.joonne.dev/app/");
    QList<QStringList> started;

    const bool opened = WebAppLauncher::open(QStringList{url}, QStringLiteral("/home/user/.local/share"),
                                             [](const QString &) { return false; },
                                             [&](const QStringList &command) { started << command; return true; });

    QVERIFY(opened);
    QCOMPARE(started, QList<QStringList>{WebAppLauncher::startCommand(url)});
}

QTEST_GUILESS_MAIN(tst_webapplauncher)

#include "tst_webapplauncher.moc"
