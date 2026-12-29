/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef WEBAPPLAUNCHERSERVICE_H
#define WEBAPPLAUNCHERSERVICE_H

#include <QObject>
#include <QStringList>

// Web app launchers call open() with their URL instead of starting a
// process, so lipstick shows no empty cover for a running web app
class WebAppLauncherService : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sailfishos.browser.webapp")

public:
    explicit WebAppLauncherService(QObject *parent = nullptr);

public slots:
    Q_SCRIPTABLE void open(const QStringList &arguments);

signals:
    void opened();
};

#endif // WEBAPPLAUNCHERSERVICE_H
