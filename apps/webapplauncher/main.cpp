/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "webapplauncherservice.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QTimer>

// Started by D-Bus when a web app launcher is tapped, and quits once idle
int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    QTimer idle;
    idle.setSingleShot(true);
    idle.setInterval(30000);
    QObject::connect(&idle, &QTimer::timeout, &app, &QCoreApplication::quit);

    WebAppLauncherService service;
    QObject::connect(&service, &WebAppLauncherService::opened, &idle, [&idle]() { idle.start(); });

    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerObject(QStringLiteral("/"), &service, QDBusConnection::ExportScriptableSlots)
            || !bus.registerService(QStringLiteral("org.sailfishos.webapplauncher"))) {
        return 1;
    }

    idle.start();
    return app.exec();
}
