/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef WEBAPPMANIFEST_H
#define WEBAPPMANIFEST_H

#include <QColor>
#include <QList>
#include <QStringList>
#include <QString>
#include <QUrl>
#include <QVariantMap>

#include <optional>

// A web app manifest as Gecko's ManifestObtainer processed it in the page
namespace WebAppManifest {

struct Icon
{
    QUrl src;
    QStringList sizes;
    QStringList purpose;
};

struct Manifest
{
    QString name;
    QString shortName;
    QUrl startUrl;
    QUrl scope;
    QColor themeColor;
    QColor backgroundColor;
    QList<Icon> icons;
};

std::optional<Manifest> parse(const QVariantMap &processed);

}

#endif // WEBAPPMANIFEST_H
