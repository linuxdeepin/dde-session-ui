// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "waylandoverlay.h"
#include "wayland-xdg-shell-client-protocol.h"

#include <QGuiApplication>
#include <QPlatformSurfaceEvent>
#include <QScreen>
#include <QWindow>
#include <qpa/qplatformnativeinterface.h>
#include <qpa/qplatformwindow_p.h>
#include <wayland-client-protocol.h>

namespace {

using NativeWindow = QNativeInterface::Private::QWaylandWindow;

}

WaylandOverlay::WaylandOverlay(QWindow *window, QScreen *screen)
    : QWaylandClientExtensionTemplate(1)
    , m_window(window)
    , m_screen(screen)
    , m_shortcutInhibition(window)
{
    setParent(window);
    window->installEventFilter(this);
    connect(this, &QWaylandClientExtension::activeChanged, this, [this] {
        if (isActive()) {
            setOverlayTag();
        } else {
            destroy();
        }
    });
    watchSurfaceRole();
    initialize();
}

WaylandOverlay::~WaylandOverlay()
{
    clearFrameCallback();
    if (isActive()) {
        destroy();
    }
}

bool WaylandOverlay::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::PlatformSurface
        && static_cast<QPlatformSurfaceEvent *>(event)->surfaceEventType() == QPlatformSurfaceEvent::SurfaceCreated) {
        watchSurfaceRole();
    } else if (event->type() == QEvent::Expose && m_window->isExposed() && !m_requestedFrameCallback) {
        requestFrameCallback();
    }
    return QWaylandClientExtension::eventFilter(watched, event);
}

void WaylandOverlay::watchSurfaceRole()
{
    if (auto *nativeWindow = m_window->nativeInterface<NativeWindow>()) {
        connect(nativeWindow, &NativeWindow::surfaceRoleCreated, this, &WaylandOverlay::onSurfaceRoleCreated, Qt::UniqueConnection);
        connect(nativeWindow, &NativeWindow::surfaceRoleDestroyed, this, &WaylandOverlay::onSurfaceRoleDestroyed, Qt::UniqueConnection);
    }
}

void WaylandOverlay::onSurfaceRoleCreated()
{
    m_requestedFrameCallback = false;
    setOverlayTag();
    m_shortcutInhibition.setSurface(m_window->nativeInterface<NativeWindow>()->surface());
}

void WaylandOverlay::onSurfaceRoleDestroyed()
{
    m_shortcutInhibition.setSurface(nullptr);
    clearFrameCallback();
}

void WaylandOverlay::requestFrameCallback()
{
    auto *nativeWindow = m_window->nativeInterface<NativeWindow>();
    if (!nativeWindow || !nativeWindow->surface()) {
        return;
    }

    static const wl_callback_listener listener = {
        [](void *data, wl_callback *, uint32_t) {
            auto *overlay = static_cast<WaylandOverlay *>(data);
            overlay->clearFrameCallback();
            overlay->confirmFullscreenOutput();
        }
    };
    m_frameCallback = wl_surface_frame(nativeWindow->surface());
    wl_callback_add_listener(m_frameCallback, &listener, this);
    m_requestedFrameCallback = true;
}

void WaylandOverlay::clearFrameCallback()
{
    if (m_frameCallback) {
        wl_callback_destroy(m_frameCallback);
        m_frameCallback = nullptr;
    }
}

void WaylandOverlay::confirmFullscreenOutput()
{
    auto *nativeWindow = m_window->nativeInterface<NativeWindow>();
    auto *platform = QGuiApplication::platformNativeInterface();
    auto *output = static_cast<wl_output *>(platform->nativeResourceForScreen("output", m_screen));
    if (auto *toplevel = nativeWindow ? nativeWindow->surfaceRole<xdg_toplevel>() : nullptr; toplevel && output) {
        // Treeland can revert the initial output selection until there is a mapped buffer.
        xdg_toplevel_set_fullscreen(toplevel, output);
    }
}

void WaylandOverlay::setOverlayTag()
{
    if (!isActive()) {
        return;
    }

    auto *nativeWindow = m_window->nativeInterface<NativeWindow>();
    if (auto *toplevel = nativeWindow ? nativeWindow->surfaceRole<xdg_toplevel>() : nullptr) {
        set_toplevel_tag(toplevel, QStringLiteral("org.deepin.treeland.privileged-overlay"));
    }
}
