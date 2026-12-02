// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "qwayland-xdg-toplevel-tag-v1.h"
#include "shortcutinhibition.h"

#include <QtWaylandClient/QWaylandClientExtension>

class QScreen;
class QWindow;
struct wl_callback;

class WaylandOverlay
    : public QWaylandClientExtensionTemplate<WaylandOverlay>
    , public QtWayland::xdg_toplevel_tag_manager_v1
{
public:
    WaylandOverlay(QWindow *window, QScreen *screen);
    ~WaylandOverlay() override;

private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void watchSurfaceRole();
    void onSurfaceRoleCreated();
    void onSurfaceRoleDestroyed();
    void requestFrameCallback();
    void clearFrameCallback();
    void confirmFullscreenOutput();
    void setOverlayTag();

    QWindow *m_window;
    QScreen *m_screen;
    ShortcutInhibition m_shortcutInhibition;
    wl_callback *m_frameCallback = nullptr;
    bool m_requestedFrameCallback = false;
};
