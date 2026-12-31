#include <signal.h>
#include <time.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

#include "interface.h"

char** pictures;
size_t * indecies;
size_t picturesCount;

void swap(size_t numbers[], size_t index1, size_t index2);
void fisherYatesShuffle(size_t n, size_t numbers[n]);
void freePictures(char ***const pictures, size_t picturesCount);

void handleClose(int signalNumber);

int main(int argc, char ** argv) {
    srand(time(NULL));
    init();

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
            changeBackground(temp);
            free(temp);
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
    printf("BackgroundChanger closed because source folder is empty!\n");
    deInit();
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