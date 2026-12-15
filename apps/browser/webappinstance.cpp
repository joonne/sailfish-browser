/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "webappinstance.h"

#include <QLocalServer>
#include <QLocalSocket>

WebAppInstance::WebAppInstance(QObject *parent)
    : QObject(parent)
    , m_server(new QLocalServer(this))
{
    connect(m_server, &QLocalServer::newConnection, this, [this]() {
        while (QLocalSocket *socket = m_server->nextPendingConnection()) {
            socket->deleteLater();
            emit activationRequested();
        }
    });
}

bool WebAppInstance::handOver(const QString &socketPath)
{
    QLocalSocket socket;
    socket.connectToServer(socketPath);
    if (!socket.waitForConnected(1000)) {
        return false;
    }
    socket.disconnectFromServer();
    return true;
}

bool WebAppInstance::listen(const QString &socketPath)
{
    // A crashed instance can leave its socket behind
    QLocalServer::removeServer(socketPath);
    return m_server->listen(socketPath);
}
