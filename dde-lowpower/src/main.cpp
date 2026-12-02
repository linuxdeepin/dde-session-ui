// SPDX-FileCopyrightText: 2015 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "window.h"
#include "waylandoverlay.h"

#if (defined QT_DEBUG) && (defined CHECK_ACCESSIBLENAME)
#include <DAccessibilityChecker>
#endif

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDBusInterface>
#include <QDBusConnection>
#include <QScreen>
#include <QTranslator>
#include <QTimer>
#include <QDebug>

#include <map>
#include <memory>

#if (defined QT_DEBUG) && (defined CHECK_ACCESSIBLENAME)
DWIDGET_USE_NAMESPACE
#endif

#define DBUS_SERV "org.deepin.dde.LowPower1"
#define DBUS_PATH "/org/deepin/dde/LowPower1"
#define DBUS_IFCE "org.deepin.dde.LowPower1"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setOrganizationName("deepin");
    a.setApplicationName("dde-lowpower");
    a.setDesktopFileName(QStringLiteral("org.deepin.dde.lowpower"));

    QTranslator translator;
    if (translator.load(QLocale::system(), "dde-session-ui", "_", "/usr/share/dde-session-ui/translations")) {
        a.installTranslator(&translator);
    }

    QCommandLineOption raiseOption("raise", "raise the main window.");
    QCommandLineOption quitOption("quit", "quit all dde-lowpower instances.");

    // command line parser
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption(raiseOption);
    parser.addOption(quitOption);
    parser.process(a);

    Window w;
    std::map<QScreen *, std::unique_ptr<Window>> overlays;
    LowPowerAdaptor adaptor(&w);
    QDBusInterface iface(DBUS_SERV,
                         DBUS_PATH,
                         DBUS_IFCE,
                         QDBusConnection::sessionBus());

    bool result = QDBusConnection::sessionBus().registerService(DBUS_SERV);
    if (result) {
        if (parser.isSet(quitOption)) {
            return 0;
        }

        if (a.platformName().startsWith(QLatin1String("wayland"))) {
            a.setQuitOnLastWindowClosed(false);
            const auto showOverlay = [&overlays](QScreen *screen) {
                auto [it, added] = overlays.try_emplace(screen);
                if (!added) {
                    return;
                }

                it->second = std::make_unique<Window>(screen);
                auto &overlay = *it->second;
                overlay.winId();
                new WaylandOverlay(overlay.windowHandle(), screen);
                overlay.showFullScreen();
            };
            QObject::connect(&a, &QGuiApplication::screenAdded, &w, showOverlay);
            QObject::connect(&a, &QGuiApplication::screenRemoved, &w, [&overlays](QScreen *screen) {
                overlays.erase(screen);
            });
            const auto screens = a.screens();
            for (QScreen *screen : screens) {
                showOverlay(screen);
            }
        } else {
            w.show();
            w.grabMouse();
            if (!w.SleepLock()) {
               w.grabKeyboard();
            }
        }
        QDBusConnection::sessionBus().registerObject(DBUS_PATH, &w);
    } else {
        if (parser.isSet(raiseOption)) {
            iface.call("Raise");
        } else if (parser.isSet(quitOption)) {
            iface.call("Quit");
        }

        QTimer::singleShot(500, &a, SLOT(quit()));
    }

#if (defined QT_DEBUG) && (defined CHECK_ACCESSIBLENAME)
    DAccessibilityChecker checker;
    checker.setOutputFormat(DAccessibilityChecker::FullFormat);
    checker.start();
#endif

    return a.exec();
}
