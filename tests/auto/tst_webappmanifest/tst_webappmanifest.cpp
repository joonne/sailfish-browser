/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "webappmanifest.h"

#include <QtTest>

Q_DECLARE_METATYPE(QList<WebAppManifest::Icon>)

class tst_webappmanifest : public QObject
{
    Q_OBJECT

private slots:
    void parsesNamesAndUrls();
    void parsesColorsWithAlphaLast();
    void parsesIcons();
    void skipsIconsWithoutAbsoluteSource();
    void launcherTitle_data();
    void launcherTitle();
    void launcherIcon_data();
    void launcherIcon();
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

void tst_webappmanifest::launcherTitle_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("shortName");
    QTest::addColumn<QString>("expected");

    QTest::newRow("short name fits the app grid") << "YouTube Music" << "YT Music" << "YT Music";
    QTest::newRow("name without short name") << "Navidrome" << "" << "Navidrome";
    QTest::newRow("short name surrounded with spaces") << "YouTube Music" << "  YT Music " << "YT Music";
    QTest::newRow("blank short name") << "YouTube Music" << "  " << "YouTube Music";
    QTest::newRow("neither") << "" << "" << "";
}

void tst_webappmanifest::launcherTitle()
{
    QFETCH(QString, name);
    QFETCH(QString, shortName);
    QFETCH(QString, expected);

    WebAppManifest::Manifest manifest;
    manifest.name = name;
    manifest.shortName = shortName;
    QCOMPARE(WebAppManifest::launcherTitle(manifest), expected);
}

static WebAppManifest::Icon icon(const QString &name, const QStringList &sizes,
                                 const QStringList &purpose = { QStringLiteral("any") })
{
    return { QUrl(QStringLiteral("https://h.example/") + name), sizes, purpose };
}

void tst_webappmanifest::launcherIcon_data()
{
    QTest::addColumn<QList<WebAppManifest::Icon>>("icons");
    QTest::addColumn<int>("size");
    QTest::addColumn<QString>("expected");

    const QList<WebAppManifest::Icon> youTubeMusic = {
        icon("48", { "48x48" }),
        icon("192", { "192x192" }),
        icon("512", { "512x512" }),
        icon("maskable-192", { "192x192" }, { "maskable" })
    };
    QTest::newRow("smallest big enough") << youTubeMusic << 172 << "https://h.example/192";
    QTest::newRow("exact size") << youTubeMusic << 192 << "https://h.example/192";
    QTest::newRow("none big enough, largest")
            << QList<WebAppManifest::Icon> { icon("48", { "48x48" }), icon("96", { "96x96" }) }
            << 172 << "https://h.example/96";
    QTest::newRow("maskable only is not used")
            << QList<WebAppManifest::Icon> { icon("maskable", { "512x512" }, { "maskable" }) }
            << 172 << "";
    QTest::newRow("any and maskable")
            << QList<WebAppManifest::Icon> { icon("both", { "512x512" }, { "any", "maskable" }) }
            << 172 << "https://h.example/both";
    QTest::newRow("several sizes in one icon")
            << QList<WebAppManifest::Icon> { icon("ico", { "16x16", "256x256" }), icon("192", { "192x192" }) }
            << 172 << "https://h.example/192";
    QTest::newRow("no icons") << QList<WebAppManifest::Icon>() << 172 << "";
}

void tst_webappmanifest::launcherIcon()
{
    QFETCH(QList<WebAppManifest::Icon>, icons);
    QFETCH(int, size);
    QFETCH(QString, expected);

    QCOMPARE(WebAppManifest::launcherIcon(icons, size), QUrl(expected));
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
