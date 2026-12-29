/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "webapplauncher.h"
#include "browserappinfo.h"

#include <QUrl>

QString WebAppLauncher::url(const QStringList &arguments)
{
    return arguments.value(0);
}

QStringList WebAppLauncher::startCommand(const QString &url)
{
    return {QStringLiteral("/usr/bin/sailjail"), QStringLiteral("--profile=sailfish-browser-webapp"),
            QStringLiteral("--"), QStringLiteral("/usr/bin/sailfish-browser-webapp"),
            QStringLiteral("webapp:") + url};
}

QString WebAppLauncher::instanceSocket(const QString &genericDataLocation, const QString &url)
{
    return BrowserAppInfo::webAppInstanceSocket(
                BrowserAppInfo::webAppProfile(genericDataLocation, BrowserAppInfo::webAppId(QUrl(url))));
}

bool WebAppLauncher::open(const QStringList &arguments, const QString &genericDataLocation,
                          const HandOver &handOver, const Start &start)
{
    const QString webAppUrl = url(arguments);
    if (webAppUrl.isEmpty()) {
        return false;
    }
    return handOver(instanceSocket(genericDataLocation, webAppUrl)) || start(startCommand(webAppUrl));
}
