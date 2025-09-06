#include <appdef.h>
#include <cmath>
#include <sdk/calc/calc.h>
#include <sdk/os/debug.h>
#include <sdk/os/input.h>
#include <sdk/os/lcd.h>
#include <stdlib.h>
#include <math.h>
#include <sdk/os/file.h>
#include <sys/_types.h>

/*
 * Fill this section in with some information about your app.
 * All fields are optional - so if you don't need one, take it out.
 */
APP_NAME("Doodlepad")
APP_DESCRIPTION("A drawing app")
APP_AUTHOR("Decky Boiii")
APP_VERSION("1.0.1")

int floor_to_int(double x) {
  return static_cast<int>(floorf(x));
}

int screen_width, screen_height;
uint32_t colours[8] = {
    RGB_TO_RGB565(0, 0, 0),   RGB_TO_RGB565(31, 0, 0),
    RGB_TO_RGB565(0, 63, 0),  RGB_TO_RGB565(0, 0, 31),
    RGB_TO_RGB565(31, 63, 0), RGB_TO_RGB565(0, 63, 31),
    RGB_TO_RGB565(31, 0, 31), RGB_TO_RGB565(31, 63, 31),
};
int colours_length = static_cast<int>(sizeof(colours) / sizeof(colours[0]));
uint32_t active_colour = colours[0];
int pen_thickness = 8;

bool menu_active = false;
uint16_t *drawing_cache_vram;

char *active_touch_type;

void drawHud(bool show_pen_thickness) {
  for (int i = 0; i <= colours_length - 1; i++) {
    for (int j = 0; j <= screen_width / colours_length; j++) {
      for (int k = 0; k <= 24; k++) { // 24 is the height of the colour tray
        setPixel(j + (i * (screen_width / colours_length)), k, colours[i]);
      }
    }
  }

  for (int i = 1; i <= 5; i++) {
    line(0, 24 + i, screen_width, 24 + i, active_colour);
  }
  line(0, 24 + 6, screen_width, 24 + 6, RGB_TO_RGB565(31, 63, 31));

  for (int i = 500; i <= 528; i++) {
    for (int j = 0; j < screen_width; j++) {
      setPixel(j, i, RGB_TO_RGB565(31, 63, 31));
    }
  }
  line(0, 500, 320, 500, RGB_TO_RGB565(0, 0, 0));

  int pen_slider_bar_x = floor_to_int(316.00 / (30 - 1) * (pen_thickness - 1));
  for (int i = 500; i <= 528; i++) {
    for (int j = 0; j < 4; j++) {
      unsigned int x = std::max(0, pen_slider_bar_x + j);
      setPixel(x, i, RGB_TO_RGB565(0, 0, 0));
    }
  }

  // Display pen thickness
  if (show_pen_thickness) {
    Debug_Printf(0, 0, false, 0, "Pen Thickness: %d", pen_thickness);
  }
}

void drawHud() { drawHud(false); }

int main() {
  unsigned int tmp_width, tmp_height;
  LCD_GetSize(&tmp_width, &tmp_height);
  screen_width = tmp_width;
  screen_height = tmp_height;

  LCD_ClearScreen();
  drawHud();

  LCD_Refresh();

  struct Input_Event event;
  int old_p1_x, old_p1_y;

  old_p1_x = 0;
  old_p1_y = 0;

  while (true) {
    uint32_t key1, key2;  // First create variables
    getKey(&key1, &key2); // then read the keys

    if (testKey(
            key1, key2,
            KEY_CLEAR)) { // Use testKey() to test if a specific key is pressed
      break;
    }
    if (testKey(key1, key2, KEY_BACKSPACE)) {
      LCD_ClearScreen();
      drawHud();
      LCD_Refresh();
    }

    GetInput(&event, 0xFFFFFFFF, 0x10);

    switch (event.type) {
    case EVENT_TOUCH:
      if (event.data.touch_single.direction == TOUCH_DOWN) {
        double radius = static_cast<double>(pen_thickness) / 2;
        for (int x = -radius; x <= radius; x++) {
          for (int y = -radius; y <= radius; y++) {
            if (x * x + y * y <= radius * radius) {
              unsigned int the_x = std::max(0, static_cast<int>(event.data.touch_single.p1_x + x));
              unsigned int the_y = std::max(0, static_cast<int>(event.data.touch_single.p1_y + y));

              setPixel(the_x, the_y, active_colour);
            }
          }
        }

        old_p1_x = event.data.touch_single.p1_x;
        old_p1_y = event.data.touch_single.p1_y;

        // Check if we are in the HUD zone
        if (event.data.touch_single.p1_y <= 24) {
          active_colour = colours[floor_to_int(
              event.data.touch_single.p1_x /
              (static_cast<float>(screen_width) / colours_length))];
          drawHud();
        } else if (event.data.touch_single.p1_y >= 500) {
          float pos = event.data.touch_single.p1_x - 2;
          if (pos > 316)
            pos = 316;
          // 30 is max pen thickness
          pen_thickness = floor_to_int(pos * (30) / 316) + 1;
          drawHud(true);
        } else {
          drawHud();
        }
      }

      if (event.data.touch_single.direction == TOUCH_HOLD_DRAG) {
        double radius = static_cast<double>(pen_thickness) / 2;
        for (int x = -radius; x <= radius; x++) {
          for (int y = -radius; y <= radius; y++) {
            if (x * x + y * y <= radius * radius) {
              unsigned int x_from = std::max(0, old_p1_x + x);
              unsigned int y_from = std::max(0, old_p1_y + y);
              unsigned int x_to = std::max(0, static_cast<int>(event.data.touch_single.p1_x + x));
              unsigned int y_to = std::max(0, static_cast<int>(event.data.touch_single.p1_y + y));
              
              line(x_from, y_from, x_to, y_to, active_colour);
            }
          }
        }
        old_p1_x = event.data.touch_single.p1_x;
        old_p1_y = event.data.touch_single.p1_y;

        if (event.data.touch_single.p1_y >= 500) {
          float pos = event.data.touch_single.p1_x - 2;
          if (pos > 316)
            pos = 316;
          // 30 is max pen thickness
          pen_thickness = floor_to_int(pos * (30) / 316) + 1;
          drawHud(true);
        } else {
          drawHud();
        }
      }

      LCD_Refresh();
      break;
      
      default:
      LCD_Refresh();
      break;
    }
  }

  return 0;
}