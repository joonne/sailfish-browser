/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "webappmanifest.h"

#include <algorithm>

// Gecko resolves the manifest's URLs, so anything else is not one of them
static std::optional<QUrl> absoluteUrl(const QVariant &value)
{
    const QUrl url(value.toString());
    if (value.type() != QVariant::String || !url.isValid() || url.isRelative()) {
        return std::nullopt;
    }
    return url;
}

// Gecko serializes colors as #rrggbbaa, QColor reads 8 hex digits as #aarrggbb
static QColor color(const QVariant &rrggbbaa)
{
    const QString value = rrggbbaa.toString();
    if (value.length() != 9) {
        return QColor();
    }
    QColor parsed(value.left(7));
    parsed.setAlpha(value.mid(7).toInt(nullptr, 16));
    return parsed;
}

// Anything else falls back to the spec's default
static WebAppManifest::Display display(const QVariant &value)
{
    const QString name = value.type() == QVariant::String ? value.toString() : QString();
    if (name == QLatin1String("fullscreen")) {
        return WebAppManifest::Display::Fullscreen;
    } else if (name == QLatin1String("standalone")) {
        return WebAppManifest::Display::Standalone;
    } else if (name == QLatin1String("minimal-ui")) {
        return WebAppManifest::Display::MinimalUi;
    }
    return WebAppManifest::Display::Browser;
}

// ImageObjectProcessor resolves src, keep only icons that have one
static QList<WebAppManifest::Icon> icons(const QVariant &processedIcons)
{
    QList<WebAppManifest::Icon> result;
    for (const QVariant &value : processedIcons.toList()) {
        const QVariantMap icon = value.toMap();
        const std::optional<QUrl> src = absoluteUrl(icon.value(QStringLiteral("src")));
        if (src) {
            result.append({ *src,
                            icon.value(QStringLiteral("sizes")).toStringList(),
                            icon.value(QStringLiteral("purpose")).toStringList() });
        }
    }
    return result;
}

std::optional<WebAppManifest::Manifest> WebAppManifest::parse(const QVariantMap &processed)
{
    // ManifestObtainer always sets start_url, so without one this is not a manifest
    const std::optional<QUrl> startUrl = absoluteUrl(processed.value(QStringLiteral("start_url")));
    if (!startUrl) {
        return std::nullopt;
    }

    return Manifest {
        processed.value(QStringLiteral("name")).toString(),
        processed.value(QStringLiteral("short_name")).toString(),
        *startUrl,
        QUrl(processed.value(QStringLiteral("scope")).toString()),
        color(processed.value(QStringLiteral("theme_color"))),
        color(processed.value(QStringLiteral("background_color"))),
        icons(processed.value(QStringLiteral("icons"))),
        display(processed.value(QStringLiteral("display")))
    };
}

// The largest of an icon's "WxH" sizes, 0 for none or "any"
static int pixelSize(const WebAppManifest::Icon &icon)
{
    int largest = 0;
    for (const QString &size : icon.sizes) {
        const QStringList widthAndHeight = size.split(QLatin1Char('x'));
        if (widthAndHeight.size() == 2) {
            largest = std::max({ largest, widthAndHeight.at(0).toInt(), widthAndHeight.at(1).toInt() });
        }
    }
    return largest;
}

QUrl WebAppManifest::launcherIcon(const QList<Icon> &icons, int size)
{
    // Maskable icons need a mask the app grid does not apply
    QList<Icon> candidates;
    std::copy_if(icons.cbegin(), icons.cend(), std::back_inserter(candidates), [](const Icon &icon) {
        return icon.purpose.contains(QStringLiteral("any"));
    });
    if (candidates.isEmpty()) {
        return QUrl();
    }

    // The smallest that is big enough, else the largest
    const auto smallerFirst = [](const Icon &a, const Icon &b) { return pixelSize(a) < pixelSize(b); };
    std::stable_sort(candidates.begin(), candidates.end(), smallerFirst);
    const auto bigEnough = std::find_if(candidates.cbegin(), candidates.cend(), [size](const Icon &icon) {
        return pixelSize(icon) >= size;
    });
    return bigEnough != candidates.cend() ? bigEnough->src : candidates.last().src;
}

QString WebAppManifest::launcherTitle(const Manifest &manifest)
{
    const QString shortName = manifest.shortName.trimmed();
    return shortName.isEmpty() ? manifest.name.trimmed() : shortName;
}

static int portOrDefault(const QUrl &url)
{
    return url.port(url.scheme() == QLatin1String("https") ? 443
                    : url.scheme() == QLatin1String("http") ? 80 : -1);
}

bool WebAppManifest::inScope(const QUrl &scope, const QUrl &url)
{
    return url.scheme() == scope.scheme()
            && url.host() == scope.host()
            && portOrDefault(url) == portOrDefault(scope)
            && url.path().startsWith(scope.path());
}

// Not a manifest of the page the web app happened to be on, a login for example
static bool ownManifest(const std::optional<WebAppManifest::Manifest> &manifest, const QUrl &launchUrl)
{
    return manifest && WebAppManifest::inScope(manifest->scope, launchUrl);
}

QUrl WebAppManifest::webAppScope(const std::optional<Manifest> &manifest, const QUrl &launchUrl)
{
    if (ownManifest(manifest, launchUrl)) {
        return manifest->scope;
    }
    return launchUrl.resolved(QUrl(QStringLiteral("/")))
            .adjusted(QUrl::RemoveQuery | QUrl::RemoveFragment | QUrl::RemoveUserInfo);
}

bool WebAppManifest::browserControls(Display display)
{
    return display != Display::Standalone && display != Display::Fullscreen;
}

bool WebAppManifest::webAppBrowserControls(const std::optional<Manifest> &manifest, const QUrl &launchUrl)
{
    return !ownManifest(manifest, launchUrl) || browserControls(manifest->display);
}
