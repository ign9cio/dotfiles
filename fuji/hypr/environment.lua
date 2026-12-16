-- Native GTK 3, GTK 4 and Qt dialogs use the same FileChooser portal.
hl.env("GTK_USE_PORTAL", "1")
hl.env("GDK_DEBUG", "portals")
hl.env("QT_QPA_PLATFORMTHEME", "xdgdesktopportal")
