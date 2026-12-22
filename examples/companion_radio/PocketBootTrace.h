#pragma once

// Test builds only (MESH_POCKET_BOOT_TRACE=1, nRF52): prints each start-up step to USB serial
// with the time, the free heap and the unused stack of the task running the step, so a stall
// shows where it happened. Every other build compiles POCKET_TRACE to nothing.
#if defined(MESH_POCKET_BOOT_TRACE) && defined(NRF52_PLATFORM)
  #include <Arduino.h>
  #define POCKET_TRACE(stage) do { \
      Serial.printf("[POCKET] %lu ms: %s | heap free %d | task stack free %lu\r\n", \
          (unsigned long)millis(), (stage), dbgHeapFree(), \
          (unsigned long)uxTaskGetStackHighWaterMark(NULL) * 4UL); \
      Serial.flush(); \
    } while (0)
#else
  #define POCKET_TRACE(stage) do {} while (0)
#endif
