/***************************************************************************
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#ifndef SCREENMANAGER_H
#define SCREENMANAGER_H

#include <QList>
#include <QObject>
#include <QSet>

class QWidget;

/**
 * Implemented by a screen that wants to decide what the Android "Back"
 * button does. Screens that don't implement it are simply close()d, which
 * runs their normal closeEvent() logic.
 */
class BackHandler
{
public:
    virtual ~BackHandler() = default;
    /** Called when Back is pressed while this screen is on top. */
    virtual void handleBack() = 0;
};

/**
 * Keeps a stack of the application's screens (menu, editor, battle, ...).
 *
 * Each screen stays its own top level widget with its own lifetime
 * (delete / WA_DeleteOnClose / closeEvent are untouched), so no game logic
 * changes. The manager only adds the things a phone needs:
 *  - every managed screen is shown maximized,
 *  - only the topmost screen is visible; the one below is hidden and shown
 *    again when the top one is closed or deleted,
 *  - the Back button closes (or asks to cancel) the topmost screen.
 */
class ScreenManager : public QObject
{
    Q_OBJECT

public:
    static ScreenManager *instance();

    /** Register a top level screen. Call from its constructor, before show(). */
    static void manage(QWidget *screen);

    /** Triggers the Back action on the topmost screen. */
    void goBack();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void onScreenDestroyed(QObject *screen);

private:
    ScreenManager() = default;

    void screenShown(QWidget *screen);
    void screenGone(QObject *screen);

    // Bottom ... top. Raw pointers, they are only compared / removed on destroy.
    QList<QObject *> m_stack;
    // Screens hidden by us because another screen is on top of them
    QSet<QObject *> m_suspended;
};

#endif
