/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef WEBAPPINSTANCE_H
#define WEBAPPINSTANCE_H

#include <QObject>

class QLocalServer;

// Keeps one running instance per web app. Web apps share their executable,
// so the launcher's single instance can't tell them apart
class WebAppInstance : public QObject
{
    Q_OBJECT

public:
    explicit WebAppInstance(QObject *parent = nullptr);

    // Asks an instance listening at socketPath to come to the front,
    // returns false when there is none
    bool handOver(const QString &socketPath);
    bool listen(const QString &socketPath);

signals:
    void activationRequested();

private:
    QLocalServer *m_server;
};

#endif // WEBAPPINSTANCE_H
