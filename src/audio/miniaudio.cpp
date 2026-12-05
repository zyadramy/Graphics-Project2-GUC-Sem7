// [AU1] The implementation of miniaudio (external/miniaudio/miniaudio.h, public domain), compiled once
// in its own file. It includes <windows.h>, whose macros (min, max, ...) would clash with the game code,
// so keeping it here keeps them out of main.cpp. Everything else includes miniaudio.h
// without MINIAUDIO_IMPLEMENTATION and only sees the declarations.
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
