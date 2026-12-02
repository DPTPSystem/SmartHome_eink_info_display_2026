#include "epd_uc8179.h"
#include "epd_uc8179_font_5x7.h"

#include <stddef.h>
#include <string.h>

#define EPD_ROW_BYTES (EPD_UC8179_WIDTH / 8U)
#define EPD_BUSY_TIMEOUT_MS 15000U
#define EPD_TEXT_CELL_WIDTH 6U
#define EPD_NUMERIC_FIT_MAX_CHARACTERS 10U

static EPD_UC8179_Status write_bytes(EPD_UC8179 *display,
                                     bool data_mode,
                                     const uint8_t *buffer,
                                     uint16_t length)
{
  if ((buffer == NULL) || (length == 0U))
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }

  if (!display->port.write(display->port.context, data_mode, buffer, length))
  {
    return EPD_UC8179_IO_ERROR;
  }

  return EPD_UC8179_OK;
}

static EPD_UC8179_Status write_command(EPD_UC8179 *display, uint8_t command)
{
  return write_bytes(display, false, &command, 1U);
}

static EPD_UC8179_Status write_data(EPD_UC8179 *display, uint8_t data)
{
  return write_bytes(display, true, &data, 1U);
}

static EPD_UC8179_Status wait_until_ready(EPD_UC8179 *display)
{
  uint32_t elapsed_ms = 0U;

  while (display->port.is_busy(display->port.context))
  {
    if (elapsed_ms >= EPD_BUSY_TIMEOUT_MS)
    {
      return EPD_UC8179_BUSY_TIMEOUT;
    }

    display->port.delay_ms(display->port.context, 1U);
    elapsed_ms++;
  }

  return EPD_UC8179_OK;
}

EPD_UC8179_Status EPD_UC8179_Init(EPD_UC8179 *display, const EPD_UC8179_Port *port)
{
  static const uint8_t booster_settings[] = {0x27U, 0x27U, 0x18U, 0x17U};
  EPD_UC8179_Status status;

  if ((display == NULL) || (port == NULL) ||
      (port->write == NULL) || (port->is_busy == NULL) ||
      (port->set_reset == NULL) || (port->delay_ms == NULL))
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }

  display->port = *port;
  display->initialized = false;
  display->frame_open = false;
  display->frame_background = EPD_UC8179_COLOR_WHITE;
  display->frame_item_count = 0U;
  display->frame_bitmap_count = 0U;

  display->port.set_reset(display->port.context, false);
  display->port.delay_ms(display->port.context, 10U);
  display->port.set_reset(display->port.context, true);
  display->port.delay_ms(display->port.context, 10U);

  status = write_command(display, 0x00U);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = write_data(display, 0x1FU);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  status = write_command(display, 0x50U);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = write_data(display, 0x10U);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = write_data(display, 0x07U);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  status = write_command(display, 0x04U);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  display->port.delay_ms(display->port.context, 100U);
  status = wait_until_ready(display);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  status = write_command(display, 0x06U);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = write_bytes(display, true, booster_settings, sizeof(booster_settings));
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  status = write_command(display, 0xE0U);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = write_data(display, 0x02U);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = write_command(display, 0xE5U);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = write_data(display, 0x5AU);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  display->initialized = true;
  return EPD_UC8179_OK;
}

static bool decode_utf8_character(const char **text, uint32_t *codepoint)
{
  const uint8_t *bytes = (const uint8_t *)*text;

  if (bytes[0] < 0x80U)
  {
    *codepoint = bytes[0];
    *text += 1;
    return true;
  }

  if ((bytes[0] >= 0xC2U) && (bytes[0] <= 0xDFU) &&
      ((bytes[1] & 0xC0U) == 0x80U))
  {
    *codepoint = (((uint32_t)(bytes[0] & 0x1FU)) << 6U) |
                 (uint32_t)(bytes[1] & 0x3FU);
    *text += 2;
    return true;
  }

  return false;
}

