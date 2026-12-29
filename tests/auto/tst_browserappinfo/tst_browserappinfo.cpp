/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "browserappinfo.h"

#include <QtTest>
#include <QStandardPaths>
#include <QStringList>

class tst_browserappinfo : public QObject
{
    Q_OBJECT

private slots:
    void webAppUrl_data();
    void webAppUrl();
    void webAppLocation_data();
    void webAppLocation();
    void webAppProfileIsTheWebAppsDataLocation();
    void webAppInstanceSocket();
};

void tst_browserappinfo::webAppUrl_data()
{
    const QString app = QStringLiteral("/usr/bin/sailfish-browser");

    QTest::addColumn<QStringList>("arguments");
    QTest::addColumn<QString>("expectedUrl");

    QTest::newRow("no arguments") << QStringList{app} << "";
    QTest::newRow("browser url") << QStringList{app, "https://example.com/"} << "";
    QTest::newRow("webapp option") << QStringList{app, "-webapp", "https://music.home.joonne.dev/app/"}
                                   << "https://music.home.joonne.dev/app/";
    QTest::newRow("webapp option without url") << QStringList{app, "-webapp"} << "";
    // Single URL-shaped argument, which the browser's sailjail profile accepts
    QTest::newRow("webapp url") << QStringList{app, "webapp:https://music.home.joonne.dev/app/"}
                                << "https://music.home.joonne.dev/app/";
    QTest::newRow("webapp url without target") << QStringList{app, "webapp:"} << "";
}

void tst_browserappinfo::webAppUrl()
{
    QFETCH(QStringList, arguments);
    QFETCH(QString, expectedUrl);

    QCOMPARE(BrowserAppInfo::webAppUrl(arguments), expectedUrl);
}

void tst_browserappinfo::webAppLocation_data()
{
    QTest::addColumn<QString>("webAppId");
    QTest::addColumn<QString>("expectedLocation");

    QTest::newRow("browser") << "" << "browser";
    // Used as the application name, so a web app's data, cache and one-time
    // engine preferences live in its own folder inside the browser's sandbox
    QTest::newRow("web app") << "14077666a0b5" << "browser/webapps/14077666a0b5";
}

void tst_browserappinfo::webAppLocation()
{
    QFETCH(QString, webAppId);
    QFETCH(QString, expectedLocation);

    QCOMPARE(BrowserAppInfo::webAppLocation(QStringLiteral("browser"), webAppId), expectedLocation);
}

// The web app launcher runs outside the sandbox and has to find the folder
// the web app itself sees as its data location
void tst_browserappinfo::webAppProfileIsTheWebAppsDataLocation()
{
    const QString webAppId = QStringLiteral("14077666a0b5");
    QCoreApplication::setOrganizationName(QStringLiteral("org.sailfishos"));
    QCoreApplication::setApplicationName(BrowserAppInfo::webAppLocation(QStringLiteral("browser"), webAppId));

    QCOMPARE(BrowserAppInfo::webAppProfile(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation),
                                           webAppId),
             QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
}

void tst_browserappinfo::webAppInstanceSocket()
{
    QCOMPARE(BrowserAppInfo::webAppInstanceSocket(QStringLiteral("/home/user/.local/share/org.sailfishos/browser/webapps/14077666a0b5")),
             QStringLiteral("/home/user/.local/share/org.sailfishos/browser/webapps/14077666a0b5/instance"));
}

QTEST_GUILESS_MAIN(tst_browserappinfo)

#include "tst_browserappinfo.moc"
