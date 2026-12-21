droidbattles
============

![screenshot](/doc/screenshot.png)

A robot programming game: write assembly programs for your bots and let them fight.
This fork is Android only.

Building
========

Needs Windows with the Android SDK, JDK 11-17 and Python. The script downloads
Qt 5.12 (Android, arm64) and the NDK r19c if they are missing, then builds the APK:

    scripts\build-android.cmd                # debug APK in build\win-arm64-v8a-debug
    scripts\build-android.cmd -Install -Run  # also install and start on the connected device

Other options: `-Clean`, `-BuildType Release`, `-Abi armeabi-v7a|x86`, `-QtRoot D:\Qt`.

Navigation
==========

Each screen is a full screen window. The Back button closes the current screen
and returns to the previous one (see `src/screenmanager.cpp`); on the main menu it
asks before quitting.