static bool get_text_scale(EPD_UC8179_TextSize size, uint8_t *scale)
{
  switch (size)
  {
    case EPD_UC8179_TEXT_SIZE_8:  *scale = 1U; return true;
    case EPD_UC8179_TEXT_SIZE_16: *scale = 2U; return true;
    case EPD_UC8179_TEXT_SIZE_24: *scale = 3U; return true;
    case EPD_UC8179_TEXT_SIZE_32: *scale = 4U; return true;
    case EPD_UC8179_TEXT_SIZE_48: *scale = 6U; return true;
    case EPD_UC8179_TEXT_SIZE_64: *scale = 8U; return true;
    case EPD_UC8179_TEXT_SIZE_NUMERIC_FIT: *scale = 13U; return true;
    default: return false;
  }
}

static bool is_numeric_fit_character(uint32_t codepoint)
{
  return ((codepoint >= '0') && (codepoint <= '9')) ||
         (codepoint == ':') || (codepoint == '-') || (codepoint == '.');
}

static EPD_UC8179_Status validate_text(const char *text,
                                       uint16_t x,
                                       uint16_t y,
                                       EPD_UC8179_TextSize size,
                                       EPD_UC8179_Color color,
                                       uint8_t *scale,
                                       uint8_t *character_count,
                                       uint8_t *text_byte_count)
{
  const char *cursor = text;
  uint16_t count = 0U;
  uint32_t text_width = 0U;
  size_t text_bytes = 0U;

  if ((text == NULL) || (scale == NULL) || (character_count == NULL) ||
      (text_byte_count == NULL) ||
      ((color != EPD_UC8179_COLOR_BLACK) && (color != EPD_UC8179_COLOR_WHITE)) ||
      !get_text_scale(size, scale))
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }

  while (*cursor != '\0')
  {
    uint32_t codepoint;

    if (!decode_utf8_character(&cursor, &codepoint) ||
        !EPD_UC8179_Font5x7_IsSupported(codepoint) ||
        ((size == EPD_UC8179_TEXT_SIZE_NUMERIC_FIT) &&
         !is_numeric_fit_character(codepoint)))
    {
      return EPD_UC8179_INVALID_TEXT;
    }

    count++;
    text_bytes = (size_t)(cursor - text);
    if (text_bytes >= EPD_UC8179_MAX_TEXT_BYTES)
    {
      return EPD_UC8179_INVALID_TEXT;
    }

    text_width = (uint32_t)count * EPD_TEXT_CELL_WIDTH * (uint32_t)*scale;
    if (text_width > EPD_UC8179_WIDTH)
    {
      return EPD_UC8179_OUT_OF_BOUNDS;
    }

    if ((size == EPD_UC8179_TEXT_SIZE_NUMERIC_FIT) &&
        (count > EPD_NUMERIC_FIT_MAX_CHARACTERS))
    {
      return EPD_UC8179_OUT_OF_BOUNDS;
    }
  }

  if (count == 0U)
  {
    return EPD_UC8179_INVALID_TEXT;
  }

  text_bytes = (size_t)(cursor - text);
  if (((uint32_t)x + text_width > EPD_UC8179_WIDTH) ||
      ((uint32_t)y + (uint32_t)size > EPD_UC8179_HEIGHT))
  {
    return EPD_UC8179_OUT_OF_BOUNDS;
  }

  *character_count = (uint8_t)count;
  *text_byte_count = (uint8_t)text_bytes;
  return EPD_UC8179_OK;
}

static EPD_UC8179_Status queue_text(EPD_UC8179 *display,
                                    const char *text,
                                    uint16_t x,
                                    uint16_t y,
                                    EPD_UC8179_TextSize size,
                                    EPD_UC8179_Color color)
{
  EPD_UC8179_TextItem *item;
  EPD_UC8179_Status status;
  uint8_t scale;
  uint8_t character_count;
  uint8_t text_byte_count;

  if (display == NULL)
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }
  if (!display->initialized)
  {
    return EPD_UC8179_NOT_INITIALIZED;
  }
  if (!display->frame_open)
  {
    return EPD_UC8179_INVALID_STATE;
  }
  if (display->frame_item_count >= EPD_UC8179_MAX_FRAME_ITEMS)
  {
    return EPD_UC8179_QUEUE_FULL;
  }

  status = validate_text(text,
                         x,
                         y,
                         size,
                         color,
                         &scale,
                         &character_count,
                         &text_byte_count);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  item = &display->frame_items[display->frame_item_count];
  memcpy(item->text, text, text_byte_count);
  item->text[text_byte_count] = '\0';
  item->x = x;
  item->y = y;
  item->size = size;
  item->color = color;
  item->character_count = character_count;
  display->frame_item_count++;
  return EPD_UC8179_OK;
}

