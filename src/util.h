#pragma once

#include "sdk/os/debug.h"
#include "sdk/os/lcd.h"
#include <sdk/calc/calc.h>

#define DEBUG

enum SetPixel_Result {
  OK = 0,
  NEGATIVE_X = -1,
  NEGATIVE_Y = -2,
  OVERFLOW_X = -3,
  OVERFLOW_Y = -4
};

inline const char* getSetPixelErrorMessage(enum SetPixel_Result error) {
  switch(error) {
    case OK: return "No error";
    case NEGATIVE_X: return "Negative X";
    case NEGATIVE_Y: return "Negative Y";
    case OVERFLOW_X: return "Overflow X";
    case OVERFLOW_Y: return "Overflow Y";
    
    default: return "Unknown Error";
  }
}

inline enum SetPixel_Result setPixelSafe(unsigned int x, unsigned int y, uint16_t color) {
#ifdef DEBUG
  if(x > width) return OVERFLOW_X;
  if(y > height) return OVERFLOW_Y;
#endif

  setPixel(x, y, color);
  return OK;
}

inline void setPixelSafeDebug(unsigned int x, unsigned int y, uint16_t color) {
  enum SetPixel_Result result = setPixelSafe(x, y, color);
  #ifdef DEBUG
  if(result != OK) {
    Debug_Printf(0, 0, false, 0, "Failed to setPixel! %s", getSetPixelErrorMessage(result));
    LCD_Refresh();
  }
  #endif
}

inline enum SetPixel_Result lineSafe(unsigned int x1, unsigned int y1, unsigned int x2, unsigned int y2, uint16_t color) {
#ifdef DEBUG
  if(x1 > width) return OVERFLOW_X;
  if(y1 > height) return OVERFLOW_Y;

  if(x2 > width) return OVERFLOW_X;
  if(y2 > height) return OVERFLOW_Y;
#endif

  line(x1, y1, x2, y2, color);
  return OK;
}

inline void lineSafeDebug(unsigned int x1, unsigned int y1, unsigned int x2, unsigned int y2, uint16_t color) {
  enum SetPixel_Result result = lineSafe(x1, y1, x2, y2, color);
#ifdef DEBUG
  if(result != OK) {
    Debug_Printf(0, 0, false, 0, "Failed to line! %s", getSetPixelErrorMessage(result));
    LCD_Refresh();
  }
  #endif
}