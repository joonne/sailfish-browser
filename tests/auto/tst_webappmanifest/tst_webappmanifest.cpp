/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "webappmanifest.h"

#include <QtTest>

class tst_webappmanifest : public QObject
{
    Q_OBJECT

private slots:
    void parsesNamesAndUrls();
    void parsesColorsWithAlphaLast();
    void parsesIcons();
    void skipsIconsWithoutAbsoluteSource();
    void rejectsWhatIsNotAProcessedManifest_data();
    void rejectsWhatIsNotAProcessedManifest();
};

// What Gecko's ManifestObtainer gives for a page, sent from the frame script
static QVariantMap processed(const QByteArray &json)
{
    return QJsonDocument::fromJson(json).toVariant().toMap();
}

// music.youtube.com, as ManifestObtainer processed it on the phone
static const QByteArray youTubeMusic = R"({
    "dir": "auto",
    "start_url": "https://music.youtube.com/?source=pwa",
    "display": "minimal-ui",
    "name": "YouTube Music",
    "icons": [
        {"src": "https://www.gstatic.com/youtube/media/ytm/images/applauncher/music_icon_48x48.png",
         "purpose": ["any"], "type": "image/png", "sizes": ["48x48"]},
        {"src": "https://www.gstatic.com/youtube/media/ytm/images/applauncher/music_icon_512x512.png",
         "purpose": ["any"], "type": "image/png", "sizes": ["512x512"]},
        {"src": "https://www.gstatic.com/youtube/media/ytm/images/applauncher/music_icon_maskable_512x512.png",
         "purpose": ["maskable"], "type": "image/png", "sizes": ["512x512"]}
    ],
    "short_name": "YT Music",
    "theme_color": "#131313ff",
    "background_color": "#000000ff",
    "scope": "https://music.youtube.com/",
    "id": "https://music.youtube.com/?source=pwa",
    "moz_validation": [],
    "moz_manifest_url": "https://music.youtube.com/manifest.webmanifest"
})";

void tst_webappmanifest::parsesNamesAndUrls()
{
    const std::optional<WebAppManifest::Manifest> manifest = WebAppManifest::parse(processed(youTubeMusic));

    QVERIFY(manifest.has_value());
    QCOMPARE(manifest->name, QStringLiteral("YouTube Music"));
    QCOMPARE(manifest->shortName, QStringLiteral("YT Music"));
    QCOMPARE(manifest->startUrl, QUrl(QStringLiteral("https://music.youtube.com/?source=pwa")));
    QCOMPARE(manifest->scope, QUrl(QStringLiteral("https://music.youtube.com/")));
}

void tst_webappmanifest::parsesColorsWithAlphaLast()
{
    const std::optional<WebAppManifest::Manifest> manifest = WebAppManifest::parse(processed(R"({
        "start_url": "https://music.youtube.com/",
        "theme_color": "#131313ff",
        "background_color": "#0000ff80"
    })"));

    QVERIFY(manifest.has_value());
    QCOMPARE(manifest->themeColor, QColor(0x13, 0x13, 0x13, 0xff));
    QCOMPARE(manifest->backgroundColor, QColor(0x00, 0x00, 0xff, 0x80));
}

void tst_webappmanifest::parsesIcons()
{
    const std::optional<WebAppManifest::Manifest> manifest = WebAppManifest::parse(processed(youTubeMusic));

    QVERIFY(manifest.has_value());
    QCOMPARE(manifest->icons.size(), 3);
    const WebAppManifest::Icon maskable = manifest->icons.at(2);
    QCOMPARE(maskable.src, QUrl(QStringLiteral(
            "https://www.gstatic.com/youtube/media/ytm/images/applauncher/music_icon_maskable_512x512.png")));
    QCOMPARE(maskable.sizes, QStringList { QStringLiteral("512x512") });
    QCOMPARE(maskable.purpose, QStringList { QStringLiteral("maskable") });
}

void tst_webappmanifest::skipsIconsWithoutAbsoluteSource()
{
    const std::optional<WebAppManifest::Manifest> manifest = WebAppManifest::parse(processed(R"({
        "start_url": "https://music.youtube.com/",
        "icons": [
            {"sizes": ["48x48"]},
            {"src": "/icon.png", "sizes": ["72x72"]},
            {"src": "https://music.youtube.com/icon.png", "sizes": ["96x96"], "purpose": ["any"]},
            "not an icon"
        ]
    })"));

    QVERIFY(manifest.has_value());
    QCOMPARE(manifest->icons.size(), 1);
    QCOMPARE(manifest->icons.at(0).src, QUrl(QStringLiteral("https://music.youtube.com/icon.png")));
}

void tst_webappmanifest::rejectsWhatIsNotAProcessedManifest_data()
{
    QTest::addColumn<QByteArray>("json");

    // ManifestObtainer gives null for a page without a manifest
    QTest::newRow("no manifest") << QByteArray("null");
    // and always resolves start_url to an absolute URL
    QTest::newRow("no start_url") << QByteArray(R"({"name": "YouTube Music"})");
    QTest::newRow("relative start_url") << QByteArray(R"({"start_url": "/?source=pwa"})");
    QTest::newRow("start_url not a string") << QByteArray(R"({"start_url": 42})");
}

void tst_webappmanifest::rejectsWhatIsNotAProcessedManifest()
{
    QFETCH(QByteArray, json);

    QVERIFY(!WebAppManifest::parse(processed(json)).has_value());
}

QTEST_GUILESS_MAIN(tst_webappmanifest)
#include "tst_webappmanifest.moc"
