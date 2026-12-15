/****************************************************************************
**
** Copyright (c) 2014 Jolla Ltd.
** Contact: Raine Makelainen <raine.makelainen@jolla.com>
**
****************************************************************************/

/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include <QDir>
#include <QUrl>
#include <QFile>
#include <QtConcurrent>

#include "desktopbookmarkwriter.h"
#include "browserappinfo.h"
#include "browserpaths.h"
#include "faviconmanager.h"
#include "datafetcher.h"
#include "logging.h"

static bool dbw_testMode = false;

DesktopBookmarkWriter::DesktopBookmarkWriter(QObject *parent)
    : QObject(parent)
{
    connect(&m_writer, &QFutureWatcher<QString>::finished,
            this, &DesktopBookmarkWriter::desktopFileWritten);
}

DesktopBookmarkWriter::~DesktopBookmarkWriter()
{
    if (m_writer.isRunning()) {
        m_writer.waitForFinished();
    }
}

void DesktopBookmarkWriter::setTestModeEnabled(bool testMode)
{
    dbw_testMode = testMode;
}

bool DesktopBookmarkWriter::isTestModeEnabled()
{
    return dbw_testMode;
}

void DesktopBookmarkWriter::save(const QString &url, const QString &title, const QString &icon)
{
    QString effectiveIcon = icon;
    if (url.trimmed().isEmpty() || title.trimmed().isEmpty()) {
        emit saved(QString());
        return;
    }

    if (icon.isEmpty()) {
        effectiveIcon = FaviconManager::defaultDesktopBookmarkIcon();
    }

    if (icon.startsWith(QStringLiteral("https://")) || icon.startsWith(QStringLiteral("http://"))) {
        DataFetcher *fetcher = new DataFetcher(this);
        connect(fetcher, &DataFetcher::statusChanged,
                this, [this, url, title, fetcher]() {
            if (fetcher->status() == DataFetcher::Error) {
                m_writer.setFuture(QtConcurrent::run(this, &DesktopBookmarkWriter::write, url, title,
                                                     FaviconManager::defaultDesktopBookmarkIcon()));
            } else if (fetcher->status() == DataFetcher::Ready) {
                m_writer.setFuture(QtConcurrent::run(this, &DesktopBookmarkWriter::write, url, title,
                                                     fetcher->data()));
            }
        });
        fetcher->fetch(icon);
    } else {
        m_writer.setFuture(QtConcurrent::run(this, &DesktopBookmarkWriter::write, url, title, effectiveIcon));
    }
}

void DesktopBookmarkWriter::desktopFileWritten()
{
    QString path = m_writer.result();
    emit saved(path);
}

QString DesktopBookmarkWriter::uniqueDesktopFileName(QString title)
{
    QString filePath;
    if (!isTestModeEnabled()) {
        filePath = BrowserPaths::applicationsLocation();
    } else {
        filePath = BrowserPaths::dataLocation();
    }
    title = title.simplified().replace(QString(" "), QString("-"));

    QDir dir(filePath);
    dir.mkpath(filePath);

    dir.setNameFilters(QStringList() << QString("sailfish-browser-%2*").arg(title));
    QStringList similarlyNamedFiles = dir.entryList();
    int count = similarlyNamedFiles.count();

    QString fileName = QString(desktopFilePattern()).arg(title).arg(count);
    while (similarlyNamedFiles.contains(fileName)) {
        ++count;
        fileName = QString(desktopFilePattern()).arg(title).arg(count);
    }

    return filePath + '/' + fileName;
}

QString DesktopBookmarkWriter::write(const QString &url, const QString &title, const QString &icon)
{
    QString fileName = uniqueDesktopFileName(title);
    QString desktopFileData = QString("[Desktop Entry]\n" \
                                      "Type=Link\n" \
                                      "Name=%1\n" \
                                      "Icon=%2\n" \
                                      "URL=%3\n" \
                                      "Comment=%4\n").arg(title.trimmed(), icon,
                                                          url.trimmed(), title.trimmed());
    QFile desktopFile(fileName);
    if (desktopFile.open(QFile::WriteOnly)) {
        desktopFile.write(desktopFileData.toUtf8());
        desktopFile.flush();
        desktopFile.close();
        return fileName;
    }

    return QString();
}

