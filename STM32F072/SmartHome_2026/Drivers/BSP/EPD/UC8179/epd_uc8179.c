#include "epd_uc8179.h"
#include "epd_uc8179_font_5x7.h"

#include <stddef.h>
#include <string.h>

#define EPD_ROW_BYTES (EPD_UC8179_WIDTH / 8U)
#define EPD_PAGE_BITMAP_BYTES (EPD_ROW_BYTES * EPD_UC8179_HEIGHT)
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

static void convert_row_to_panel_polarity(uint8_t *row, uint16_t length, bool inverted)
{
  /* The renderer uses 1=black; the UC8179 RAM uses 0=black. */
  if (!inverted)
  {
    for (uint16_t byte_index = 0U; byte_index < length; byte_index++)
    {
      row[byte_index] = (uint8_t)~row[byte_index];
    }
  }
}

static EPD_UC8179_Status write_command(EPD_UC8179 *display, uint8_t command)
{
  return write_bytes(display, false, &command, 1U);
}

static EPD_UC8179_Status write_data(EPD_UC8179 *display, uint8_t data)
{
  return write_bytes(display, true, &data, 1U);
}

static EPD_UC8179_Status write_register(EPD_UC8179 *display,
                                        uint8_t command,
                                        const uint8_t *data,
                                        uint16_t length)
{
  EPD_UC8179_Status status = write_command(display, command);

  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  return write_bytes(display, true, data, length);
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
  display->page_background_loaded = false;
  display->partial_mode_initialized = false;
  display->inverted = false;
  display->page_background = NULL;
  display->frame_background = EPD_UC8179_COLOR_WHITE;
  display->page_background_color = EPD_UC8179_COLOR_WHITE;
  display->frame_item_count = 0U;
  display->frame_bitmap_count = 0U;
  display->row_renderer = NULL;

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

EPD_UC8179_Status EPD_UC8179_SetInverted(EPD_UC8179 *display, bool inverted)
{
  if (display == NULL) return EPD_UC8179_INVALID_ARGUMENT;
  if (!display->initialized) return EPD_UC8179_NOT_INITIALIZED;
  if (display->frame_open) return EPD_UC8179_INVALID_STATE;
  display->inverted = inverted;
  return EPD_UC8179_OK;
}

EPD_UC8179_Status EPD_UC8179_SetPageBackground(EPD_UC8179 *display,
                                               const uint8_t *pixels,
                                               uint32_t pixel_data_size)
{
  if ((display == NULL) || (pixels == NULL) ||
      (pixel_data_size < EPD_PAGE_BITMAP_BYTES))
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }
  if (!display->initialized)
  {
    return EPD_UC8179_NOT_INITIALIZED;
  }
  if (display->frame_open)
  {
    return EPD_UC8179_INVALID_STATE;
  }

  display->page_background = pixels;
  display->page_background_color = EPD_UC8179_COLOR_WHITE;
  display->page_background_loaded = true;
  return EPD_UC8179_OK;
}

EPD_UC8179_Status EPD_UC8179_SetSolidPageBackground(EPD_UC8179 *display,
                                                    EPD_UC8179_Color color)
{
  if ((display == NULL) ||
      ((color != EPD_UC8179_COLOR_BLACK) && (color != EPD_UC8179_COLOR_WHITE)))
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }
  if (!display->initialized)
  {
    return EPD_UC8179_NOT_INITIALIZED;
  }
  if (display->frame_open)
  {
    return EPD_UC8179_INVALID_STATE;
  }

  display->page_background = NULL;
  display->page_background_color = color;
  display->page_background_loaded = true;
  return EPD_UC8179_OK;
}

