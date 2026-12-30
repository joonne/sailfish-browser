/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "webappmanifest.h"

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
        icons(processed.value(QStringLiteral("icons")))
    };
}
