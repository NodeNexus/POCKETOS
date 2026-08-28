// The display and JPEG libraries, compiled for the simulator. Included from here, they count as system
// headers, so the compiler only warns about our own code.

#include <Arduino.h>
#include <TFT_eSPI.cpp>

// size_t is an unsigned long on WebAssembly, and this library takes it for an unsigned int. Both have
// 32 bits, so it is enough to declare the decoder the way the library expects it.
#define size_t unsigned int
#include <tjpgd.h>
#undef size_t
#include <TJpg_Decoder.cpp>
