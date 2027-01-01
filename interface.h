#ifndef INTERFACE_H
#define INTERFACE_H

#include <stddef.h>

#define MINUTE_IN_SECONDS      60
#define IMAGE_EXTENSIONS_COUNT 4

// TODO: Fix this variable usage
static char const * const imageExtensions[IMAGE_EXTENSIONS_COUNT] = {"jpeg", "jpg", "png", "webp"};

// TODO: Maybe switch void to int and handle errors in main
void init();
void deInit();
size_t getPicturesFromDirectory(char const * const path, char *** const pictures, size_t * const currentSize);
void changeBackground(char const * const picturePath);
void handleClose(int signalNumber);
void getHomePath(char ** const homePath);

#endif // INTERFACE_H