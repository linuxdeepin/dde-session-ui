// SPDX-FileCopyrightText: 2015 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "window.h"

#include <QLabel>
#include <QPixmap>
#include <QApplication>
#include <QCursor>
#include <QDebug>
#include <QWindow>
#include <QTimer>
#include <QGuiApplication>
#include <QScreen>
#include <QVBoxLayout>

Window::Window(QScreen *screen)
    : QWidget()
    , m_image(new QLabel(this))
    , m_text(new QLabel(tr("Low battery, please plug in"), this))
    , m_bSleepLock(false)
{
    setAccessibleName("Window");
    m_image->setAccessibleName("LowPowerImage");
    m_text->setAccessibleName("LowPowerText");

    if (screen) {
        setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
        setScreen(screen);
        // Qt selects the screen from the window geometry when it creates the native window.
        setGeometry(screen->geometry());
    } else {
        // Set window flags as dde-lock, so we can easily cover it.
        setWindowFlags(Qt::WindowStaysOnTopHint | Qt::X11BypassWindowManagerHint);
    }

    const qreal ratio = devicePixelRatioF();
    const QString iconPath = qt_findAtNxFile(":/images/lowpower.png", ratio);
    QPixmap pix(iconPath);
    pix.setDevicePixelRatio(ratio);
    m_pix = pix;
    m_image->setPixmap(m_pix);
    m_text->setStyleSheet("QLabel{ color:#ff8000; font-size:15px }");

    if (screen) {
        auto *layout = new QVBoxLayout(this);
        layout->addStretch();
        layout->addWidget(m_image, 0, Qt::AlignHCenter);
        layout->addWidget(m_text, 0, Qt::AlignHCenter);
        layout->addStretch();
    } else {
        setupSize();
        QDBusInterface power("org.deepin.dde.Power1",
                             "/org/deepin/dde/Power1",
                             "org.deepin.dde.Power1",
                             QDBusConnection::sessionBus(), this);
        m_bSleepLock = power.property("SleepLock").toBool();
    }
    setStyleSheet("Window { background: black }");

    // On Wayland the overlay is kept on top by the compositor (privileged-overlay
    // tag), so the legacy fallback window must not be woken up by the lock front.
    if (!qApp->platformName().startsWith(QLatin1String("wayland"))) {
        QDBusConnection::sessionBus().connect("org.deepin.dde.LockFront1",
                                                  "/org/deepin/dde/LockFront1",
                                                  "org.deepin.dde.LockFront1",
                                                  "Visible",
                                                  this, SLOT(HideShowToRaise(bool)));
    }
}

Window::~Window()
{

}

bool Window::SleepLock()
{
    return m_bSleepLock;
}

void Window::setupSize()
{
    int totalWidth = 0;
    int totalHeight = 0;
    for (const QScreen *screen : qApp->screens()) {
        totalWidth = qMax(totalWidth, screen->geometry().x() + screen->geometry().width());
        totalHeight = qMax(totalHeight, screen->geometry().y() + screen->geometry().height());
    }

    setFixedSize(totalWidth, totalHeight);

    QScreen *screen = qApp->screenAt(QCursor::pos());
    if (!screen) {
        screen = qApp->primaryScreen();
    }
    if (!screen) {
        return;
    }

    const qreal ratio = screen->devicePixelRatio();
    m_image->setFixedSize(m_pix.size() / ratio);
    m_image->move(screen->geometry().center() - m_image->rect().center());

    m_text->setFixedSize(screen->geometry().width(), 30);
    m_text->setAlignment(Qt::AlignHCenter);
    m_text->move(0, m_image->y() + m_pix.height());
}

void Window::HideShowToRaise(bool visible)
{
    if (visible) {
        QTimer::singleShot(200, this, [ = ]  {
            hide();
            this->raise();
            show();
        });
    }
}

LowPowerAdaptor::LowPowerAdaptor(QObject *parent) :
    QDBusAbstractAdaptor(parent)
{

}

LowPowerAdaptor::~LowPowerAdaptor()
{

}

void LowPowerAdaptor::Raise()
{
    const bool wayland = qApp->platformName().startsWith(QLatin1String("wayland"));
    const auto widgets = QApplication::topLevelWidgets();
    for (QWidget *widget : widgets) {
        auto *window = qobject_cast<Window *>(widget);
        if (!window || !window->isVisible()) {
            continue;
        }

        window->raise();
        window->activateWindow();
        if (!wayland) {
            window->grabMouse();
            if (!window->SleepLock()) {
                window->grabKeyboard();
            }
        }
    }
}

void LowPowerAdaptor::Quit()
{
    qApp->quit();
}
