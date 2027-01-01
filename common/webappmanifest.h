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

// How much browser UI the web app asks for
enum class Display
{
    Fullscreen,
    Standalone,
    MinimalUi,
    Browser
};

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
    Display display = Display::Browser;
};

std::optional<Manifest> parse(const QVariantMap &processed);

// The name to show under the app grid icon, empty if the manifest has none
QString launcherTitle(const Manifest &manifest);

// Whether the web app gets the browser's navigation inside its scope
bool browserControls(Display display);

// Whether url belongs to the web app: scope's origin, under scope's path
bool inScope(const QUrl &scope, const QUrl &url);

// The scope of the web app launched at launchUrl: its manifest's, when that
// covers launchUrl, else launchUrl's origin
QUrl webAppScope(const std::optional<Manifest> &manifest, const QUrl &launchUrl);

// Whether the web app launched at launchUrl gets the browser's navigation,
// only its own manifest can take it away
bool webAppBrowserControls(const std::optional<Manifest> &manifest, const QUrl &launchUrl);

// The icon to draw at size x size pixels in the app grid, an empty URL if none fits
QUrl launcherIcon(const QList<Icon> &icons, int size);

}

#endif // WEBAPPMANIFEST_H