static EPD_UC8179_Status configure_panel_mode(EPD_UC8179 *display, bool partial)
{
  static const uint8_t panel_setting[] = {0x1FU};
  static const uint8_t power_setting[] = {0x07U, 0x07U, 0x3FU, 0x3FU, 0x09U};
  static const uint8_t booster_settings[] = {0x17U, 0x17U, 0x28U, 0x17U};
  static const uint8_t resolution[] = {0x03U, 0x20U, 0x01U, 0xE0U};
  static const uint8_t duspi[] = {0x00U};
  static const uint8_t vcom_interval[] = {0x29U, 0x07U};
  static const uint8_t tcon_setting[] = {0x22U};
  static const uint8_t pws_setting[] = {0x22U};
  static const uint8_t cascade_setting[] = {0x02U};
  uint8_t temperature = partial ? 0x6EU : 0x5AU;
  EPD_UC8179_Status status;

  status = write_register(display, 0x00U, panel_setting, sizeof(panel_setting));
  if (status == EPD_UC8179_OK)
  {
    status = write_register(display, 0x01U, power_setting, sizeof(power_setting));
  }
  if (status == EPD_UC8179_OK)
  {
    status = write_register(display, 0x06U, booster_settings, sizeof(booster_settings));
  }
  if (status == EPD_UC8179_OK)
  {
    status = write_register(display, 0x61U, resolution, sizeof(resolution));
  }
  if (status == EPD_UC8179_OK)
  {
    status = write_register(display, 0x15U, duspi, sizeof(duspi));
  }
  if (status == EPD_UC8179_OK)
  {
    status = write_register(display, 0x50U, vcom_interval, sizeof(vcom_interval));
  }
  if (status == EPD_UC8179_OK)
  {
    status = write_register(display, 0x60U, tcon_setting, sizeof(tcon_setting));
  }
  if (status == EPD_UC8179_OK)
  {
    status = write_register(display, 0xE3U, pws_setting, sizeof(pws_setting));
  }
  if (status == EPD_UC8179_OK)
  {
    status = write_register(display, 0xE0U, cascade_setting, sizeof(cascade_setting));
  }
  if (status == EPD_UC8179_OK)
  {
    status = write_register(display, 0xE5U, &temperature, sizeof(temperature));
  }
  if (status == EPD_UC8179_OK)
  {
    display->partial_mode_initialized = partial;
  }

  return status;
}

static EPD_UC8179_Status load_page_background(EPD_UC8179 *display,
                                              const uint8_t *pixels,
                                              EPD_UC8179_Color color);

EPD_UC8179_Status EPD_UC8179_LoadPageBackground(EPD_UC8179 *display,
                                                const uint8_t *pixels,
                                                uint32_t pixel_data_size)
{
  if ((pixels == NULL) || (pixel_data_size < EPD_PAGE_BITMAP_BYTES))
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }
  return load_page_background(display, pixels, EPD_UC8179_COLOR_WHITE);
}

EPD_UC8179_Status EPD_UC8179_LoadSolidPageBackground(EPD_UC8179 *display,
                                                     EPD_UC8179_Color color)
{
  return load_page_background(display, NULL, color);
}

