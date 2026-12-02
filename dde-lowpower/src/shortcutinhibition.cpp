// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "shortcutinhibition.h"

#include <QGuiApplication>
#include <QWindow>

ShortcutInhibition::ShortcutInhibition(QWindow *window)
    : QWaylandClientExtensionTemplate(1)
{
    connect(this, &QWaylandClientExtension::activeChanged, this, [this] {
        if (isActive()) {
            inhibitShortcuts();
        } else {
            clearInhibitor();
            destroy();
        }
    });
    connect(window, &QWindow::activeChanged, this, &ShortcutInhibition::inhibitShortcuts);
    initialize();
}

ShortcutInhibition::~ShortcutInhibition()
{
    clearInhibitor();
    if (isActive()) {
        destroy();
    }
}

void ShortcutInhibition::setSurface(wl_surface *surface)
{
    if (surface == m_surface) {
        return;
    }

    clearInhibitor();
    m_surface = surface;
    inhibitShortcuts();
}

void ShortcutInhibition::inhibitShortcuts()
{
    if (!isActive() || !m_surface || m_inhibitor) {
        return;
    }

    auto *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (auto *seat = wayland ? wayland->seat() : nullptr) {
        m_inhibitor.emplace(inhibit_shortcuts(m_surface, seat));
    }
}

void ShortcutInhibition::clearInhibitor()
{
    if (m_inhibitor) {
        m_inhibitor->destroy();
        m_inhibitor.reset();
    }
}
