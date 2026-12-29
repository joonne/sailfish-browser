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

QTEST_GUILESS_MAIN(tst_webapplauncher)

#include "tst_webapplauncher.moc"
