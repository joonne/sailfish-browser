/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef WEBAPPLAUNCHER_H
#define WEBAPPLAUNCHER_H

#include <QString>
#include <QStringList>

#include <functional>

namespace WebAppLauncher
{
    QString url(const QStringList &arguments);
    QStringList startCommand(const QString &url);
    QString instanceSocket(const QString &genericDataLocation, const QString &url);

    using HandOver = std::function<bool(const QString &socketPath)>;
    using Start = std::function<bool(const QStringList &command)>;
    bool open(const QStringList &arguments, const QString &genericDataLocation,
              const HandOver &handOver, const Start &start);
}

#endif // WEBAPPLAUNCHER_H