static uint8_t format_uint32(uint32_t value, char *buffer)
{
  char reversed[10];
  uint8_t digit_count = 0U;
  uint8_t index;

  do
  {
    reversed[digit_count++] = (char)('0' + (value % 10U));
    value /= 10U;
  } while (value > 0U);

  for (index = 0U; index < digit_count; index++)
  {
    buffer[index] = reversed[digit_count - index - 1U];
  }
  buffer[digit_count] = '\0';
  return digit_count;
}

static uint8_t format_int32(int32_t value, char *buffer)
{
  uint8_t length = 0U;
  uint32_t magnitude;

  if (value < 0)
  {
    buffer[length++] = '-';
    magnitude = (uint32_t)(-(int64_t)value);
  }
  else
  {
    magnitude = (uint32_t)value;
  }

  length = (uint8_t)(length + format_uint32(magnitude, &buffer[length]));
  return length;
}

static EPD_UC8179_Status format_real(double value,
                                    uint8_t decimal_places,
                                    char *buffer)
{
  uint32_t whole;
  uint32_t fraction;
  uint32_t factor = 1U;
  double magnitude;
  double scaled_fraction;
  uint8_t length = 0U;
  uint8_t index;
  bool negative;

  if (decimal_places > 6U)
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }
  if (value != value)
  {
    return EPD_UC8179_INVALID_NUMBER;
  }
  if ((value > 4294967295.0) || (value < -4294967295.0))
  {
    return EPD_UC8179_OUT_OF_BOUNDS;
  }

  negative = (value < 0.0);
  magnitude = negative ? -value : value;
  whole = (uint32_t)magnitude;
  for (index = 0U; index < decimal_places; index++)
  {
    factor *= 10U;
  }

  scaled_fraction = ((magnitude - (double)whole) * (double)factor) + 0.5;
  fraction = (uint32_t)scaled_fraction;
  if (fraction >= factor)
  {
    if (whole == UINT32_MAX)
    {
      return EPD_UC8179_OUT_OF_BOUNDS;
    }
    whole++;
    fraction = 0U;
  }

  if (negative)
  {
    buffer[length++] = '-';
  }
  length = (uint8_t)(length + format_uint32(whole, &buffer[length]));

  if (decimal_places > 0U)
  {
    buffer[length++] = '.';
    for (index = decimal_places; index > 0U; index--)
    {
      buffer[length + index - 1U] = (char)('0' + (fraction % 10U));
      fraction /= 10U;
    }
    length = (uint8_t)(length + decimal_places);
  }

  buffer[length] = '\0';
  return EPD_UC8179_OK;
}

static bool draw_text_item_row(uint8_t *buffer,
                               const EPD_UC8179_TextItem *item,
                               uint16_t screen_y)
{
  const char *cursor = item->text;
  uint8_t scale;
  uint8_t glyph_y;
  uint8_t character_index;

  if (!get_text_scale(item->size, &scale))
  {
    return false;
  }
  if (((uint32_t)screen_y < (uint32_t)item->y) ||
      ((uint32_t)screen_y >= ((uint32_t)item->y + (7U * scale))))
  {
    return true;
  }

  glyph_y = (uint8_t)((screen_y - item->y) / scale);
  for (character_index = 0U; character_index < item->character_count; character_index++)
  {
    uint32_t codepoint;
    uint8_t glyph;
    uint8_t column;
    uint16_t character_x = (uint16_t)(item->x +
                                      (character_index * EPD_TEXT_CELL_WIDTH * scale));

    if (!decode_utf8_character(&cursor, &codepoint))
    {
      return false;
    }

    glyph = EPD_UC8179_Font5x7_GetRow(codepoint, glyph_y);
    for (column = 0U; column < 5U; column++)
    {
      uint8_t scale_x;
      uint16_t pixel_x;
      uint8_t pixel_mask;

      if ((glyph & (uint8_t)(1U << (4U - column))) == 0U)
      {
        continue;
      }

      for (scale_x = 0U; scale_x < scale; scale_x++)
      {
        pixel_x = (uint16_t)(character_x + (column * scale) + scale_x);
        pixel_mask = (uint8_t)(0x80U >> (pixel_x % 8U));
        if (item->color == EPD_UC8179_COLOR_BLACK)
        {
          buffer[pixel_x / 8U] |= pixel_mask;
        }
        else
        {
          buffer[pixel_x / 8U] &= (uint8_t)~pixel_mask;
        }
      }
    }
  }

  return true;
}

