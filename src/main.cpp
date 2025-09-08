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
#include "util.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO
#include "stb_image_write.h"

#define SCREENSHOT_SAVE_PATH "\\fls0\\doodle-save.png"

/*
 * Fill this section in with some information about your app.
 * All fields are optional - so if you don't need one, take it out.
 */
APP_NAME("Doodlepad")
APP_DESCRIPTION("A drawing app")
APP_AUTHOR("Decky Boiii")
APP_VERSION("1.0.1")

struct FileContext {
  int handle;
  int status;
};

int floor_to_int(double x) {
  return static_cast<int>(floorf(x));
}

template<typename T>
inline T clamp(T value, T min, T max) {
    return std::min(max, std::max(min, value));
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


int writeAll(int fd, const void* data, int totalBytes) {
  const uint8_t* ptr = (const uint8_t*)data;
  int remaining = totalBytes;

  while (remaining > 0) {
      int written = File_Write(fd, ptr, remaining);
      if (written < 0) {
          return written;
      }

      remaining -= written;
      ptr += written;
  }

  return true;
}

void drawHud(bool show_pen_thickness) {
  for (int i = 0; i <= colours_length - 1; i++) {
    for (int j = 0; j <= screen_width / colours_length; j++) {
      for (int k = 0; k <= 24; k++) { // 24 is the height of the colour tray
        setPixelSafeDebug(j + (i * (screen_width / colours_length)), k, colours[i]);
      }
    }
  }

  for (int i = 1; i <= 5; i++) {
    lineSafeDebug(0, 24 + i, screen_width, 24 + i, active_colour);
  }
  lineSafeDebug(0, 24 + 6, screen_width, 24 + 6, RGB_TO_RGB565(31, 63, 31));

  for (int i = 500; i <= 528; i++) {
    for (int j = 0; j < screen_width; j++) {
      setPixelSafeDebug(j, i, RGB_TO_RGB565(31, 63, 31));
    }
  }
  lineSafeDebug(0, 500, 320, 500, RGB_TO_RGB565(0, 0, 0));

  int pen_slider_bar_x = floor_to_int(316.00 / (30 - 1) * (pen_thickness - 1));
  for (int i = 500; i <= 528; i++) {
    for (int j = 0; j < 4; j++) {
      unsigned int x = clamp(0, screen_width, pen_slider_bar_x + j);
      setPixelSafeDebug(x, i, RGB_TO_RGB565(0, 0, 0));
    }
  }

  // Display pen thickness
  if (show_pen_thickness) {
    Debug_Printf(0, 0, false, 0, "Pen Thickness: %d", pen_thickness);
  }
}

void drawHud() { drawHud(false); }

const char* getErrorString(enum File_Error code) {
  switch(code) {
    case FILE_OK: return "No error";
    case FILE_ENOMEM: return "Not enough memory";
    case FILE_EINVAL: return "Invalid argument";
    case FILE_EDEVFAIL: return "Device failure";
    case FILE_EMOUNTED: return "Volume already mounted";
    case FILE_EACCES: return "Permission denied";
    case FILE_EBADFSID: return "Bad filesystem ID";
    case FILE_ENOVOLUME: return "No volume found";
    case FILE_ENOPATH: return "Path not found";
    case FILE_EEXIST: return "File already exists";
    case FILE_ENAMETOOLONG: return "Filename too long";
    case FILE_EOUTOFBOUND: return "Offset out of bounds";
    case FILE_EUNFORMAT: return "Unformatted volume";
    case FILE_ENOSPC: return "No space left on device";
    case FILE_ENOENT: return "File not found";
    case FILE_EISDIRECTORY: return "Is a directory";
    case FILE_ESHARE: return "File is locked";
    case FILE_EMFILE: return "Too many open files";
    case FILE_EBADF: return "Bad file descriptor";
    case FILE_EEOF: return "End of file reached";
    case FILE_ENOTEMPTY: return "Directory not empty";
    case FILE_ECLUSTERSIZEMISMATCH: return "Cluster size mismatch";
    case FILE_ESYSTEM: return "System error";
    default: return "Unknown error";
  }
}

void showError(const char* message, const char* code) {
  LCD_ClearScreen();
  Debug_Printf(0, 0, false, 0, "Error: %s; Code %s", message, code);
  LCD_Refresh();

  Debug_WaitKey();
}

void write_callback_stbi(void *context, void *data, int size) {
  struct FileContext *ctx = (struct FileContext*) context;
  int result = writeAll(ctx->handle, data, size);
  if(result < 0) {
    showError("Failed to write file", getErrorString(static_cast<enum File_Error>(result)));
  }
  ctx->status = result;
}

void encode_rgb565_to_png(const uint16_t *rgb565, int width, int height, struct FileContext *ctx) {
    uint8_t *rgb888 = (uint8_t*)malloc(width * height * 3);
    for (int i = 0; i < width * height; i++) {
        uint16_t px = rgb565[i];
        uint8_t r = (px >> 11) & 0x1F;
        uint8_t g = (px >> 5) & 0x3F;
        uint8_t b = px & 0x1F;

        rgb888[i*3+0] = (r << 3) | (r >> 2);
        rgb888[i*3+1] = (g << 2) | (g >> 4);
        rgb888[i*3+2] = (b << 3) | (b >> 2);
    }

    stbi_write_png_to_func(&write_callback_stbi, (void*)ctx, width, height, 3, rgb888, width * 3);

    free(rgb888);
}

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
    // Screenshot
    if(testKey(key1, key2, KEY_EQUALS)) {
      Debug_Printf(0, 0, false, 0, "Writing screenshot to %s...", SCREENSHOT_SAVE_PATH);
      LCD_Refresh();

      int handle = File_Open(SCREENSHOT_SAVE_PATH, FILE_OPEN_CREATE | FILE_OPEN_WRITE);
      if(handle < 0) {
        showError("Failed to open file", getErrorString(static_cast<enum File_Error>(handle)));
      }
      struct FileContext *ctx = (struct FileContext*)malloc(sizeof(struct FileContext));
      ctx->handle = handle;
      ctx->status = 0;
      encode_rgb565_to_png(LCD_GetVRAMAddress(), screen_width, screen_height, ctx);

      int closeResult = File_Close(handle);
      if(closeResult < 0) {
        showError("Failed to close file", getErrorString(static_cast<enum File_Error>(closeResult)));
      }

      if(handle >= 0 && closeResult >= 0 && ctx->status >= 0) {
        Debug_Printf(0, 0, false, 0, "Wrote screenshot to %s!", SCREENSHOT_SAVE_PATH);
        LCD_Refresh();
      }
    }

    GetInput(&event, 0xFFFFFFFF, 0x10);

    switch (event.type) {
    case EVENT_TOUCH:
      if (event.data.touch_single.direction == TOUCH_DOWN) {
        double radius = static_cast<double>(pen_thickness) / 2;
        for (int x = -radius; x <= radius; x++) {
          for (int y = -radius; y <= radius; y++) {
            if (x * x + y * y <= radius * radius) {
              unsigned int the_x = clamp(0, screen_width, static_cast<int>(event.data.touch_single.p1_x + x));
              unsigned int the_y = clamp(0, screen_height, static_cast<int>(event.data.touch_single.p1_y + y));

              setPixelSafeDebug(the_x, the_y, active_colour);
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
          float pos = clamp(0, 316, static_cast<int>(event.data.touch_single.p1_x - 2));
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
              unsigned int x_from = clamp(0, screen_width, old_p1_x + x);
              unsigned int y_from = clamp(0, screen_height, old_p1_y + y);
              unsigned int x_to = clamp(0, screen_width, static_cast<int>(event.data.touch_single.p1_x + x));
              unsigned int y_to = clamp(0, screen_height, static_cast<int>(event.data.touch_single.p1_y + y));
              
              lineSafeDebug(x_from, y_from, x_to, y_to, active_colour);
            }
          }
        }
        old_p1_x = event.data.touch_single.p1_x;
        old_p1_y = event.data.touch_single.p1_y;

        if (event.data.touch_single.p1_y >= 500) {
          float pos = clamp(0, 316, static_cast<int>(event.data.touch_single.p1_x - 2));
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