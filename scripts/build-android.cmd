@echo off
rem Wrapper so the build runs without changing the PowerShell execution policy.
rem Usage: scripts\build-android.cmd [-Install] [-Run] [-Clean] [-BuildType Release]
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build-android.ps1" %*
