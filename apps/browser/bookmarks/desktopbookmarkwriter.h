/****************************************************************************
**
** Copyright (c) 2014 Jolla Ltd.
** Contact: Raine Makelainen <raine.makelainen@jolla.com>
**
****************************************************************************/

/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef DESKTOPBOOKMARKWRITER_H
#define DESKTOPBOOKMARKWRITER_H

#include <QObject>
#include <QFutureWatcher>
#include <QUrl>

class DesktopBookmarkWriter : public QObject
{
    Q_OBJECT

public:
    explicit DesktopBookmarkWriter(QObject *parent = 0);
    ~DesktopBookmarkWriter();

    static void setTestModeEnabled(bool testMode);
    static bool isTestModeEnabled();

    static QString webAppId(const QUrl &url);
    static QString webAppDesktopEntry(const QString &url, const QString &title, const QString &icon);
    static QString webAppDBusService(const QString &url);

    Q_INVOKABLE void save(const QString &url, const QString &title, const QString &icon);
    Q_INVOKABLE void saveAsWebApp(const QString &url, const QString &title, const QString &icon);

signals:
    void saved(const QString &desktopFile);

private slots:
    void desktopFileWritten();

private:
    QString uniqueDesktopFileName(QString title);
    QString write(const QString &url, const QString &title, const QString &icon);
    QString writeWebApp(const QString &url, const QString &title, const QString &icon);

    QFutureWatcher<QString> m_writer;

    static QString desktopFilePattern();
    static QString webAppServiceName(const QString &url);
    static QString webAppServiceDirectory();

    friend class tst_desktopbookmarkwriter;
};

#endif // DESKTOPBOOKMARKWRITER_H
