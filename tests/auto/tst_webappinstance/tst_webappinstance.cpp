/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "webappinstance.h"

#include <QtTest>
#include <QTemporaryDir>

class tst_webappinstance : public QObject
{
    Q_OBJECT

private slots:
    void handOverWithoutRunningInstance();
    void handOverToRunningInstance();
    void listenReplacesLeftoverSocket();

private:
    QString socketPath(const QString &name) const { return m_dir.path() + QLatin1Char('/') + name; }

    QTemporaryDir m_dir;
};

void tst_webappinstance::handOverWithoutRunningInstance()
{
    WebAppInstance instance;
    QVERIFY(!instance.handOver(socketPath(QStringLiteral("none"))));
}

void tst_webappinstance::handOverToRunningInstance()
{
    const QString path = socketPath(QStringLiteral("running"));
    WebAppInstance running;
    QVERIFY(running.listen(path));
    QSignalSpy activated(&running, &WebAppInstance::activationRequested);

    WebAppInstance second;
    QVERIFY(second.handOver(path));
    QVERIFY(activated.count() == 1 || activated.wait());
}

void tst_webappinstance::listenReplacesLeftoverSocket()
{
    // A crashed instance can leave its socket file behind
    const QString path = socketPath(QStringLiteral("leftover"));
    QFile leftover(path);
    QVERIFY(leftover.open(QFile::WriteOnly));
    leftover.close();

    WebAppInstance instance;
    QVERIFY(instance.listen(path));
}

QTEST_GUILESS_MAIN(tst_webappinstance)

#include "tst_webappinstance.moc"
