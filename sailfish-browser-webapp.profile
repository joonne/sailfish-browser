# -*- mode: sh -*-
# Web apps share the browser's data locations (OrganizationName and
# ApplicationName in sailfish-browser-webapp.desktop) under their own
# executable, so the launcher can tell them apart from the browser

# Sailjail only whitelists /usr/share/<executable>, so give the web app
# executable the browser's QML and data files
whitelist /usr/share/sailfish-browser

dbus-system.talk org.nemomobile.devicelock
dbus-system.call org.nemomobile.devicelock=org.nemomobile.devicelock.Authenticator.*@/authenticator

include /etc/sailjail/permissions/sailfish-policy.inc
