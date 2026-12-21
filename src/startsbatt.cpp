/***************************************************************************
                          startsbatt.cpp  -  description
                             -------------------
    begin                : Sun Apr 2 2000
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

#include "startsbatt.h"
#include "examplebots.h"
//Added by qt3to4:
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QResizeEvent>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QScrollArea>
#include <QScroller>

/**
	* init GUI, load file from last battle
	*/

StartsBatt::StartsBatt(const QString &configFileName) :
    QMainWindow(nullptr),
    m_configFileName(configFileName)
{
    ScreenManager::manage(this);

    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *windowLayout = new QVBoxLayout(centralWidget);
    windowLayout->setContentsMargins(0, 0, 0, 0);
    windowLayout->setSpacing(0);

    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    QScroller::grabGesture(scrollArea->viewport(), QScroller::TouchGesture);
    windowLayout->addWidget(scrollArea);

    QWidget *scrollContent = new QWidget;
    QVBoxLayout *l = new QVBoxLayout(scrollContent);
    l->setContentsMargins(16, 16, 16, 16);
    l->setSpacing(16);
    scrollContent->setLayout(l);
    scrollArea->setWidget(scrollContent);
    centralWidget->setLayout(windowLayout);
    this->setCentralWidget(centralWidget);

    QFont defaultFont;
    defaultFont.setPointSize(14);

    // Todos os botões numa linha: Add, Clear, OK, Cancel
    QHBoxLayout *buttonsLayout = new QHBoxLayout;
    buttonsLayout->setSpacing(16);

    press[0] = new PixButton("Add", this);
    press[0]->setFont(defaultFont);
    press[0]->setMinimumHeight(48);
    press[0]->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    buttonsLayout->addWidget(press[0]);

    press[1] = new PixButton("Clear", this);
    press[1]->setFont(defaultFont);
    press[1]->setMinimumHeight(48);
    press[1]->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    buttonsLayout->addWidget(press[1]);

    readyb = new PixButton("OK", this);
    readyb->setFont(defaultFont);
    readyb->setMinimumHeight(48);
    readyb->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    buttonsLayout->addWidget(readyb);

    cancelb = new PixButton("Cancel", this);
    cancelb->setFont(defaultFont);
    cancelb->setMinimumHeight(48);
    cancelb->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    buttonsLayout->addWidget(cancelb);

    l->addLayout(buttonsLayout);

    // Layout para os bot slots (duas colunas)
    QGridLayout *teamsLayout = new QGridLayout;
    teamsLayout->setHorizontalSpacing(16);
    teamsLayout->setVerticalSpacing(12);

    for (int x = 0; x < 8; x++) {
        int row = x / 2;
        int col = x % 2;

        botfiles[x] = "";

        shownames[x] = new QLabel(this);
        shownames[x]->setFont(defaultFont);
        shownames[x]->setMinimumHeight(32);
        shownames[x]->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        teamsLayout->addWidget(shownames[x], row, col * 2);

        team[x] = new QComboBox(this);
        team[x]->setFont(defaultFont);
        team[x]->setMinimumHeight(40);
        team[x]->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        team[x]->addItems({"1", "2", "3", "4"});
        teamsLayout->addWidget(team[x], row, col * 2 + 1);
    }

    l->addLayout(teamsLayout);

    ifteams = new QCheckBox("Teams", this);
    ifteams->setFont(defaultFont);
    ifteams->setMinimumHeight(32);
    l->addWidget(ifteams);

    QObject::connect(press[0], SIGNAL(clicked()), this, SLOT(choosefile()));
    QObject::connect(press[1], SIGNAL(clicked()), this, SLOT(dechoosefile()));

    // Layout de configurações
    QGridLayout *optionsLayout = new QGridLayout;
    optionsLayout->setHorizontalSpacing(16);
    optionsLayout->setVerticalSpacing(12);

    // Linha 0
    tnumfights = new QLabel("Number of fights:", this);
    tnumfights->setFont(defaultFont);
    optionsLayout->addWidget(tnumfights, 0, 0);

    wnumfights = new QLineEdit(this);
    wnumfights->setFont(defaultFont);
    wnumfights->setMinimumHeight(40);
    wnumfights->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    numfix = new QIntValidator(this);
    wnumfights->setValidator(numfix);
    optionsLayout->addWidget(wnumfights, 0, 1);

    lengthfight = new QLabel("Max length of fight (50 ~ 1sec):", this);
    lengthfight->setFont(defaultFont);
    optionsLayout->addWidget(lengthfight, 0, 2);

    length = new QLineEdit(this);
    length->setFont(defaultFont);
    length->setMinimumHeight(40);
    length->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    optionsLayout->addWidget(length, 0, 3);

    maxxinfo = new QLabel("The xsize of the battlearea: ", this);
    maxxinfo->setFont(defaultFont);
    optionsLayout->addWidget(maxxinfo, 0, 4);

    maxx = new QSpinBox(this);
    maxx->setFont(defaultFont);
    maxx->setMinimum(8192);
    maxx->setMaximum(65535);
    maxx->setSingleStep(512);
    maxx->setValue(32768);
    maxx->setMinimumHeight(40);
    maxx->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    optionsLayout->addWidget(maxx, 0, 5);

    maxyinfo = new QLabel("The ysize of the battlearea: ", this);
    maxyinfo->setFont(defaultFont);
    optionsLayout->addWidget(maxyinfo, 0, 6);

    maxy = new QSpinBox(this);
    maxy->setFont(defaultFont);
    maxy->setMinimum(8192);
    maxy->setMaximum(65535);
    maxy->setSingleStep(512);
    maxy->setValue(32768);
    maxy->setMinimumHeight(40);
    maxy->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    optionsLayout->addWidget(maxy, 0, 7);

    l->addLayout(optionsLayout);

    QObject::connect(readyb, SIGNAL(clicked()), this, SLOT(ocl()));
    QObject::connect(cancelb, SIGNAL(clicked()), this, SLOT(ccl()));

    QPalette palette;
    palette.setBrush(backgroundRole(), QBrush(PixmapHolder::getpm(PixmapHolder::Metal)));
    palette.setColor(foregroundRole(), Qt::white);
    setPalette(palette);

    loadfilesettings();
    readyb->setDefault(true);
}


