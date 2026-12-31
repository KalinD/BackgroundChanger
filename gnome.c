/* GNOME source file for BackgroundChanger
 * Will probably be renamed and updated to be handler for Linux*/

#include "interface.h"

#include <signal.h>
#include <stdio.h>
#include <gio/gio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>

#define BACKGROUND_SCHEMA_ID   "org.gnome.desktop.background"
GSettings* backgroundSettings;

int checkIsImageFile(char const * const * const basePath, size_t basePathLen, struct dirent* file);

void init() {
    struct sigaction myAction;
    myAction.sa_handler = &handleClose;
    myAction.sa_flags = 0;
    struct sigaction oldAction;
    sigaction(SIGINT, &myAction, &oldAction);
    sigaction(SIGTERM, &myAction, &oldAction);

    // XDG_CURRENT_DESKTOP
    GSettingsSchemaSource * defaultSchema = g_settings_schema_source_get_default();
    if (NULL == defaultSchema) {
        fprintf(stderr, "Default Schema is NULL! Can't continue!\n");
        exit(1);
    }
    GSettingsSchema * schemaRes = g_settings_schema_source_lookup(defaultSchema, BACKGROUND_SCHEMA_ID, TRUE);
    if (NULL == schemaRes) {
        fprintf(stderr, "Could not find schema on lookup\n");
        exit(1);
    }
    g_settings_schema_unref(schemaRes);

    // No need for NULL check (source: Trust me bro)
    backgroundSettings = g_settings_new(BACKGROUND_SCHEMA_ID);
    // if (NULL == backgroundSettings) {
    //     fprintf(stderr ,"Could not access GNOME schema_id: %s\n", BACKGROUND_SCHEMA_ID);
    //     return 1;
    // }
}

void deInit() {
    g_object_unref(backgroundSettings);
}

size_t getPicturesFromDirectory(char const * const path, char *** const pictures, size_t * const currentSize) {
    DIR* picturesDir = opendir(path);
    if (NULL == picturesDir) {
        fprintf(stderr, "Could not open %s\n", path);
        exit(1);
    }
    struct dirent* directory;

    size_t currentIndex = 0U;
    while (NULL != (directory = readdir(picturesDir))) {
        // Skip . and .. from directory files
        if (FALSE == checkIsImageFile(&path, strlen(path), directory)) {
            continue;
        }
        if (currentIndex == *currentSize){
            (*currentSize) *= 2;
            *pictures = realloc(*pictures, sizeof(char*) * (*currentSize));
            if (NULL == (*pictures)) {
                fprintf(stderr, "Cannot allocate memory for pictures!\n");
                exit(1);
            }
        }
        (*pictures)[currentIndex] = calloc(strlen(directory->d_name) + 1U, sizeof(char));
        if (NULL == (*pictures)[currentIndex]) {
            fprintf(stderr, "Cannot allocate memory for picture [%zu]!\n", currentIndex);
            exit(1);
        }
        strcpy((*pictures)[currentIndex], directory->d_name);
        ++currentIndex;
    }
    int res = closedir(picturesDir);
    if (res != 0) {
        exit(res);
    }

    return currentIndex;
}

int checkIsImageFile(char const * const * const basePath, size_t basePathLen, struct dirent* file) {
    char* temp = calloc(basePathLen + 1U + strlen(file->d_name) + 1U, sizeof(char));
    if (NULL == temp) {
        fprintf(stderr, "Cannot allocate memory for temp!\n");
        return FALSE;
    }
    // +1  because of %s/%s in sptrintf a few lines down (/) and \0
    // strlen does not include \0 in length
    snprintf(temp, basePathLen + 1U + strlen(file->d_name) + 1U, "%s/%s", *basePath, file->d_name);
    struct stat *res = calloc(1U, sizeof(struct stat));
    if (NULL == res) {
        fprintf(stderr, "Could not allocate memory for `struct stat` res!\n");
        exit(1);
    }
    int statRes = stat(temp, res);
    if (0 != statRes) {
        fprintf(stderr, "Error with stat() for path %s!\n", temp);
        free(res);
        free(temp);
        return FALSE;
    }

    if (!S_ISREG(res->st_mode)) {
        free(temp);
        free(res);
        return FALSE;
    }
    free(temp);
    free(res);

    char const * const fileName = file->d_name;
    char const * const imageExtensions[IMAGE_EXTENSIONS_COUNT] = {"jpeg", "jpg", "png", "webp"};
    const size_t fileNameLen = strlen(fileName);
    size_t dotPos;
    for (dotPos = fileNameLen; dotPos > 0; --dotPos) {
        if (fileName[dotPos] == '.') {
            break;
        }
    }
    if (0 == dotPos) {
        return FALSE;
    }
    const int addForCapital = 'A' - 'a';

    for (size_t i = 0U; i < IMAGE_EXTENSIONS_COUNT; ++i) {
        int foundMatch = TRUE;
        const size_t extensionLen = strlen(imageExtensions[i]);
        size_t j;
        for (j = 0U; j < extensionLen; ++j) {
            if (((dotPos + 1U + j) <= fileNameLen) && (fileName[dotPos + 1U + j] != imageExtensions[i][j]) && (fileName[dotPos + 1U + j] != (imageExtensions[i][j] + addForCapital))) {
                foundMatch = FALSE;
            }
        }
        if ((TRUE == foundMatch) && (fileNameLen == (dotPos + 1U + j))) {
            return TRUE;
        }
    }
    return FALSE;
}

void changeBackground(char const * const picturePath) {
    gchar* uriImage = g_filename_to_uri(picturePath, NULL, NULL);
    if (NULL == uriImage) {
        fprintf(stderr, "Could not turn image to URI!\n");
        exit(1);
    }
    gboolean isSuccess = g_settings_set_string(backgroundSettings, "picture-uri-dark", uriImage);
    if (!isSuccess) {
        fprintf(stderr, "Was not able to update wallpaper\n");
    }
    isSuccess = g_settings_set_string(backgroundSettings, "picture-uri", uriImage);
    // TODO: Move this to a log file
    if (!isSuccess) {
        fprintf(stderr, "Was not able to update wallpaper\n");
    }

    g_settings_sync();
    g_free(uriImage);
}

void getHomePath(char ** const homePath) {
    *homePath = getenv("HOME");
    if (NULL == homePath) {
        fprintf(stderr, "Could not get $HOME directory!\n");
        exit(1);
    } 
}