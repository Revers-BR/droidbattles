/***************************************************************************
                         main.cpp  -  description
                            -------------------
   begin                : Sat Apr  1 17:40:01 CEST 2000
   copyright            : (C) 2000 by Andreas Agorander
   email                : Bluefire@linux.nu
***************************************************************************/

/***************************************************************************
*                                                                         *
*   This program is free software; you can redistribute it and/or modify  *
*   it under the terms of the GNU General Public License as published by  *
*   the Free Software Foundation; either version 2 of the License, or     *
*   (at your option) any later version.                                   *
*                                                                         *
***************************************************************************/

#include "droidbattles.h"
#include "codekeyboard.h"
#include <QApplication>
#include <QDir>
#include <QFont>
#include <QStandardPaths>
#include <QStyleFactory>

// Bigger hit areas for fingers. Only sizes are touched, colors and the
// general look still come from the Fusion style.
static const char *touchStyleSheet = R"(
QPushButton { min-height: 44px; }
QComboBox, QLineEdit, QSpinBox { min-height: 44px; }
QCheckBox, QRadioButton { min-height: 40px; spacing: 12px; }
QListView::item { min-height: 44px; }
QTreeView::item { min-height: 44px; }
QListView, QTreeView { color: #1c1c1c; }
QListView::item:selected, QTreeView::item:selected { background: #4d6a2a; color: white; }
QListView::item:disabled, QTreeView::item:disabled { color: #1c1c1c; }
QHeaderView::section { min-height: 44px; padding: 2px 10px; }
QMenu::item { padding: 14px 36px; }
QMenu::item:selected { background: #5a5a9a; color: white; }
QTabBar::tab { min-height: 48px; padding: 4px 32px; }
QTabBar::tab:selected { font-weight: bold; }
QScrollBar:vertical { background: #d4d4d8; width: 28px; margin: 0; }
QScrollBar::handle:vertical { background: #8a8a9a; min-height: 72px; border-radius: 6px; margin: 3px; }
QScrollBar:horizontal { background: #d4d4d8; height: 28px; margin: 0; }
QScrollBar::handle:horizontal { background: #8a8a9a; min-width: 72px; border-radius: 6px; margin: 3px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }
QSlider::groove:horizontal { height: 10px; background: #8a8a9a; border-radius: 5px; }
QSlider::handle:horizontal { width: 40px; height: 40px; margin: -15px 0; border-radius: 20px; background: #5a5a9a; }
)";

int main(int argc, char *argv[])
{
    qputenv("QT_SCALE_FACTOR", "0.7");
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling, true);

    QApplication app(argc, argv);
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QFont font(QApplication::font());
    font.setPixelSize(24);
    QApplication::setFont(font);
    app.setStyleSheet(touchStyleSheet);
    app.setAutoSipEnabled(false); // widgets never ask for the system keyboard on their own
    new KeyboardManager(&app);

    QCoreApplication::setApplicationName("droidbattles");
    QCoreApplication::setOrganizationName("martin");

    // The game writes a lot of files with relative paths (singlebattle.save,
    // scores.txt, tournament.html, ...). On Android the working directory is
    // read-only, so run from the app's private data directory instead.
    const QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataPath);
    QDir::setCurrent(dataPath);

    // Screens come and go (the one below is only hidden while another is on
    // top), so closing a window must never quit the app. Quit is explicit.
    QApplication::setQuitOnLastWindowClosed(false);

    DroidBattles *droidbattles = new DroidBattles();
    droidbattles->show();

    return QApplication::exec();
}