static void draw_bitmap_item_row(uint8_t *buffer,
                                 const EPD_UC8179_BitmapItem *item,
                                 uint16_t screen_y)
{
  uint16_t image_y;
  uint16_t image_x;
  uint32_t bitmap_row_bytes = ((uint32_t)item->width + 7U) / 8U;
  const uint8_t *bitmap_row;

  if (((uint32_t)screen_y < (uint32_t)item->y) ||
      ((uint32_t)screen_y >= ((uint32_t)item->y + item->height)))
  {
    return;
  }

  image_y = (uint16_t)(screen_y - item->y);
  bitmap_row = &item->pixels[(uint32_t)image_y * bitmap_row_bytes];
  for (image_x = 0U; image_x < item->width; image_x++)
  {
    uint16_t pixel_x = (uint16_t)(item->x + image_x);
    uint8_t pixel_mask = (uint8_t)(0x80U >> (pixel_x % 8U));
    uint8_t source_mask = (uint8_t)(0x80U >> (image_x % 8U));

    if ((bitmap_row[image_x / 8U] & source_mask) != 0U)
    {
      buffer[pixel_x / 8U] |= pixel_mask;
    }
    else
    {
      buffer[pixel_x / 8U] &= (uint8_t)~pixel_mask;
    }
  }
}

static bool render_frame_row(EPD_UC8179 *display, uint8_t *buffer, uint16_t y)
{
  uint8_t background = (display->frame_background == EPD_UC8179_COLOR_BLACK) ?
                       0xFFU : 0x00U;

  memset(buffer, background, EPD_ROW_BYTES);
  for (uint8_t bitmap_index = 0U;
       bitmap_index < display->frame_bitmap_count;
       bitmap_index++)
  {
    draw_bitmap_item_row(buffer, &display->frame_bitmaps[bitmap_index], y);
  }
  for (uint8_t item_index = 0U; item_index < display->frame_item_count; item_index++)
  {
    if (!draw_text_item_row(buffer, &display->frame_items[item_index], y))
    {
      return false;
    }
  }

  return true;
}

EPD_UC8179_Status EPD_UC8179_BeginFrame(EPD_UC8179 *display, EPD_UC8179_Color background)
{
  if (display == NULL)
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }
  if (!display->initialized)
  {
    return EPD_UC8179_NOT_INITIALIZED;
  }
  if ((background != EPD_UC8179_COLOR_BLACK) &&
      (background != EPD_UC8179_COLOR_WHITE))
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }
  if (display->frame_open)
  {
    return EPD_UC8179_INVALID_STATE;
  }

  display->frame_background = background;
  display->frame_item_count = 0U;
  display->frame_bitmap_count = 0U;
  display->frame_open = true;
  return EPD_UC8179_OK;
}

EPD_UC8179_Status EPD_UC8179_DrawBitmap(EPD_UC8179 *display,
                                        const uint8_t *pixels,
                                        uint32_t pixel_data_size,
                                        uint16_t x,
                                        uint16_t y,
                                        uint16_t width,
                                        uint16_t height)
{
  uint32_t bitmap_row_bytes = ((uint32_t)width + 7U) / 8U;
  uint32_t required_data_size = bitmap_row_bytes * height;
  EPD_UC8179_BitmapItem *item;

  if ((display == NULL) || (pixels == NULL) || (width == 0U) || (height == 0U) ||
      (pixel_data_size < required_data_size))
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }
  if (!display->initialized)
  {
    return EPD_UC8179_NOT_INITIALIZED;
  }
  if (!display->frame_open)
  {
    return EPD_UC8179_INVALID_STATE;
  }
  if (display->frame_bitmap_count >= EPD_UC8179_MAX_FRAME_ITEMS)
  {
    return EPD_UC8179_QUEUE_FULL;
  }
  if (((uint32_t)x + width > EPD_UC8179_WIDTH) ||
      ((uint32_t)y + height > EPD_UC8179_HEIGHT))
  {
    return EPD_UC8179_OUT_OF_BOUNDS;
  }

  item = &display->frame_bitmaps[display->frame_bitmap_count];
  item->pixels = pixels;
  item->x = x;
  item->y = y;
  item->width = width;
  item->height = height;
  display->frame_bitmap_count++;
  return EPD_UC8179_OK;
}

