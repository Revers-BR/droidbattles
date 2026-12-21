/***************************************************************************
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include "screenmanager.h"
#include <QMargins>

#include <QApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QTimer>
#include <QWidget>

ScreenManager *ScreenManager::instance()
{
    static ScreenManager *manager = new ScreenManager;
    return manager;
}

void ScreenManager::manage(QWidget *screen)
{
    ScreenManager *self = instance();

    // On Android a top level window fills the screen anyway; this makes sure
    // a leftover resize()/restoreGeometry() can't shrink it.
    screen->setWindowState(screen->windowState() | Qt::WindowMaximized);

    // The status bar is hidden (fullscreen theme), so content would start at the very
    // top edge of the screen; leave a little room.
    QMargins margins = screen->contentsMargins();
    margins.setTop(margins.top() + 14);
    screen->setContentsMargins(margins);

    screen->installEventFilter(self);
    connect(screen, &QObject::destroyed, self, &ScreenManager::onScreenDestroyed);
}

bool ScreenManager::eventFilter(QObject *watched, QEvent *event)
{
    QWidget *screen = qobject_cast<QWidget *>(watched);
    if (!screen || !screen->isWindow()) {
        return false;
    }

    switch (event->type()) {
    case QEvent::Show:
        if (!event->spontaneous()) {
            screenShown(screen);
        }
        break;
    case QEvent::Hide:
        // A screen that hid itself (close() without delete) leaves the stack.
        // Screens hidden by us stay in it, they come back when the top closes.
        if (!event->spontaneous() && !m_suspended.contains(screen)) {
            screenGone(screen);
        }
        break;
    case QEvent::KeyPress:
        if (static_cast<QKeyEvent *>(event)->key() == Qt::Key_Back) {
            // Only the topmost screen reacts, and only once per key press
            if (!static_cast<QKeyEvent *>(event)->isAutoRepeat()
                    && !m_stack.isEmpty() && m_stack.last() == watched) {
                goBack();
            }
            return true;
        }
        break;
    default:
        break;
    }

    return false;
}

void ScreenManager::screenShown(QWidget *screen)
{
    m_suspended.remove(screen);

    const int index = m_stack.indexOf(screen);
    if (index >= 0 && index == m_stack.size() - 1) {
        return; // Already on top
    }
    if (index >= 0) {
        m_stack.removeAt(index);
    }

    // Hide the screen we are covering, no point in keeping two surfaces alive
    if (!m_stack.isEmpty()) {
        QWidget *previous = static_cast<QWidget *>(m_stack.last());
        if (previous->isVisible()) {
            m_suspended.insert(previous);
            previous->hide();
        }
    }

    m_stack.append(screen);
}

void ScreenManager::screenGone(QObject *screen)
{
    const int index = m_stack.indexOf(screen);
    if (index < 0) {
        return;
    }

    const bool wasTop = index == m_stack.size() - 1;
    m_stack.removeAt(index);
    m_suspended.remove(screen);

    if (!wasTop || m_stack.isEmpty()) {
        return;
    }

    // Bring back the screen underneath. Deferred, so that if the closing
    // screen is immediately replaced (e.g. the next match of a tournament)
    // the one below never flashes on screen.
    QWidget *below = static_cast<QWidget *>(m_stack.last());
    QTimer::singleShot(0, below, [this, below]() {
        if (m_stack.isEmpty() || m_stack.last() != below) {
            return;
        }
        m_suspended.remove(below);
        if (!below->isVisible()) {
            below->show();
        }
        below->raise();
        below->activateWindow();
    });
}

void ScreenManager::onScreenDestroyed(QObject *screen)
{
    screenGone(screen);
}

void ScreenManager::goBack()
{
    // A message box / file dialog on top of the screen gets the Back first
    if (QWidget *modal = QApplication::activeModalWidget()) {
        modal->close();
        return;
    }

    if (m_stack.isEmpty()) {
        return;
    }

    QWidget *top = static_cast<QWidget *>(m_stack.last());
    if (BackHandler *handler = dynamic_cast<BackHandler *>(top)) {
        handler->handleBack();
    } else {
        top->close();
    }
}
