TEMPLATE = subdirs
SUBDIRS += lib browser captiveportal webapplauncher

browser.depends = lib
captiveportal.depends = lib