EPD_UC8179_Status EPD_UC8179_DrawText(EPD_UC8179 *display,
                                      const char *text,
                                      uint16_t x,
                                      uint16_t y,
                                      EPD_UC8179_TextSize size,
                                      EPD_UC8179_Color color)
{
  return queue_text(display, text, x, y, size, color);
}

EPD_UC8179_Status EPD_UC8179_DrawUInt32(EPD_UC8179 *display,
                                        uint32_t value,
                                        uint16_t x,
                                        uint16_t y,
                                        EPD_UC8179_TextSize size,
                                        EPD_UC8179_Color color)
{
  char text[11];

  (void)format_uint32(value, text);
  return queue_text(display, text, x, y, size, color);
}

EPD_UC8179_Status EPD_UC8179_DrawInt32(EPD_UC8179 *display,
                                       int32_t value,
                                       uint16_t x,
                                       uint16_t y,
                                       EPD_UC8179_TextSize size,
                                       EPD_UC8179_Color color)
{
  char text[12];

  (void)format_int32(value, text);
  return queue_text(display, text, x, y, size, color);
}

EPD_UC8179_Status EPD_UC8179_DrawFloat(EPD_UC8179 *display,
                                       float value,
                                       uint8_t decimal_places,
                                       uint16_t x,
                                       uint16_t y,
                                       EPD_UC8179_TextSize size,
                                       EPD_UC8179_Color color)
{
  char text[EPD_UC8179_MAX_TEXT_BYTES];
  EPD_UC8179_Status status = format_real((double)value, decimal_places, text);

  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  return queue_text(display, text, x, y, size, color);
}

EPD_UC8179_Status EPD_UC8179_DrawDouble(EPD_UC8179 *display,
                                        double value,
                                        uint8_t decimal_places,
                                        uint16_t x,
                                        uint16_t y,
                                        EPD_UC8179_TextSize size,
                                        EPD_UC8179_Color color)
{
  char text[EPD_UC8179_MAX_TEXT_BYTES];
  EPD_UC8179_Status status = format_real(value, decimal_places, text);

  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  return queue_text(display, text, x, y, size, color);
}

EPD_UC8179_Status EPD_UC8179_Refresh(EPD_UC8179 *display)
{
  uint8_t row[EPD_ROW_BYTES];
  uint8_t background;
  EPD_UC8179_Status status;

  if (display == NULL)
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }
  if (!display->initialized)
  {
    return EPD_UC8179_NOT_INITIALIZED;
  }
  if (!display->frame_open)
  {
    return EPD_UC8179_INVALID_STATE;
  }

  background = (display->frame_background == EPD_UC8179_COLOR_BLACK) ? 0xFFU : 0x00U;
  memset(row, background, sizeof(row));
  status = write_command(display, 0x10U);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  for (uint16_t screen_y = 0U; screen_y < EPD_UC8179_HEIGHT; screen_y++)
  {
    status = write_bytes(display, true, row, sizeof(row));
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
  }

  status = write_command(display, 0x13U);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  for (uint16_t screen_y = 0U; screen_y < EPD_UC8179_HEIGHT; screen_y++)
  {
    if (!render_frame_row(display, row, screen_y))
    {
      return EPD_UC8179_INVALID_TEXT;
    }
    status = write_bytes(display, true, row, sizeof(row));
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
  }

  status = write_command(display, 0x12U);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  display->port.delay_ms(display->port.context, 1U);
  status = wait_until_ready(display);
  if (status == EPD_UC8179_OK)
  {
    display->frame_open = false;
    display->frame_item_count = 0U;
    display->frame_bitmap_count = 0U;
  }
  return status;
}
