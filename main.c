#include <time.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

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

    FILE *fp;
    char homePath[256] = {0,};
    char path[1035];

    // Get user home directory
    fp = popen("/usr/bin/echo $HOME", "r");
    if (fp == NULL) {
        // printf("Failed to run command\n" );
        exit(1);
    }

    if (NULL == fgets(homePath, sizeof(homePath), fp)) {
        printf("Could not get $HOME path!\n");
        exit(1);
    }
    homePath[strlen(homePath) - 1] = 0;
    char picturesPath[256] = {0,};
    // Currently, default location is $HOME/Pictures/bgs
    snprintf(picturesPath, 255, "%s/Pictures/bgs", homePath);

    pclose(fp);
    /* Open the command for reading. */
    char lsCommand[256] = {0,};
    snprintf(lsCommand, 255, "/bin/ls %s", picturesPath); 
    fp = popen(lsCommand, "r");
    if (fp == NULL) {
        // printf("Failed to run command\n" );
        exit(1);
    }

    /* Read the output a line at a time - output it. */
    unsigned short currentIndex = 0U;
    while (fgets(path, sizeof(path), fp) != NULL) {
        // printf("%s", path);
        // TODO: proper free
        pictures[currentIndex] = calloc(sizeof(path), sizeof(char));
        strncpy(pictures[currentIndex], path, strlen(path));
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
            const unsigned bgPathSize = strlen(picturesPath) + strlen(pictures[indecies[i]]) + 1; 
            char* bgPath = calloc(bgPathSize, sizeof(char));
            snprintf(bgPath, bgPathSize, "%s/%s", picturesPath, pictures[indecies[i]]);

            gchar* uriImage = g_filename_to_uri(bgPath, NULL, NULL);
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
            // sleep(5 * 60);
            sleep(5);
            free(bgPath);
        }
    }
    g_object_unref(backgroundSettings);
    return 0;
}