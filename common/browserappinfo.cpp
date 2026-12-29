/****************************************************************************
**
** Copyright (c) 2020 Open Mobile Platform LLC.
**
****************************************************************************/

/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QStandardPaths>
#include <QUrl>
#include "browserappinfo.h"

bool BrowserAppInfo::captivePortal()
{
    static bool captivePortalMode = false;
    static bool argsChecked = false;

    if (!argsChecked) {
        if (QCoreApplication::arguments().contains(QLatin1String("-captiveportal")))
            captivePortalMode = true;
        argsChecked = true;
    }

    return captivePortalMode;
}

bool BrowserAppInfo::webApp()
{
    return !webAppUrl().isEmpty();
}

QString BrowserAppInfo::webAppUrl()
{
    static const QString url = webAppUrl(QCoreApplication::arguments());
    return url;
}

// The web app to run: "-webapp <url>", or a single "webapp:<url>" argument,
// which fits the "sailfish-browser %U" command line sailjail allows
QString BrowserAppInfo::webAppUrl(const QStringList &arguments)
{
    const QLatin1String webAppScheme("webapp:");
    for (int i = 1; i < arguments.size(); ++i) {
        const QString &argument = arguments.at(i);
        if (argument == QLatin1String("-webapp")) {
            return i + 1 < arguments.size() ? arguments.at(i + 1) : QString();
        }
        if (argument.startsWith(webAppScheme)) {
            return argument.mid(webAppScheme.size());
        }
    }
    return QString();
}

// Empty when not running as a web app
QString BrowserAppInfo::webAppId()
{
    static const QString id = webApp() ? webAppId(QUrl(webAppUrl())) : QString();
    return id;
}

// A stable ID derived from the URL origin (scheme + host + port)
QString BrowserAppInfo::webAppId(const QUrl &url)
{
    QString origin = url.scheme() + QStringLiteral("://") + url.host();
    if (url.port() != -1) {
        origin += QStringLiteral(":") + QString::number(url.port());
    }
    QByteArray hash = QCryptographicHash::hash(origin.toUtf8(), QCryptographicHash::Sha1);
    return QString::fromLatin1(hash.toHex().left(12));
}

QString BrowserAppInfo::profileName()
{
    const QStringList &arguments = QCoreApplication::arguments();
    int index = arguments.indexOf(QLatin1String("-profile"));
    if (index >= 0 && index + 1 < arguments.size()) {
        return arguments.at(index + 1);
    }

    // Web apps get their own location through the application name, see main()
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

// Web apps keep their data apart under the browser's own, sandboxed location
QString BrowserAppInfo::webAppLocation(const QString &base, const QString &webAppId)
{
    return webAppId.isEmpty() ? base : base + QStringLiteral("/webapps/") + webAppId;
}

// A web app's data location as the web app sees it, see main()
QString BrowserAppInfo::webAppProfile(const QString &genericDataLocation, const QString &webAppId)
{
    return genericDataLocation + QStringLiteral("/org.sailfishos/")
            + webAppLocation(QStringLiteral("browser"), webAppId);
}

// Where a running web app listens for later launches, see WebAppInstance
QString BrowserAppInfo::webAppInstanceSocket(const QString &profile)
{
    return profile + QStringLiteral("/instance");
}
