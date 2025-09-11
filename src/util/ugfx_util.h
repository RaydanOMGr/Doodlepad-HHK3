#pragma once

#include "gfx.h"
#include "src/gfx.h"
#include "src/gwin/gwin.h"
#include "src/gwin/gwin_widget.h"
#include <sys/_types.h>

inline void modifyGWidgetInit(GWidgetInit *init, unsigned int x, unsigned int y, unsigned int width, unsigned int height, gBool show, const char* text) {
  init->g.height = height;
  init->g.width = width;
  init->g.x = x;
  init->g.y = y;
  init->g.show = show;
  init->text = text;
} 

inline void modifyGWidgetInit(GWidgetInit *init, unsigned int x, unsigned int y, unsigned int width, unsigned int height, gBool show) {
  init->g.height = height;
  init->g.width = width;
  init->g.x = x;
  init->g.y = y;
  init->g.show = show;
} 