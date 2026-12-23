#ifndef COMPONENTS_EPD_UC8179_H
#define COMPONENTS_EPD_UC8179_H

#include <stdbool.h>
#include <stdint.h>

#define EPD_UC8179_WIDTH 800U
#define EPD_UC8179_HEIGHT 480U
/* Fixed-size staging keeps frame composition within the F072 SRAM budget. */
#define EPD_UC8179_MAX_FRAME_ITEMS 33U
#define EPD_UC8179_MAX_TEXT_BYTES 64U

typedef enum
{
  EPD_UC8179_OK = 0,
  EPD_UC8179_INVALID_ARGUMENT,
  EPD_UC8179_IO_ERROR,
  EPD_UC8179_BUSY_TIMEOUT,
  EPD_UC8179_NOT_INITIALIZED,
  EPD_UC8179_INVALID_TEXT,
  EPD_UC8179_OUT_OF_BOUNDS,
  EPD_UC8179_INVALID_STATE,
  EPD_UC8179_QUEUE_FULL,
  EPD_UC8179_INVALID_NUMBER
} EPD_UC8179_Status;

typedef enum
{
  /* These values are character-cell heights in pixels. */
  EPD_UC8179_TEXT_SIZE_8 = 8,
  EPD_UC8179_TEXT_SIZE_16 = 16,
  EPD_UC8179_TEXT_SIZE_24 = 24,
  EPD_UC8179_TEXT_SIZE_32 = 32,
  EPD_UC8179_TEXT_SIZE_48 = 48,
  EPD_UC8179_TEXT_SIZE_64 = 64,
  EPD_UC8179_TEXT_SIZE_NUMERIC_FIT = 104,
  EPD_UC8179_TEXT_SIZE_192 = 192
} EPD_UC8179_TextSize;

typedef enum
{
  EPD_UC8179_COLOR_BLACK = 0,
  EPD_UC8179_COLOR_WHITE
} EPD_UC8179_Color;

typedef struct
{
  char text[EPD_UC8179_MAX_TEXT_BYTES];
  uint16_t x;
  uint16_t y;
  uint16_t field_width;
  EPD_UC8179_TextSize size;
  EPD_UC8179_Color color;
  uint8_t character_count;
} EPD_UC8179_TextItem;

typedef struct
{
  const uint8_t *pixels;
  uint16_t x;
  uint16_t y;
  uint16_t width;
  uint16_t height;
} EPD_UC8179_BitmapItem;

typedef void (*EPD_UC8179_RowRenderer)(void *context, uint8_t *row, uint16_t y);

typedef struct
{
  void *context;
  bool (*write)(void *context, bool data_mode, const uint8_t *buffer, uint16_t length);
  bool (*is_busy)(void *context);
  void (*set_reset)(void *context, bool high);
  void (*delay_ms)(void *context, uint32_t milliseconds);
} EPD_UC8179_Port;

typedef struct
{
  EPD_UC8179_Port port;
  bool initialized;
  bool frame_open;
  bool page_background_loaded;
  bool partial_mode_initialized;
  bool inverted;
  EPD_UC8179_Color frame_background;
  const uint8_t *page_background;
  EPD_UC8179_Color page_background_color;
  uint8_t frame_item_count;
  uint8_t frame_bitmap_count;
  EPD_UC8179_RowRenderer row_renderer;
  void *row_context;
  uint16_t row_x, row_y, row_width, row_height;
  /* The fixed command queue avoids allocating a full 48 KB framebuffer. */
  EPD_UC8179_TextItem frame_items[EPD_UC8179_MAX_FRAME_ITEMS];
  EPD_UC8179_BitmapItem frame_bitmaps[EPD_UC8179_MAX_FRAME_ITEMS];
} EPD_UC8179;

EPD_UC8179_Status EPD_UC8179_Init(EPD_UC8179 *display, const EPD_UC8179_Port *port);
/* Inverts subsequent full and partial frames; redraw the active page after changing it. */
EPD_UC8179_Status EPD_UC8179_SetInverted(EPD_UC8179 *display, bool inverted);
/*
 * Selects a backing bitmap for future full and partial refreshes without
 * immediately drawing it. The bitmap must remain valid while the page is active.
 */
EPD_UC8179_Status EPD_UC8179_SetPageBackground(EPD_UC8179 *display,
                                               const uint8_t *pixels,
                                               uint32_t pixel_data_size);
/* Selects a solid page background for the next frame without refreshing it. */
EPD_UC8179_Status EPD_UC8179_SetSolidPageBackground(EPD_UC8179 *display,
                                                    EPD_UC8179_Color color);
/*
 * Loads and fully refreshes an 800x480 page background (MSB first; 1 = black).
 * The bitmap must remain valid while the page is active.
 */
EPD_UC8179_Status EPD_UC8179_LoadPageBackground(EPD_UC8179 *display,
                                                const uint8_t *pixels,
                                                uint32_t pixel_data_size);