static EPD_UC8179_Status load_page_background(EPD_UC8179 *display,
                                              const uint8_t *pixels,
                                              EPD_UC8179_Color color)
{
  uint8_t row[EPD_ROW_BYTES];
  uint8_t background;
  bool previous_page_loaded;
  EPD_UC8179_Status status;

  if ((display == NULL) ||
      ((color != EPD_UC8179_COLOR_BLACK) && (color != EPD_UC8179_COLOR_WHITE)))
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }
  if (!display->initialized)
  {
    return EPD_UC8179_NOT_INITIALIZED;
  }
  if (display->frame_open)
  {
    return EPD_UC8179_INVALID_STATE;
  }

  previous_page_loaded = display->page_background_loaded;
  display->page_background_loaded = false;
  background = (color == EPD_UC8179_COLOR_BLACK) ? 0xFFU : 0x00U;
  status = configure_panel_mode(display, false);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  if (!previous_page_loaded)
  {
    memset(row, 0x00U, sizeof(row));
    convert_row_to_panel_polarity(row, sizeof(row), display->inverted);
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
    memset(row, background, sizeof(row));
  }

  status = write_command(display, 0x13U);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  for (uint16_t screen_y = 0U; screen_y < EPD_UC8179_HEIGHT; screen_y++)
  {
    if (pixels == NULL)
    {
      memset(row, background, sizeof(row));
    }
    else
    {
      memcpy(row,
             &pixels[(uint32_t)screen_y * EPD_ROW_BYTES],
             sizeof(row));
    }
    convert_row_to_panel_polarity(row, sizeof(row), display->inverted);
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
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  display->page_background = pixels;
  display->page_background_color = color;
  display->page_background_loaded = true;
  display->frame_item_count = 0U;
  display->frame_bitmap_count = 0U;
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
    case EPD_UC8179_TEXT_SIZE_192: *scale = 24U; return true;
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
                                    EPD_UC8179_Color color,
                                    uint16_t field_width)
{
  EPD_UC8179_TextItem *item;
  EPD_UC8179_Status status;
  uint8_t scale;
  uint8_t character_count;
  uint8_t text_byte_count;
  uint32_t text_width;
  uint16_t reserved_width;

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

  if ((field_width > 0U) && (text != NULL) && (text[0] == '\0'))
  {
    if (((color != EPD_UC8179_COLOR_BLACK) && (color != EPD_UC8179_COLOR_WHITE)) ||
        !get_text_scale(size, &scale))
    {
      return EPD_UC8179_INVALID_ARGUMENT;
    }

    character_count = 0U;
    text_byte_count = 0U;
    status = EPD_UC8179_OK;
  }
  else
  {
    status = validate_text(text,
                           x,
                           y,
                           size,
                           color,
                           &scale,
                           &character_count,
                           &text_byte_count);
  }
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  text_width = (uint32_t)character_count * EPD_TEXT_CELL_WIDTH * scale;
  reserved_width = (field_width == 0U) ? (uint16_t)text_width : field_width;
  if (((uint32_t)x + reserved_width > EPD_UC8179_WIDTH) ||
      ((uint32_t)y + (uint32_t)size > EPD_UC8179_HEIGHT) ||
      (reserved_width < text_width))
  {
    return EPD_UC8179_OUT_OF_BOUNDS;
  }

  item = &display->frame_items[display->frame_item_count];
  memcpy(item->text, text, text_byte_count);
  item->text[text_byte_count] = '\0';
  item->x = x;
  item->y = y;
  item->field_width = reserved_width;
  item->size = size;
  item->color = color;
  item->character_count = character_count;
  display->frame_item_count++;
  return EPD_UC8179_OK;
}

