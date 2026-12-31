#ifndef INTERFACE_H
#define INTERFACE_H

#include <stddef.h>

#define MINUTE_IN_SECONDS      60
#define IMAGE_EXTENSIONS_COUNT 4

// static char** pictures;
// static size_t * indecies;
// static size_t picturesCount;

extern char** pictures;
// size_t * indecies;
// size_t picturesCount;

// TODO: Maybe switch void to int and handle errors in main
void init();
void deInit();
size_t getPicturesFromDirectory(char const * const path, char *** const pictures, size_t * const currentSize);
void changeBackground(char const * const picturePath);

#endif // INTERFACE_H