/* Loads a solid page background without reserving a full-screen bitmap in Flash. */
EPD_UC8179_Status EPD_UC8179_LoadSolidPageBackground(EPD_UC8179 *display,
                                                     EPD_UC8179_Color color);
/* BeginFrame queues drawing operations for either full or partial refresh. */
EPD_UC8179_Status EPD_UC8179_BeginFrame(EPD_UC8179 *display, EPD_UC8179_Color background);
/*
 * Queues one procedural item beneath text. The callback receives a full screen
 * row (MSB first, 1 = black) and must only modify its declared rectangle.
 * The callback and context must remain valid until the refresh completes.
 */
EPD_UC8179_Status EPD_UC8179_DrawRows(EPD_UC8179 *display,
                                      uint16_t x, uint16_t y,
                                      uint16_t width, uint16_t height,
                                      EPD_UC8179_RowRenderer renderer,
                                      void *context);
/*
 * Queues a top-to-bottom, row-packed 1-bit bitmap (MSB first; 1 = black,
 * 0 = white) beneath all text. Each row uses (width + 7) / 8 bytes.
 * The pixel data must remain valid until Refresh or RefreshPartial succeeds.
 */
EPD_UC8179_Status EPD_UC8179_DrawBitmap(EPD_UC8179 *display,
                                        const uint8_t *pixels,
                                        uint32_t pixel_data_size,
                                        uint16_t x,
                                        uint16_t y,
                                        uint16_t width,
                                        uint16_t height);
EPD_UC8179_Status EPD_UC8179_DrawText(EPD_UC8179 *display,
                                      const char *text,
                                      uint16_t x,
                                      uint16_t y,
                                      EPD_UC8179_TextSize size,
                                      EPD_UC8179_Color color);
/* Reserves a fixed-width field; an empty string restores the page background in that field. */
EPD_UC8179_Status EPD_UC8179_DrawTextField(EPD_UC8179 *display,
                                           const char *text,
                                           uint16_t x,
                                           uint16_t y,
                                           uint16_t field_width,
                                           EPD_UC8179_TextSize size,
                                           EPD_UC8179_Color color);
EPD_UC8179_Status EPD_UC8179_DrawUInt32(EPD_UC8179 *display,
                                        uint32_t value,
                                        uint16_t x,
                                        uint16_t y,
                                        EPD_UC8179_TextSize size,
                                        EPD_UC8179_Color color);
EPD_UC8179_Status EPD_UC8179_DrawUInt32Field(EPD_UC8179 *display,
                                             uint32_t value,
                                             uint16_t x,
                                             uint16_t y,
                                             uint16_t field_width,
                                             EPD_UC8179_TextSize size,
                                             EPD_UC8179_Color color);
EPD_UC8179_Status EPD_UC8179_DrawInt32(EPD_UC8179 *display,
                                       int32_t value,
                                       uint16_t x,
                                       uint16_t y,
                                       EPD_UC8179_TextSize size,
                                       EPD_UC8179_Color color);
EPD_UC8179_Status EPD_UC8179_DrawInt32Field(EPD_UC8179 *display,
                                            int32_t value,
                                            uint16_t x,
                                            uint16_t y,
                                            uint16_t field_width,
                                            EPD_UC8179_TextSize size,
                                            EPD_UC8179_Color color);
/* Floating-point values are rounded to 0-6 decimal places, using '.' as separator. */
EPD_UC8179_Status EPD_UC8179_DrawFloat(EPD_UC8179 *display,
                                       float value,
                                       uint8_t decimal_places,
                                       uint16_t x,
                                       uint16_t y,
                                       EPD_UC8179_TextSize size,
                                       EPD_UC8179_Color color);
EPD_UC8179_Status EPD_UC8179_DrawFloatField(EPD_UC8179 *display,
                                            float value,
                                            uint8_t decimal_places,
                                            uint16_t x,
                                            uint16_t y,
                                            uint16_t field_width,
                                            EPD_UC8179_TextSize size,
                                            EPD_UC8179_Color color);
EPD_UC8179_Status EPD_UC8179_DrawDouble(EPD_UC8179 *display,
                                        double value,
                                        uint8_t decimal_places,
                                        uint16_t x,
                                        uint16_t y,
                                        EPD_UC8179_TextSize size,
                                        EPD_UC8179_Color color);
EPD_UC8179_Status EPD_UC8179_DrawDoubleField(EPD_UC8179 *display,
                                             double value,
                                             uint8_t decimal_places,
                                             uint16_t x,
                                             uint16_t y,
                                             uint16_t field_width,
                                             EPD_UC8179_TextSize size,
                                             EPD_UC8179_Color color);
EPD_UC8179_Status EPD_UC8179_Refresh(EPD_UC8179 *display);
/*
 * Rebuilds the queued areas from the active page background and refreshes their
 * bounding window. Queue every dynamic item that intersects that window.
 */
EPD_UC8179_Status EPD_UC8179_RefreshPartial(EPD_UC8179 *display);

#endif
