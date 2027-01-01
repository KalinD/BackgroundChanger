#include "interface.h"

#include <stdlib.h>
#include <windows.h>
#include <tchar.h>
#include <strsafe.h>
#include <stdio.h>

void init() { /* Nothing required here so far */ }
void deInit() { /* Nothing required here so far */ }

size_t getPicturesFromDirectory(char const * const path, char *** const pictures, size_t * const currentSize) {
    // FindFirstFileA("test");
    // Based on https://learn.microsoft.com/en-us/windows/win32/fileio/listing-the-files-in-a-directory

    size_t pathLen;
    if (FAILED(StringCchLength(path, MAX_PATH, &pathLen))) {
        _tprintf(TEXT("Could no verify path length!\n"));
        exit(1);
    }

    if (pathLen > (MAX_PATH - 3)) {
        _tprintf(TEXT("Directory path is too long.\n"));
        // return (-1);
        exit(1);
    }

    // Prepare string for use with FindFile functions.  First, copy the
    // string to a buffer, then append '\*' to the directory name.
    TCHAR szDir[MAX_PATH];
    StringCchCopy(szDir, MAX_PATH, path);
    StringCchCat(szDir, MAX_PATH, TEXT("\\*"));

    WIN32_FIND_DATA ffd;
    HANDLE hFind = FindFirstFile(szDir, &ffd);

    if (INVALID_HANDLE_VALUE == hFind) {
        _tprintf(TEXT("Could not FindFirstFile!\n"));
        exit(1);
    } 

   // List all the files in the directory with some info about them.

    LARGE_INTEGER filesize;
    size_t currentIndex = 0U;
    do {
        if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            // "File" is directory
            _tprintf(TEXT("  %s   <DIR>\n"), ffd.cFileName);
            continue;
        } else {
            filesize.LowPart = ffd.nFileSizeLow;
            filesize.HighPart = ffd.nFileSizeHigh;
            _tprintf(TEXT("  %s   %lld bytes\n"), ffd.cFileName, filesize.QuadPart);
        }
        if (currentIndex == *currentSize) {
            _tprintf(TEXT("currentIndex == *currentSize\n"));
            (*currentSize) *= 2;
            *pictures = realloc(*pictures, sizeof(char*) * (*currentSize));
            if (NULL == (*pictures)) {
                _tprintf(TEXT("Cannot reallocate memory for pictures!\n"));
                exit(1);
            }
        }
        (*pictures)[currentIndex] = calloc(strlen(ffd.cFileName) + 1U, sizeof(char));

        _tprintf(TEXT("(*pictures)[currentIndex] = calloc\n"));
        if (NULL == (*pictures)[currentIndex]) {
            _tprintf(TEXT("Cannot allocate memory for picture [%llu]!\n"), currentIndex);
            exit(1);
        }
        strcpy((*pictures)[currentIndex], ffd.cFileName);
        _tprintf(TEXT("strcpy((*pictures)[currentIndex], ffd.cFileName)\n"));
        ++currentIndex;
        _tprintf(TEXT("Update currentIndex: %lld\n"), currentIndex);
    }
    while (FindNextFile(hFind, &ffd) != 0);
    
    DWORD dwError = GetLastError();
    if (dwError != ERROR_NO_MORE_FILES)  {
        _tprintf(TEXT("  %s   %lld bytes\n"), ffd.cFileName, filesize.QuadPart);
        _tprintf(TEXT("\nNo more Files!\n"));
    }

    // https://learn.microsoft.com/en-us/windows/win32/api/FileAPI/nf-fileapi-findclose
    if (0 == FindClose(hFind)) {
        // Error closing
        _tprintf(TEXT("Could not close files!\n"));
    }

    return currentIndex;
}

void changeBackground(char const * const picturePath) {
    // LPWSTR test = L"C:\\Documents and Settings\\Owner\\My Documents\\Wallpapers\\wallpaper.png";
    int result = SystemParametersInfo(SPI_SETDESKWALLPAPER, 0, picturePath, SPIF_UPDATEINIFILE);
    
    if (result) {
        _tprintf(TEXT("Updated wallpaper!\n"));
    } else {
        _tprintf(TEXT("Could NOT update wallpaper!\n"));
        _tprintf(TEXT("SPI returned: %d\n"), result);
    }
}

void getHomePath(char ** const homePath) {
    // TODO: Currently requires script to be in C:\Users\<user>
    TCHAR Buffer[MAX_PATH];
    // DWORD dwRet;
    // dwRet = GetCurrentDirectory(MAX_PATH, Buffer);
    GetCurrentDirectory(MAX_PATH, Buffer);
    *homePath = Buffer;
}