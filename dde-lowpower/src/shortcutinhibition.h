// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "qwayland-keyboard-shortcuts-inhibit-unstable-v1.h"

#include <QtWaylandClient/QWaylandClientExtension>

#include <optional>

class QWindow;

class ShortcutInhibition
    : public QWaylandClientExtensionTemplate<ShortcutInhibition>
    , public QtWayland::zwp_keyboard_shortcuts_inhibit_manager_v1
{
public:
    explicit ShortcutInhibition(QWindow *window);
    ~ShortcutInhibition() override;

    void setSurface(wl_surface *surface);

private:
    void inhibitShortcuts();
    void clearInhibitor();

    wl_surface *m_surface = nullptr;
    std::optional<QtWayland::zwp_keyboard_shortcuts_inhibitor_v1> m_inhibitor;
};
