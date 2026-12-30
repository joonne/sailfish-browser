/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

// Obtains the page's web app manifest when saving it as a web app. Gecko's
// ManifestObtainer finds, fetches and processes the manifest to spec, the
// browser decodes the JSON this sends, see WebAppManifest::parse().
// Plain promises and var: lupdate parses this file too.
(function() {
    function reply(message, id, data) {
        data.id = id;
        sendAsyncMessage(message, data);
    }

    function obtainManifest(id) {
        var obtainer = ChromeUtils.importESModule(
                    "resource://gre/modules/ManifestObtainer.sys.mjs").ManifestObtainer;
        obtainer.contentObtainManifest(content).then(function(manifest) {
            reply("embed:webapp-manifest", id, { json: JSON.stringify(manifest) });
        }, function() {
            // No manifest, a broken one or no network: save without one
            reply("embed:webapp-manifest", id, { json: "null" });
        });
    }

    function readAsDataUrl(blob) {
        return new Promise(function(resolve, reject) {
            var reader = new content.FileReader();
            reader.onload = function() { resolve(reader.result); };
            reader.onerror = function() { reject(reader.error); };
            reader.readAsDataURL(blob);
        });
    }

    // Fetched by the page, so icons behind the site's login load too
    function fetchIcon(id, src) {
        content.fetch(src, { credentials: "include" }).then(function(response) {
            return response.ok ? response.blob().then(readAsDataUrl) : "";
        }).then(function(icon) {
            reply("embed:webapp-icon", id, { icon: icon });
        }, function() {
            // Save with the page's own icon
            reply("embed:webapp-icon", id, { icon: "" });
        });
    }

    addMessageListener("embedui:webapp-manifest", function(message) {
        try {
            obtainManifest(message.data.id);
        } catch (e) {
            reply("embed:webapp-manifest", message.data.id, { json: "null" });
        }
    });
    addMessageListener("embedui:webapp-icon", function(message) {
        try {
            fetchIcon(message.data.id, message.data.src);
        } catch (e) {
            reply("embed:webapp-icon", message.data.id, { icon: "" });
        }
    });
})();
