// Optional USB Serial debug output. Off by default.
// Enable by adding "#define DEBUG_SERIAL" to this file or building with -DDEBUG_SERIAL.
#ifndef DEBUG_H
#define DEBUG_H

#ifdef DEBUG_SERIAL
#define DEBUG_BEGIN() Serial.begin(115200)
#define DEBUG_PRINTLN(x) Serial.println(x)
#else
#define DEBUG_BEGIN()
#define DEBUG_PRINTLN(x)
#endif

#endif