static EPD_UC8179_Status queue_text_field(EPD_UC8179 *display,
                                          const char *text,
                                          uint16_t x,
                                          uint16_t y,
                                          uint16_t field_width,
                                          EPD_UC8179_TextSize size,
                                          EPD_UC8179_Color color)
{
  if (field_width == 0U)
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }
  return queue_text(display, text, x, y, size, color, field_width);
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
  if ((display->row_renderer != NULL) && (y >= display->row_y) &&
      ((uint32_t)y < (uint32_t)display->row_y + display->row_height))
  {
    display->row_renderer(display->row_context, buffer, y);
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

static bool render_page_row(EPD_UC8179 *display, uint8_t *buffer, uint16_t y)
{
  if (display->page_background == NULL)
  {
    uint8_t background = (display->page_background_color == EPD_UC8179_COLOR_BLACK) ?
                         0xFFU : 0x00U;
    memset(buffer, background, EPD_ROW_BYTES);
  }
  else
  {
    memcpy(buffer,
           &display->page_background[(uint32_t)y * EPD_ROW_BYTES],
           EPD_ROW_BYTES);
  }
  for (uint8_t bitmap_index = 0U;
       bitmap_index < display->frame_bitmap_count;
       bitmap_index++)
  {
    draw_bitmap_item_row(buffer, &display->frame_bitmaps[bitmap_index], y);
  }
  if ((display->row_renderer != NULL) && (y >= display->row_y) &&
      ((uint32_t)y < (uint32_t)display->row_y + display->row_height))
  {
    display->row_renderer(display->row_context, buffer, y);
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

static void extend_partial_bounds(uint16_t x,
                                  uint16_t y,
                                  uint16_t width,
                                  uint16_t height,
                                  uint16_t *min_x,
                                  uint16_t *min_y,
                                  uint16_t *max_x,
                                  uint16_t *max_y)
{
  uint16_t right = (uint16_t)(x + width);
  uint16_t bottom = (uint16_t)(y + height);

  if (x < *min_x)
  {
    *min_x = x;
  }
  if (y < *min_y)
  {
    *min_y = y;
  }
  if (right > *max_x)
  {
    *max_x = right;
  }
  if (bottom > *max_y)
  {
    *max_y = bottom;
  }
}

static EPD_UC8179_Status write_partial_window(EPD_UC8179 *display,
                                              uint16_t x,
                                              uint16_t y,
                                              uint16_t width,
                                              uint16_t height)
{
  uint16_t x_end = (uint16_t)(x + width - 1U);
  uint16_t y_end = (uint16_t)(y + height - 1U);
  uint8_t window[] =
  {
    (uint8_t)(x >> 8U),
    (uint8_t)x,
    (uint8_t)(x_end >> 8U),
    (uint8_t)x_end,
    (uint8_t)(y >> 8U),
    (uint8_t)y,
    (uint8_t)(y_end >> 8U),
    (uint8_t)y_end,
    0x01U
  };

  return write_register(display, 0x90U, window, sizeof(window));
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
  display->row_renderer = NULL;
  display->frame_open = true;
  return EPD_UC8179_OK;
}

EPD_UC8179_Status EPD_UC8179_DrawRows(EPD_UC8179 *display,
                                      uint16_t x, uint16_t y,
                                      uint16_t width, uint16_t height,
                                      EPD_UC8179_RowRenderer renderer,
                                      void *context)
{
  if ((display == NULL) || (renderer == NULL) || (width == 0U) || (height == 0U))
    return EPD_UC8179_INVALID_ARGUMENT;
  if (!display->initialized) return EPD_UC8179_NOT_INITIALIZED;
  if (!display->frame_open) return EPD_UC8179_INVALID_STATE;
  if (display->row_renderer != NULL) return EPD_UC8179_QUEUE_FULL;
  if (((uint32_t)x + width > EPD_UC8179_WIDTH) ||
      ((uint32_t)y + height > EPD_UC8179_HEIGHT)) return EPD_UC8179_OUT_OF_BOUNDS;
  display->row_x = x;
  display->row_y = y;
  display->row_width = width;
  display->row_height = height;
  display->row_renderer = renderer;
  display->row_context = context;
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
  return queue_text(display, text, x, y, size, color, 0U);
}

EPD_UC8179_Status EPD_UC8179_DrawTextField(EPD_UC8179 *display,
                                           const char *text,
                                           uint16_t x,
                                           uint16_t y,
                                           uint16_t field_width,
                                           EPD_UC8179_TextSize size,
                                           EPD_UC8179_Color color)
{
  return queue_text_field(display, text, x, y, field_width, size, color);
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
  return queue_text(display, text, x, y, size, color, 0U);
}

EPD_UC8179_Status EPD_UC8179_DrawUInt32Field(EPD_UC8179 *display,
                                             uint32_t value,
                                             uint16_t x,
                                             uint16_t y,
                                             uint16_t field_width,
                                             EPD_UC8179_TextSize size,
                                             EPD_UC8179_Color color)
{
  char text[11];

  (void)format_uint32(value, text);
  return queue_text_field(display, text, x, y, field_width, size, color);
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
  return queue_text(display, text, x, y, size, color, 0U);
}

EPD_UC8179_Status EPD_UC8179_DrawInt32Field(EPD_UC8179 *display,
                                            int32_t value,
                                            uint16_t x,
                                            uint16_t y,
                                            uint16_t field_width,
                                            EPD_UC8179_TextSize size,
                                            EPD_UC8179_Color color)
{
  char text[12];

  (void)format_int32(value, text);
  return queue_text_field(display, text, x, y, field_width, size, color);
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
  return queue_text(display, text, x, y, size, color, 0U);
}

EPD_UC8179_Status EPD_UC8179_DrawFloatField(EPD_UC8179 *display,
                                            float value,
                                            uint8_t decimal_places,
                                            uint16_t x,
                                            uint16_t y,
                                            uint16_t field_width,
                                            EPD_UC8179_TextSize size,
                                            EPD_UC8179_Color color)
{
  char text[EPD_UC8179_MAX_TEXT_BYTES];
  EPD_UC8179_Status status = format_real((double)value, decimal_places, text);

  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  return queue_text_field(display, text, x, y, field_width, size, color);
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
  return queue_text(display, text, x, y, size, color, 0U);
}

EPD_UC8179_Status EPD_UC8179_DrawDoubleField(EPD_UC8179 *display,
                                             double value,
                                             uint8_t decimal_places,
                                             uint16_t x,
                                             uint16_t y,
                                             uint16_t field_width,
                                             EPD_UC8179_TextSize size,
                                             EPD_UC8179_Color color)
{
  char text[EPD_UC8179_MAX_TEXT_BYTES];
  EPD_UC8179_Status status = format_real(value, decimal_places, text);

  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  return queue_text_field(display, text, x, y, field_width, size, color);
}

EPD_UC8179_Status EPD_UC8179_Refresh(EPD_UC8179 *display)
{
  uint8_t row[EPD_ROW_BYTES];
  uint8_t background;
  bool render_from_page;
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

  render_from_page = display->page_background_loaded;
  status = configure_panel_mode(display, false);
  if (status != EPD_UC8179_OK)
  {
    goto failed;
  }

  background = (display->frame_background == EPD_UC8179_COLOR_BLACK) ? 0xFFU : 0x00U;
  status = write_command(display, 0x10U);
  if (status != EPD_UC8179_OK)
  {
    goto failed;
  }
  for (uint16_t screen_y = 0U; screen_y < EPD_UC8179_HEIGHT; screen_y++)
  {
    if (render_from_page && (display->page_background != NULL))
    {
      memcpy(row,
             &display->page_background[(uint32_t)screen_y * EPD_ROW_BYTES],
             sizeof(row));
    }
    else
    {
      uint8_t base_color = render_from_page ?
        ((display->page_background_color == EPD_UC8179_COLOR_BLACK) ? 0xFFU : 0x00U) :
        background;
      memset(row, base_color, sizeof(row));
    }
    convert_row_to_panel_polarity(row, sizeof(row), display->inverted);
    status = write_bytes(display, true, row, sizeof(row));
    if (status != EPD_UC8179_OK)
    {
      goto failed;
    }
  }

  status = write_command(display, 0x13U);
  if (status != EPD_UC8179_OK)
  {
    goto failed;
  }
  for (uint16_t screen_y = 0U; screen_y < EPD_UC8179_HEIGHT; screen_y++)
  {
    if (!(render_from_page ?
          render_page_row(display, row, screen_y) :
          render_frame_row(display, row, screen_y)))
    {
      status = EPD_UC8179_INVALID_TEXT;
      goto failed;
    }
    convert_row_to_panel_polarity(row, sizeof(row), display->inverted);
    status = write_bytes(display, true, row, sizeof(row));
    if (status != EPD_UC8179_OK)
    {
      goto failed;
    }
  }

  status = write_command(display, 0x12U);
  if (status != EPD_UC8179_OK)
  {
    goto failed;
  }

  display->port.delay_ms(display->port.context, 1U);
  status = wait_until_ready(display);
  if (status != EPD_UC8179_OK)
  {
    goto failed;
  }

  display->frame_open = false;
  display->frame_item_count = 0U;
  display->frame_bitmap_count = 0U;
  return EPD_UC8179_OK;

failed:
  display->page_background_loaded = false;
  return status;
}

EPD_UC8179_Status EPD_UC8179_RefreshPartial(EPD_UC8179 *display)
{
  uint8_t row[EPD_ROW_BYTES];
  uint16_t min_x = EPD_UC8179_WIDTH;
  uint16_t min_y = EPD_UC8179_HEIGHT;
  uint16_t max_x = 0U;
  uint16_t max_y = 0U;
  uint16_t window_x;
  uint16_t window_y;
  uint16_t window_width;
  uint16_t window_height;
  uint16_t window_byte_width;
  EPD_UC8179_Status status;

  if (display == NULL)
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }
  if (!display->initialized)
  {
    return EPD_UC8179_NOT_INITIALIZED;
  }
  if (!display->frame_open || !display->page_background_loaded)
  {
    return EPD_UC8179_INVALID_STATE;
  }

  for (uint8_t item_index = 0U; item_index < display->frame_item_count; item_index++)
  {
    EPD_UC8179_TextItem *item = &display->frame_items[item_index];

    extend_partial_bounds(item->x,
                          item->y,
                          item->field_width,
                          (uint16_t)item->size,
                          &min_x,
                          &min_y,
                          &max_x,
                          &max_y);
  }
  for (uint8_t bitmap_index = 0U;
       bitmap_index < display->frame_bitmap_count;
       bitmap_index++)
  {
    EPD_UC8179_BitmapItem *item = &display->frame_bitmaps[bitmap_index];

    extend_partial_bounds(item->x,
                          item->y,
                          item->width,
                          item->height,
                          &min_x,
                          &min_y,
                          &max_x,
                          &max_y);
  }
  if (display->row_renderer != NULL)
  {
    extend_partial_bounds(display->row_x, display->row_y,
                          display->row_width, display->row_height,
                          &min_x, &min_y, &max_x, &max_y);
  }
  if ((max_x <= min_x) || (max_y <= min_y))
  {
    return EPD_UC8179_INVALID_STATE;
  }

  window_x = (uint16_t)(min_x & 0xFFF8U);
  window_y = min_y;
  max_x = (uint16_t)((max_x + 7U) & 0xFFF8U);
  window_width = (uint16_t)(max_x - window_x);
  window_height = (uint16_t)(max_y - min_y);
  window_byte_width = (uint16_t)(window_width / 8U);

  if (!display->partial_mode_initialized)
  {
    status = configure_panel_mode(display, true);
    if (status != EPD_UC8179_OK)
    {
      goto failed;
    }
  }

  status = write_command(display, 0x91U);
  if (status != EPD_UC8179_OK)
  {
    goto failed;
  }
  status = write_partial_window(display, window_x, window_y, window_width, window_height);
  if (status != EPD_UC8179_OK)
  {
    goto failed;
  }
  status = write_command(display, 0x13U);
  if (status != EPD_UC8179_OK)
  {
    goto failed;
  }
  for (uint16_t screen_y = window_y;
       screen_y < (uint16_t)(window_y + window_height);
       screen_y++)
  {
    if (!render_page_row(display, row, screen_y))
    {
      status = EPD_UC8179_INVALID_TEXT;
      goto failed;
    }
    convert_row_to_panel_polarity(&row[window_x / 8U], window_byte_width, display->inverted);
    status = write_bytes(display, true, &row[window_x / 8U], window_byte_width);
    if (status != EPD_UC8179_OK)
    {
      goto failed;
    }
  }

  status = write_command(display, 0x92U);
  if (status != EPD_UC8179_OK)
  {
    goto failed;
  }
  status = write_partial_window(display, window_x, window_y, window_width, window_height);
  if (status != EPD_UC8179_OK)
  {
    goto failed;
  }
  status = write_command(display, 0x12U);
  if (status != EPD_UC8179_OK)
  {
    goto failed;
  }
  display->port.delay_ms(display->port.context, 1U);
  status = wait_until_ready(display);
  if (status != EPD_UC8179_OK)
  {
    goto failed;
  }

  display->frame_open = false;
  display->frame_item_count = 0U;
  display->frame_bitmap_count = 0U;
  return EPD_UC8179_OK;

failed:
  display->page_background_loaded = false;
  display->partial_mode_initialized = false;
  display->frame_open = false;
  display->frame_item_count = 0U;
  display->frame_bitmap_count = 0U;
  return status;
}
