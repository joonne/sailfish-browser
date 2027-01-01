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
    void parsesDisplay_data();
    void parsesDisplay();
    void browserControls_data();
    void browserControls();
    void parsesIcons();
    void skipsIconsWithoutAbsoluteSource();
    void launcherTitle_data();
    void launcherTitle();
    void launcherIcon_data();
    void launcherIcon();
    void inScope_data();
    void inScope();
    void webAppScope_data();
    void webAppScope();
    void webAppBrowserControls_data();
    void webAppBrowserControls();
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

void tst_webappmanifest::parsesDisplay_data()
{
    QTest::addColumn<QByteArray>("display");
    QTest::addColumn<int>("expected");

    QTest::newRow("fullscreen") << QByteArray(R"("fullscreen")") << int(WebAppManifest::Display::Fullscreen);
    QTest::newRow("standalone, Navidrome") << QByteArray(R"("standalone")") << int(WebAppManifest::Display::Standalone);
    QTest::newRow("minimal-ui, YouTube Music") << QByteArray(R"("minimal-ui")") << int(WebAppManifest::Display::MinimalUi);
    QTest::newRow("browser") << QByteArray(R"("browser")") << int(WebAppManifest::Display::Browser);
    // The spec's default
    QTest::newRow("unknown") << QByteArray(R"("window-controls-overlay")") << int(WebAppManifest::Display::Browser);
    QTest::newRow("not a string") << QByteArray("42") << int(WebAppManifest::Display::Browser);
}

void tst_webappmanifest::parsesDisplay()
{
    QFETCH(QByteArray, display);
    QFETCH(int, expected);

    const std::optional<WebAppManifest::Manifest> manifest = WebAppManifest::parse(processed(
            R"({"start_url": "https://music.home.joonne.dev/app/", "display": )" + display + "}"));

    QVERIFY(manifest.has_value());
    QCOMPARE(int(manifest->display), expected);
}

void tst_webappmanifest::browserControls_data()
{
    QTest::addColumn<int>("display");
    QTest::addColumn<bool>("expected");

    // The app provides its own navigation
    QTest::newRow("fullscreen") << int(WebAppManifest::Display::Fullscreen) << false;
    QTest::newRow("standalone") << int(WebAppManifest::Display::Standalone) << false;
    QTest::newRow("minimal-ui") << int(WebAppManifest::Display::MinimalUi) << true;
    QTest::newRow("browser") << int(WebAppManifest::Display::Browser) << true;
}

void tst_webappmanifest::browserControls()
{
    QFETCH(int, display);
    QFETCH(bool, expected);

    QCOMPARE(WebAppManifest::browserControls(WebAppManifest::Display(display)), expected);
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

void tst_webappmanifest::inScope_data()
{
    QTest::addColumn<QString>("scope");
    QTest::addColumn<QString>("url");
    QTest::addColumn<bool>("expected");

    const QString navidrome = QStringLiteral("https://music.home.joonne.dev/app/");
    QTest::newRow("scope itself") << navidrome << navidrome << true;
    QTest::newRow("page under scope") << navidrome
            << "https://music.home.joonne.dev/app/#/album/recentlyAdded?sort=recently_added" << true;
    QTest::newRow("query and fragment ignored") << navidrome
            << "https://music.home.joonne.dev/app/index.html?x=1#y" << true;
    QTest::newRow("path above scope") << navidrome << "https://music.home.joonne.dev/" << false;
    QTest::newRow("sibling path") << navidrome << "https://music.home.joonne.dev/rest/ping" << false;
    QTest::newRow("other host, OAuth login") << "https://music.youtube.com/"
            << "https://accounts.google.com/signin" << false;
    QTest::newRow("subdomain") << "https://youtube.com/" << "https://music.youtube.com/" << false;
    QTest::newRow("other scheme") << "https://music.youtube.com/" << "http://music.youtube.com/" << false;
    QTest::newRow("other port") << "https://h.example/" << "https://h.example:8443/" << false;
    QTest::newRow("default port written out") << "https://h.example/" << "https://h.example:443/" << true;
}

void tst_webappmanifest::inScope()
{
    QFETCH(QString, scope);
    QFETCH(QString, url);
    QFETCH(bool, expected);

    QCOMPARE(WebAppManifest::inScope(QUrl(scope), QUrl(url)), expected);
}

void tst_webappmanifest::webAppScope_data()
{
    QTest::addColumn<QString>("manifestScope");
    QTest::addColumn<bool>("hasManifest");
    QTest::addColumn<QString>("launchUrl");
    QTest::addColumn<QString>("expected");

    QTest::newRow("manifest scope covers the web app")
            << "https://music.home.joonne.dev/app/" << true
            << "https://music.home.joonne.dev/app/" << "https://music.home.joonne.dev/app/";
    QTest::newRow("no manifest, the web app's origin")
            << "" << false
            << "https://en.wikipedia.org/wiki/Main_Page" << "https://en.wikipedia.org/";
    QTest::newRow("another site's manifest, the web app's origin")
            << "https://accounts.google.com/" << true
            << "https://music.youtube.com/?source=pwa" << "https://music.youtube.com/";
    QTest::newRow("origin keeps the port")
            << "" << false
            << "https://h.example:8443/app/" << "https://h.example:8443/";
}

void tst_webappmanifest::webAppScope()
{
    QFETCH(QString, manifestScope);
    QFETCH(bool, hasManifest);
    QFETCH(QString, launchUrl);
    QFETCH(QString, expected);

    std::optional<WebAppManifest::Manifest> manifest;
    if (hasManifest) {
        manifest = WebAppManifest::Manifest();
        manifest->scope = QUrl(manifestScope);
    }
    QCOMPARE(WebAppManifest::webAppScope(manifest, QUrl(launchUrl)), QUrl(expected));
}

void tst_webappmanifest::webAppBrowserControls_data()
{
    QTest::addColumn<bool>("hasManifest");
    QTest::addColumn<QString>("manifestScope");
    QTest::addColumn<int>("display");
    QTest::addColumn<bool>("expected");

    QTest::newRow("standalone web app") << true << "https://music.home.joonne.dev/app/"
            << int(WebAppManifest::Display::Standalone) << false;
    QTest::newRow("minimal-ui web app") << true << "https://music.home.joonne.dev/app/"
            << int(WebAppManifest::Display::MinimalUi) << true;
    QTest::newRow("no manifest") << false << "" << int(WebAppManifest::Display::Browser) << true;
    QTest::newRow("another site's standalone manifest") << true << "https://accounts.google.com/"
            << int(WebAppManifest::Display::Standalone) << true;
}

void tst_webappmanifest::webAppBrowserControls()
{
    QFETCH(bool, hasManifest);
    QFETCH(QString, manifestScope);
    QFETCH(int, display);
    QFETCH(bool, expected);

    std::optional<WebAppManifest::Manifest> manifest;
    if (hasManifest) {
        manifest = WebAppManifest::Manifest();
        manifest->scope = QUrl(manifestScope);
        manifest->display = WebAppManifest::Display(display);
    }
    QCOMPARE(WebAppManifest::webAppBrowserControls(manifest, QUrl(QStringLiteral("https://music.home.joonne.dev/app/"))),
             expected);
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