void StartsBatt::loadfilesettings()
{
    QString confPath = QStandardPaths::locate(QStandardPaths::AppConfigLocation, m_configFileName);
    QFile f(confPath);
    if (f.exists() && f.open(QIODevice::ReadOnly)) {
        QTextStream s(&f);
        QString temp;
        for (int x = 0; x < 8; x++) {
            s >> botfiles[x];
            s >> temp;
            if (botfiles[x] == QString("fff")) {
                botfiles[x] = "";
            }
            team[x]->setCurrentIndex(temp.toInt());
            shownames[x]->setText(QFileInfo(botfiles[x]).baseName());
        }
        s >> temp;
        ifteams->setChecked(temp.toInt());
        s >> temp;
        wnumfights->setText(temp);
        s >> temp;
        length->setText(temp);
        s >> temp;
        maxx->setValue(temp.toInt());
        s >> temp;
        maxy->setValue(temp.toInt());
        f.close();
    }
}


StartsBatt::~StartsBatt()
{
}

int StartsBatt::getnumofbots()
{
    return 0;
}

QString StartsBatt::getbotfile(int bot)
{
    return botfiles[bot];
}

/**
	* Load a botfile
	*/
void StartsBatt::choosefile()
{
    QSettings settings;
    QString filename = QFileDialog::getOpenFileName(this, tr("Select bot file"), settings.value("LastBotPath", ExampleBots::botsDirectory()).toString(), "*.bot");
    if (!filename.isEmpty()) {
        settings.setValue("LastBotPath", filename);
    }

    int x;

    for (x = 0; x < 8; x++) {
        if (botfiles[x].isEmpty()) {
            break;
        }
    }
    if (!filename.isEmpty() && x < 8) {
        shownames[x]->setText(filename);
        botfiles[x] = filename;
    }
}

void StartsBatt::dechoosefile()
{
    int x;

    for (x = 0; x < 8; x++) {
        shownames[x]->clear();
        botfiles[x] = "";
    }
}

/**
	* When OK is clicked, save current settings to file and emit signal
	*/
void StartsBatt::ocl()
{
    QDir baseDir(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation));
    QString filename = baseDir.absoluteFilePath(m_configFileName);

    // Save the current settings to file
    QFile f(filename);
    if (f.open(QIODevice::WriteOnly)) {
        QTextStream s(&f);
        for (int x = 0; x < 8; x++) {
            if (botfiles[x] == QString("")) {
                s << "fff"
                  << " " << team[x]->currentIndex() << "\n";
            } else {
                s << botfiles[x] << " " << team[x]->currentIndex() << "\n";
            }
        }
        s << ifteams->isChecked() << "\n";
        s << getnumfights() << "\n";
        s << getlength() << "\n";
        s << getxsize() << " " << getysize() << "\n";
        f.close();
    }
    emit okclicked();
}

void StartsBatt::ccl()
{
    emit cancelclicked();
}

/**
	* The following functions returns the settings
	*/

int StartsBatt::getnumfights()
{
    QString s = wnumfights->text();
    if (s.length() == 0) {
        return 0;
    }

    return s.toInt();
}

int StartsBatt::getlength()
{
    QString s = length->text();
    if (s.length() == 0) {
        return 3000;
    }

    return s.toInt();
}

int StartsBatt::getxsize()
{
    return (maxx->cleanText()).toInt();
}

int StartsBatt::getysize()
{
    return (maxy->cleanText()).toInt();
}

bool StartsBatt::getifteams()
{
    return ifteams->isChecked();
}

int StartsBatt::getbotteam(int bot)
{
    return team[bot]->currentIndex();
}
