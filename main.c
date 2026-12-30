#include <signal.h>
#include <stddef.h>
#include <time.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>

#include <gio/gio.h>
// #include <glib.h>

char** pictures;
size_t * indecies;
size_t picturesCount;

#define BACKGROUND_SCHEMA_ID   "org.gnome.desktop.background"
#define MINUTE_IN_SECONDS      60
#define IMAGE_EXTENSIONS_COUNT 4

void swap(size_t numbers[], size_t index1, size_t index2);
void fisherYatesShuffle(size_t n, size_t numbers[n]);
int checkIsImageFile(char const * const * const basePath, size_t basePathLen, struct dirent* file);
size_t getPicturesFromDirectory(char const * const path, char *** const pictures, size_t * const currentSize);
void freePictures(char ***const pictures, size_t picturesCount);

void handleClose(int signalNumber);

int main(int argc, char ** argv) {
    srand(time(NULL));

    // const struct sigaction * myAction = malloc(sizeof(struct sigaction));
    struct sigaction myAction;
    myAction.sa_handler = &handleClose;
    myAction.sa_flags = 0;
    struct sigaction oldAction;
    sigaction(SIGINT, &myAction, &oldAction);
    sigaction(SIGTERM, &myAction, &oldAction);

    // Get home path for pictures
    // Might make it changeable in the future
    char* homePath = getenv("HOME");
    if (NULL == homePath) {
        fprintf(stderr, "Could not get $HOME directory!\n");
        return 1;
    } 

    char picturesPath[256] = {0,};
    // Currently, default location is $HOME/Pictures/BackgroundChanger
    // snprintf(picturesPath, 255, "%s/Pictures/BackgroundChanger", homePath);
    snprintf(picturesPath, 255, "%s/Pictures/BackgroundChanger", homePath);

    size_t currentSize = 4U;
    // TODO: proper free
    pictures = calloc(currentSize, sizeof(char*));
    if (NULL == pictures) {
        fprintf(stderr, "Cannot allocate memory for pictures!\n");
        return 1;
    }
    picturesCount = getPicturesFromDirectory(picturesPath, &pictures, &currentSize);

    // TODO: proper free
    indecies = calloc(picturesCount, sizeof(size_t));
    if (NULL == indecies) {
        fprintf(stderr, "Cannot allocate memory for indecies!\n");
        return 1;
    }

    for(size_t i = 0U; i < picturesCount; ++i) {
        indecies[i] = i;
    }

    // XDG_CURRENT_DESKTOP
    // TODO: Check how to perform lookup
    GSettingsSchemaSource * defaultSchema = g_settings_schema_source_get_default();
    if (NULL == defaultSchema) {
        fprintf(stderr, "Default Schema is NULL! Can't continue!\n");
        return 1;
    }
    GSettingsSchema * schemaRes = g_settings_schema_source_lookup(defaultSchema, BACKGROUND_SCHEMA_ID, TRUE);
    if (NULL == schemaRes) {
        fprintf(stderr, "Could not find schema on lookup\n");
        return 1;
    }
    g_settings_schema_unref(schemaRes);
    
    GSettings* backgroundSettings = g_settings_new(BACKGROUND_SCHEMA_ID);
    // if (NULL == backgroundSettings) {
    //     fprintf(stderr ,"Could not access GNOME schema_id: %s\n", BACKGROUND_SCHEMA_ID);
    //     return 1;
    // }

    // TODO: exit on Ctrl+C/Kill command (to continue loop even on empty folder)
    while (picturesCount > 0) { 
        fisherYatesShuffle(picturesCount, indecies);
        for (size_t i = 0U; i < picturesCount; ++i) {
            char* temp = calloc(strlen(picturesPath) + 1U + strlen(pictures[indecies[i]]) + 1U, sizeof(char));
            if (NULL == temp) {
                fprintf(stderr, "Cannot allocate memory for temp!\n");
                return 1;
            }
            // +1  because of %s/%s in sptrintf a few lines down (/) and \0
            snprintf(temp, strlen(picturesPath) + 1U + strlen(pictures[indecies[i]]) + 1U, "%s/%s", picturesPath, pictures[indecies[i]]);
            gchar* uriImage = g_filename_to_uri(temp, NULL, NULL);
            if (NULL == uriImage) {
                fprintf(stderr, "Could not turn image to URI!\n");
                return 1;
            }
            free(temp);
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
            // Maybe not use sleep()?
            sleep(5 * MINUTE_IN_SECONDS);
            // sleep(5);
        }
        freePictures(&pictures, picturesCount);
        picturesCount = getPicturesFromDirectory(picturesPath, &pictures, &currentSize);
        if (0 != picturesCount) {
            indecies = realloc(indecies, sizeof(size_t) * picturesCount);
            if (NULL == indecies) {
                fprintf(stderr, "Could not reallocate memory for indecies!\n");
                return 1;
            }
            for(size_t i = 0U; i < picturesCount; ++i) {
                indecies[i] = i;
            }
        } else {
            fprintf(stderr, "Folder %s has no image files!\n", picturesPath);
        }
        // break;
    }
    freePictures(&pictures, picturesCount);
    free(pictures);
    free(indecies);
    g_object_unref(backgroundSettings);
    printf("BackgroundChanger closed because source folder is empty!\n");
    return 0;
}

void handleClose(int signalNumber) {
    // Ignore warning
    (void) signalNumber;
    freePictures(&pictures, picturesCount);
    free(pictures);
    free(indecies);
    exit(0);
}

void freePictures(char ***const pictures, size_t picturesCount) {
    for (size_t i = 0U; i < picturesCount; ++i) {
        free((*pictures)[i]);
    }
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

void swap(size_t numbers[], size_t index1, size_t index2) {
    const size_t temp = numbers[index1];
    numbers[index1] = numbers[index2];
    numbers[index2] = temp;
}

// TODO: Research shuffle
void fisherYatesShuffle(size_t n, size_t numbers[n]) {
    for (size_t i = 0; i < n; i++) {
        swap(numbers, i, i + (rand() % (n - i))); // swap element with random later element
    }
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