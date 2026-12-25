#pragma once

// Opening a document (the manual), for systems without <shellapi.h>: see
// portable/windows.h.

#include "windows.h"

struct SHELLEXECUTEINFOA {
    DWORD cbSize;
    ULONG fMask;
    HWND hwnd;
    LPCSTR lpVerb;
    LPCSTR lpFile;
    LPCSTR lpParameters;
    LPCSTR lpDirectory;
    int nShow;
    HINSTANCE hInstApp;
    void* lpIDList;
    LPCSTR lpClass;
    HKEY hkeyClass;
    DWORD dwHotKey;
    HANDLE hIcon;
    HANDLE hProcess;
};

// For unattended runs: ShellExecuteExA opens nothing from now on ("file not found").
void KeepDocumentsClosed();
