/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef WEBAPPLAUNCHER_H
#define WEBAPPLAUNCHER_H

#include <QString>
#include <QStringList>

namespace WebAppLauncher
{
    QString url(const QStringList &arguments);
    QStringList startCommand(const QString &url);
    QString instanceSocket(const QString &genericDataLocation, const QString &url);
}

#endif // WEBAPPLAUNCHER_H