QString DesktopBookmarkWriter::desktopFilePattern()
{
    return QStringLiteral("sailfish-browser-%2-%3.desktop");
}

void DesktopBookmarkWriter::saveAsWebApp(const QString &url, const QString &title, const QString &icon)
{
    QString effectiveIcon = icon;
    if (url.trimmed().isEmpty() || title.trimmed().isEmpty()) {
        qCWarning(lcWebAppLog) << "Not installing web app without url or title" << url << title;
        emit saved(QString());
        return;
    }

    qCInfo(lcWebAppLog) << "Installing web app" << title.trimmed() << url.trimmed() << "icon" << icon;

    if (icon.isEmpty()) {
        effectiveIcon = FaviconManager::defaultDesktopBookmarkIcon();
    }

    if (icon.startsWith(QStringLiteral("https://")) || icon.startsWith(QStringLiteral("http://"))) {
        DataFetcher *fetcher = new DataFetcher(this);
        connect(fetcher, &DataFetcher::statusChanged,
                this, [this, url, title, fetcher]() {
            if (fetcher->status() == DataFetcher::Error) {
                m_writer.setFuture(QtConcurrent::run(this, &DesktopBookmarkWriter::writeWebApp, url, title,
                                                     FaviconManager::defaultDesktopBookmarkIcon()));
            } else if (fetcher->status() == DataFetcher::Ready) {
                m_writer.setFuture(QtConcurrent::run(this, &DesktopBookmarkWriter::writeWebApp, url, title,
                                                     fetcher->data()));
            }
        });
        fetcher->fetch(icon);
    } else {
        m_writer.setFuture(QtConcurrent::run(this, &DesktopBookmarkWriter::writeWebApp, url, title, effectiveIcon));
    }
}

// Same ID the web app derives at launch, see BrowserAppInfo::webAppId()
QString DesktopBookmarkWriter::webAppId(const QUrl &url)
{
    return BrowserAppInfo::webAppId(url);
}

// One double-quoted Exec argument per the Desktop Entry spec. Percent-encoding
// leaves "$" as the only character that needs quoting, escaped once for the
// quotes and once for the general string escapes; "%" is a field code
static QString desktopExecArgument(const QString &argument)
{
    QString escaped = argument;
    escaped.replace(QLatin1Char('$'), QLatin1String("\\\\$"));
    escaped.replace(QLatin1Char('%'), QLatin1String("%%"));
    return QLatin1Char('"') + escaped + QLatin1Char('"');
}

// Lipstick refuses launchers in the home directory that ask for a sandbox of
// their own, so web apps run under sailfish-browser-webapp.desktop's sandbox,
// which only accepts its "sailfish-browser-webapp %U" command line. The
// launcher matches running apps by executable, so the browser and web apps
// need different ones; web apps share theirs and handle single instance
// themselves
QString DesktopBookmarkWriter::webAppDesktopEntry(const QString &url, const QString &title, const QString &icon)
{
    const QString webAppArgument = desktopExecArgument(
                QStringLiteral("webapp:") + QUrl(url.trimmed()).toString(QUrl::FullyEncoded));
    return QString("[Desktop Entry]\n"
                   "Type=Application\n"
                   "Name=%1\n"
                   "Icon=%2\n"
                   "Exec=/usr/bin/sailjail --profile=sailfish-browser-webapp -- "
                   "/usr/bin/sailfish-browser-webapp %3\n"
                   "Comment=%4\n"
                   "X-Nemo-Application-Type=no-invoker\n"
                   "X-Nemo-Single-Instance=no\n").arg(title.trimmed(), icon,
                                                               webAppArgument, title.trimmed());
}

QString DesktopBookmarkWriter::writeWebApp(const QString &url, const QString &title, const QString &icon)
{
    QString fileName = uniqueDesktopFileName(title);
    QFile desktopFile(fileName);
    if (desktopFile.open(QFile::WriteOnly)) {
        desktopFile.write(webAppDesktopEntry(url, title, icon).toUtf8());
        desktopFile.flush();
        desktopFile.close();
        qCInfo(lcWebAppLog) << "Wrote web app desktop file" << fileName;
        return fileName;
    }

    qCWarning(lcWebAppLog).noquote() << "Could not write web app desktop file" << fileName
                                     << ":" << desktopFile.errorString();
    return QString();
}
