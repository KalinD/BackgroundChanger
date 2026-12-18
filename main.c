#include <time.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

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

    while (1) { 
        fisher_yates_shuffle(currentIndex, indecies);
        for (size_t i = 0U; i < currentIndex; ++i) {
            // +1  because of %s/%s in sptrintf a few lines down (/)
            const unsigned bgPathSize = strlen(picturesPath) + strlen(pictures[indecies[i]]) + 1; 
            char* bgPath = calloc(bgPathSize, sizeof(char));
            snprintf(bgPath, bgPathSize, "%s/%s", picturesPath, pictures[indecies[i]]);

            const char baseCommand[] = "gsettings set org.gnome.desktop.background picture-uri-dark";
            char command[1000];
            snprintf(command, 1000, "%s %s", baseCommand, bgPath);
            system(command);
            // Maybe not use sleep()?
            sleep(5);
            free(bgPath);
        }
    }
    return 0;
}