/***************************************************************************
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#ifndef EXAMPLEBOTS_H
#define EXAMPLEBOTS_H

#include <QString>
#include <QStringList>

/**
 * Where the user's bots live, and the example bots shipped inside the app.
 *
 * Bots are kept in the app's private storage so reading and writing them
 * never needs a storage permission.
 */
namespace ExampleBots {

/** Folder for .basm sources and the assembled .bot files (created if missing) */
QString botsDirectory();

/** Names (without extension) of the examples bundled in the app */
QStringList names();

/**
 * Makes sure the example is available as a file in botsDirectory(), without
 * overwriting a copy the user may have edited. Returns its path, or an empty
 * string if it could not be written.
 */
QString install(const QString &name);

/**
 * First start only: copies the examples, assembles them to .bot files and
 * sets up the "Normal battle" and quick battle configs to use them, so a
 * battle can be started right away.
 */
void installOnFirstRun();

}

#endif
