# Web apps in Sailfish Browser

Web app mode runs a website as its own app on the Sailfish OS app grid. It has its own
window, cover, sandbox and data. It follows the site's
[web app manifest](https://www.w3.org/TR/appmanifest/) where the site has one.

For example, Navidrome runs as a standalone web app. Playback continues in the
background, with lock screen controls and an active cover.

The aim is to bring the missing progressive web app (PWA) features to the stock browser,
built with Claude Opus. This is also a place to discuss the design, find its flaws and the
shortcuts taken. If the changes make it through all the necessary hoops, they go upstream.
The work lives on the `feature/pwa-support` branch. Discussion is on the
[forum thread](https://forum.sailfishos.org/t/standalone-web-app-mode-for-sailfish-browser/29331).

Status as of January 2027: in daily use. Tested on an Xperia 10 III and a Jolla Phone 2,
both on Sailfish OS 5.2.0.23 with the ESR115 engine. Work in progress goes to the Xperia first.

## Installing

Web app mode ships as a build of the whole browser: the RPM replaces the system's
`sailfish-browser` package. The browser works as before, with web app mode added.

### Requirements

- The Sailfish OS version the release was built for. The release notes name it, for
  example 5.2.0.23. A build for another OS version may not start.
- An `aarch64` phone.
- [Developer mode](https://docs.sailfishos.org/Support/Help_Articles/Enabling_Developer_Mode/)
  on, for `devel-su`.

### Install

1. Download the `sailfish-browser-pwa.esr115+…aarch64.rpm` from the
   [releases](https://github.com/joonne/sailfish-browser/releases) to the phone, for
   example to `~/Downloads`.
2. Install it in the terminal:
   ```
   devel-su pkcon install-local --allow-downgrade ~/Downloads/sailfish-browser-pwa.esr115+*.aarch64.rpm
   ```
   `--allow-downgrade` is needed because the stock browser's version, such as `3.0.3`, sorts
   above the release's `pwa.esr115…`.
3. Close the browser, then restart its launch service or reboot the phone:
   ```
   systemctl --user restart booster-browser@sailfish-browser.service
   ```
   Otherwise the browser keeps running the old version until the next reboot.

To update to a newer release, install it the same way.

### OS updates put the stock browser back

This is on purpose. An OS update is a distribution upgrade, and it replaces the release
with the new OS's stock browser, because the stock version sorts higher. The browser then
works as stock, and web apps don't start. Their launchers and data stay, though.

After each OS update, a new release is built on top of that OS's browser. Install it, and
the web apps work again.

Ordinary package updates never replace the release. The release has no vendor, and the
package manager doesn't switch vendors outside a distribution upgrade.

### Back to the stock browser

```
devel-su zypper install --allow-vendor-change sailfish-browser
```

Then restart the launch service or reboot, as above. To remove your web apps as well, see
[Removing a web app](#removing-a-web-app).

## Using web apps

### Adding a web app

1. Open the site in the browser.
2. Choose **Save as web app** in the page's menu.
3. Check the name, then save.

If the site has a manifest, the launcher uses:
- the manifest's `short_name`, else its `name`;
- its `start_url`;
- the manifest icon closest to the launcher size, among those for `any` purpose.

A site without a manifest is saved with the page's title, address and icon. The
page's thumbnail is used if it has no icon.

### Removing a web app

Removing a web app from the home screen doesn't work yet: the remorse timer runs, but
nothing is removed. Until then, remove it from the terminal, as `defaultuser`:

1. Close the web app by swiping its cover away.
2. Find its launcher:
   ```
   grep -l "X-Maemo-Fixed-Args=https://music.youtube.com" ~/.local/share/applications/sailfish-browser-*.desktop
   ```
3. Delete that file. The icon leaves the app grid.
4. Optionally, delete the web app's logins and storage. The web app's id is the first 12
   characters of the SHA-1 of its origin (`scheme://host[:port]`, no trailing slash):
   ```
   id=$(printf '%s' https://music.youtube.com | sha1sum | cut -c1-12)
   rm -rf ~/.local/share/org.sailfishos/browser/webapps/$id \
          ~/.cache/org.sailfishos/browser/webapps/$id \
          ~/.config/org.sailfishos/browser/webapps/$id
   ```

Web apps on the same origin share one id and one data folder.

### Starting a web app from the terminal

```
dbus-send --session --type=method_call --dest=org.sailfishos.webapplauncher / \
    org.sailfishos.webapplauncher.open array:string:https://music.example.com
```

This is the call a tap on the app grid makes. D-Bus starts the launcher service if it isn't
running.

## What web apps do

### Their own app

- Each web app is its own process, running as `/usr/bin/sailfish-browser-webapp`.
- It runs in the browser's sailjail sandbox (`sailfish-browser-webapp` profile).
- Its data folder is `org.sailfishos/browser/webapps/<id>`, so its logins, cookies and
  storage are separate from the browser and from other web apps.
- Sessions survive restarts.
- Tapping the launcher of a web app that's already running brings it to the front.
- Each web app has its own cover. Two web apps run side by side.

### Browser controls follow the manifest

- A web app starts full screen, without the browser's toolbar.
- `display` in the manifest decides whether the browser's controls are there:

  | `display` | Inside the app's scope |
  |---|---|
  | `standalone`, `fullscreen` | No browser controls. The app provides its own navigation. |
  | `minimal-ui`, `browser`, or no manifest | A tap reveals a toolbar with back, the address, reload and a menu, which has **Open in Browser** and **Close**. The toolbar hides after 4 seconds. |

- Only the web app's own manifest counts: a login page's manifest describes another app.

### Pages outside the app stay in the app

- The manifest's `scope` says which pages belong to the app. Without a manifest, the scope
  is the launch site's origin.
- Outside the scope, for example an OAuth login on another site, the page opens inside
  the web app, so the login completes there.
- The toolbar then appears and stays up. It shows the foreign address and a home button
  that returns to the app's start page.
- Back inside the scope, the toolbar hides again.

### Media

- **Background audio:** a web app keeps playing in the background and with the display
  off. The engine isn't suspended, and the audio resource stays acquired.
- **Lock screen and cover controls:** the lock screen and cover show the track title,
  artist and artwork, and offer play, pause, next and previous. They use the standard MPRIS2
  interface, like native and Android media players.
- **Controls drive the site's own player:** the information comes from the page's
  [Media Session](https://www.w3.org/TR/mediasession/), and the buttons call the site's
  handlers. So next and previous change the track; they don't just seek.
- **Pages without Media Session** are controlled through their `<audio>` and `<video>`
  elements.
- **One player per web app:** each web app has its own MPRIS player, named after the web
  app.

### Offline

Service workers and the Cache API are enabled (`dom.serviceWorkers.enabled`,
`dom.caches.enabled`). Offline use hasn't been tested.

## How it works

- **Launcher entry:** saving a web app writes a launcher to `~/.local/share/applications`.
  The launcher is D-Bus activated: it calls `org.sailfishos.webapplauncher.open(url)`.
- **Launcher service:** `/usr/libexec/sailfish-browser/webapp-launcher` implements the
  service. It hands the URL to the running instance through a local socket in the web
  app's data folder. If no instance is running, it starts one with
  `sailjail --profile=sailfish-browser-webapp -- /usr/bin/sailfish-browser-webapp webapp:<url>`.
- **Why the service has its own name:** a service name under `org.sailfishos.browser`
  would make the home screen treat the launch as the browser's, and show the browser's
  loading cover, which never closes.
- **Browser side:**
  - `BrowserAppInfo` parses `webapp:<url>` (or `-webapp <url>`), and derives the id and
    profile from it.
  - `webapp.qml` and `WebAppPage.qml` give the chromeless UI.
  - `ResourceController` keeps the engine running in the background.
  - `data/media-control.js` is a frame script that patches `MediaSession.prototype`
    before the page's scripts run. It captures the handlers passed to
    `setActionHandler()`, and reports the metadata to the browser. `Cu.waiveXrays` and
    `Cu.exportFunction` carry it across the Xray boundary between the chrome and content
    scopes. The browser publishes the result over MPRIS with amber-mpris.
- **Manifest:** Gecko's own `ManifestObtainer` and `ManifestProcessor` find, fetch and
  process the manifest to the spec. This happens in a frame script,
  `apps/shared/WebAppManifest.js`. The browser decodes the result in
  `common/webappmanifest.cpp` and uses it for the launcher's name, icon and start page,
  and the web app's scope and display mode. Icons are fetched by the page itself, so icons
  behind the site's login load too.

### Architecture notes

- Web app mode is modelled on the captive portal (`apps/captiveportal/`). That was the
  closest existing standalone single-page mode in the browser.
- Web apps use `PersistentTabModel`, not the private one, so their sessions survive
  restarts.

### Where the code is

| Area | Files |
|---|---|
| Launch mode, id and profile | `common/browserappinfo.{h,cpp}`, `apps/browser/main.cpp`, `apps/core/browser.cpp` |
| Launcher service | `apps/webapplauncher/`, `org.sailfishos.webapplauncher.service` |
| Launchers on the app grid | `apps/browser/bookmarks/desktopbookmarkwriter.{h,cpp}`, `apps/browser/qml/pages/components/PopUpMenuItem.qml` |
| One instance per web app | `apps/browser/webappinstance.{h,cpp}` |
| Sandbox | `sailfish-browser-webapp.desktop`, `sailfish-browser-webapp.profile` |
| Chromeless UI | `apps/browser/qml/webapp.qml`, `apps/browser/qml/pages/WebAppPage.qml`, `apps/browser/qml/pages/components/WebAppOverlay.qml`, `WebAppToolBar.qml` |
| Background audio | `apps/shared/ResourceController.qml`, `apps/shared/WebView.qml` |
| Media controls | `data/media-control.js`, `apps/core/browser.cpp`, `apps/qtmozembed/declarativewebpage.cpp` |
| Manifest, scope and display | `apps/shared/WebAppManifest.js`, `common/webappmanifest.{h,cpp}`, `apps/qtmozembed/declarativewebpage.{h,cpp}` |
| Engine preferences | `data/prefs.js` |
| Tests | `tests/auto/tst_browserappinfo`, `tst_desktopbookmarkwriter`, `tst_webappinstance`, `tst_webapplauncher`, `tst_webappmanifest` |

## Not there yet

- **Removing from the home screen.** The home screen removes only `Type=Link` launchers, or
  launchers owned by an installed package. Web app launchers are neither. ([#1](https://github.com/joonne/sailfish-browser/issues/1))
- **A loading cover.** A web app shows no cover while it starts. That's better than the
  stuck cover it used to show. ([#2](https://github.com/joonne/sailfish-browser/issues/2))
- **Theme colour.** The manifest's `theme_color` and `background_color` are decoded but
  unused, for the status bar or elsewhere. ([#3](https://github.com/joonne/sailfish-browser/issues/3))
- **Web notifications and push.** The engine has no notification backend, and push is
  disabled (`services.push.enabled`). ([#4](https://github.com/joonne/sailfish-browser/issues/4))
- **The `display-mode` media query.** Pages can't yet tell they run as an installed app. ([#5](https://github.com/joonne/sailfish-browser/issues/5))
- **Offline.** Service workers are enabled but untested. ([#6](https://github.com/joonne/sailfish-browser/issues/6))
- **Install prompts.** Web apps are added from the page menu. There's no prompt when a page
  has a manifest.
- **Media controls through the engine.** The frame script works, but the proper way is
  Gecko's `MediaControlKeySource`. That needs an `EmbedLiteMediaControlKeySource` in
  xulrunner-qt5. ([#8](https://github.com/joonne/sailfish-browser/issues/8))

## Related work

- [WebNest: standalone sandboxed web apps for Sailfish OS](https://forum.sailfishos.org/t/webnest-standalone-sandboxed-web-apps-for-sailfish-os/37166)
- [Web Wrappers: turn any website into an app](https://forum.sailfishos.org/t/release-web-wrappers-1-0-beta-turn-any-website-into-an-app/37782)
