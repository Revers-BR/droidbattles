/***************************************************************************
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include "examplebots.h"

#include "createbot.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>

// Bump to install/reassemble the examples again on the next start
static const int kExamplesVersion = 1;

namespace ExampleBots {

QString botsDirectory()
{
    const QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/bots";
    QDir().mkpath(path);
    return path;
}

QStringList names()
{
    QStringList result;
    const QFileInfoList files = QDir(":/misc").entryInfoList(QStringList() << "*.basm", QDir::Files, QDir::Name);
    for (const QFileInfo &file : files) {
        result << file.baseName();
    }
    return result;
}

QString install(const QString &name)
{
    const QString target = QDir(botsDirectory()).absoluteFilePath(name + ".basm");
    if (QFileInfo::exists(target)) {
        return target;
    }
    if (!QFile::copy(":/misc/" + name + ".basm", target)) {
        return QString();
    }
    // Files copied out of the resources are read-only
    QFile::setPermissions(target, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    return target;
}

// Same format StartsBatt reads and writes: 8 lines of "<bot file or fff> <team>", then
// "<teams> <fights> <length> <xsize> <ysize>" each on its own line.
static void writeBattleConfig(const QString &path, const QStringList &bots)
{
    if (QFileInfo::exists(path)) {
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return;
    }
    QTextStream s(&file);
    for (int i = 0; i < 8; i++) {
        s << (i < bots.size() ? bots[i] : QString("fff")) << " " << i << "\n";
    }
    s << 0 << "\n" << 1 << "\n" << 6000 << "\n" << 32768 << " " << 32768 << "\n";
}

void installOnFirstRun()
{
    QSettings settings;
    if (settings.value("examples/installedVersion").toInt() >= kExamplesVersion) {
        return;
    }

    QStringList bots;
    for (const QString &name : names()) {
        const QString source = install(name);
        if (source.isEmpty()) {
            continue;
        }
        if (CreateBot::assembleFile(source)) {
            bots << QDir(botsDirectory()).absoluteFilePath(name + ".bot");
        }
    }

    const QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(configDir);
    writeBattleConfig(QDir(configDir).absoluteFilePath("singlebattle.save"), bots);
    writeBattleConfig(QDir(configDir).absoluteFilePath("quick.conf"), bots);

    settings.setValue("examples/installedVersion", kExamplesVersion);
}

}
