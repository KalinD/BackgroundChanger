#include <time.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

#include <sys/types.h>
#include <dirent.h>

#include <gio/gio.h>

#define BACKGROUND_SCHEMA_ID "org.gnome.desktop.background"

void swap(unsigned short numbers[], size_t index1, size_t index2) {
    unsigned short temp = numbers[index1];
    numbers[index1] = numbers[index2];
    numbers[index2] = temp;
}

// TODO: Research shuffle
void fisher_yates_shuffle(size_t n, unsigned short numbers[n]) {
    for (size_t i = 0; i < n; i++) {
        swap(numbers, i, i + (rand() % (n - i))); // swap element with random later element
    }
}

int main() {
    srand(time(NULL));
    unsigned short currentSize = 4U;
    // TODO: proper free
    char** pictures = calloc(currentSize, sizeof(char*));

    // Get home path for pictures
    // Might make it changeable in the future
    char* homePath = getenv("HOME");

    char picturesPath[256] = {0,};
    // Currently, default location is $HOME/Pictures/bgs
    snprintf(picturesPath, 255, "%s/Pictures/bgs", homePath);

    DIR* picturesDir = opendir(picturesPath);
    struct dirent* directory;

    unsigned short currentIndex = 0U;
    while (NULL != (directory = readdir(picturesDir))) {
        if (currentIndex == currentSize){
            currentSize *= 2;
            pictures = realloc(pictures, sizeof(char*) * currentSize);
        }
        pictures[currentIndex] = calloc(strlen(picturesPath) + 1U + strlen(directory->d_name) + 1U, sizeof(char));
        char* temp = calloc(strlen(picturesPath) + 1U + strlen(directory->d_name) + 1U, sizeof(char));
        snprintf(temp, strlen(picturesPath) + 1U + strlen(directory->d_name) + 1U, "%s/%s", picturesPath, directory->d_name);
        strcpy(pictures[currentIndex], temp);
        ++currentIndex;
    }
    
    // TODO: proper free
    unsigned short* indecies = calloc(currentIndex, sizeof(unsigned short));

    for(unsigned short i = 0U; i < currentIndex; ++i) {
        indecies[i] = i;
    }

    GSettings* backgroundSettings = g_settings_new(BACKGROUND_SCHEMA_ID);

    while (1) { 
        fisher_yates_shuffle(currentIndex, indecies);
        for (size_t i = 0U; i < currentIndex; ++i) {
            // +1  because of %s/%s in sptrintf a few lines down (/)

            gchar* uriImage = g_filename_to_uri(pictures[indecies[i]], NULL, NULL);
            gboolean isSuccess = g_settings_set_string(backgroundSettings, "picture-uri-dark", uriImage);
            if (false == isSuccess) {
                printf("Was not able to update wallpaper");
            } else {
                printf("Updated wallpaper");
            }
            isSuccess = g_settings_set_string(backgroundSettings, "picture-uri", uriImage);
            // TODO: Move this to a log file
            if (false == isSuccess) {
                printf("Was not able to update wallpaper");
            } 
            g_settings_sync();
            g_free(uriImage);
            // Maybe not use sleep()?
            sleep(5 * 60);
        }
    }
    g_object_unref(backgroundSettings);
    return 0;
}