/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "webapplauncherservice.h"
#include "webapplauncher.h"
#include "webappinstance.h"

#include <QLoggingCategory>
#include <QProcess>
#include <QStandardPaths>

Q_LOGGING_CATEGORY(lcWebAppLauncherLog, "org.sailfishos.browser.webapp", QtWarningMsg)

WebAppLauncherService::WebAppLauncherService(QObject *parent)
    : QObject(parent)
{
}

void WebAppLauncherService::open(const QStringList &arguments)
{
    const bool opened = WebAppLauncher::open(
                arguments, QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation),
                [](const QString &socketPath) {
                    WebAppInstance instance;
                    const bool handedOver = instance.handOver(socketPath);
                    qCInfo(lcWebAppLauncherLog) << "Hand over to" << socketPath << handedOver;
                    return handedOver;
                },
                [](const QStringList &command) {
                    const bool started = QProcess::startDetached(command.first(), command.mid(1));
                    qCInfo(lcWebAppLauncherLog) << "Start" << command << started;
                    return started;
                });

    if (!opened) {
        qCWarning(lcWebAppLauncherLog) << "Could not open web app" << arguments;
    }
    emit this->opened();
}
