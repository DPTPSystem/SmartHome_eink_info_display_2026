#include "statistics_graph.h"
#include "epd_uc8179_font_5x7.h"
#include <string.h>

#define PLOT_X           443U
#define COLUMN_STEP      11U
#define AXIS_X           438U
#define PLOT_RIGHT       782U
#define TEMP_TOP         42U
#define TEMP_BOTTOM      102U
#define HUM_TOP          128U
#define HUM_BOTTOM       192U
#define DATE_Y           210U

#define DETAIL_AXIS_X     36U
#define DETAIL_PLOT_X     48U
#define DETAIL_STEP       24U
#define DETAIL_RIGHT      789U
#define DETAIL_TEMP_TOP   76U
#define DETAIL_TEMP_BOTTOM 218U
#define DETAIL_HUM_TOP    250U
#define DETAIL_HUM_BOTTOM 388U

typedef struct
{
  uint8_t valid;
  uint16_t outdoor_temp_top, outdoor_temp_bottom;
  uint16_t indoor_temp_top, indoor_temp_bottom;
  uint16_t outdoor_hum_top, outdoor_hum_bottom;
  uint16_t indoor_hum_top, indoor_hum_bottom;
} GraphColumn;

typedef struct
{
  GraphColumn columns[STATISTICS_DAYS];
  char dates[7][6];
  char day_numbers[STATISTICS_DAYS][3];
  char temperature_labels[3][6];
  int minimum, maximum;
  bool demo;
} Graph;

static Graph graph;

static uint8_t month_length(uint8_t year, uint8_t month)
{
  static const uint8_t lengths[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  return (uint8_t)(lengths[month - 1U] +
                   ((month == 2U && (year % 4U) == 0U) ? 1U : 0U));
}

static bool previous_date(RTC_DateTypeDef *date)
{
  if (date->Date > 1U)
  {
    date->Date--;
    return true;
  }
  if (date->Month == 1U)
  {
    if (date->Year == 0U) return false;
    date->Year--;
    date->Month = 12U;
  }
  else date->Month--;
  date->Date = month_length(date->Year, date->Month);
  return true;
}

static void two_digits(char *text, uint8_t value)
{
  text[0] = (char)('0' + value / 10U);
  text[1] = (char)('0' + value % 10U);
}

static void format_number(char *text, int value)
{
  uint8_t pos = 0U;
  if (value < 0)
  {
    text[pos++] = '-';
    value = -value;
  }
  if (value >= 100) text[pos++] = (char)('0' + (value / 100) % 10);
  if (value >= 10) text[pos++] = (char)('0' + (value / 10) % 10);
  text[pos++] = (char)('0' + value % 10);
  text[pos] = '\0';
}

static uint16_t map_y(int value, int minimum, int maximum, uint16_t top, uint16_t bottom)
{
  return (uint16_t)(bottom - ((value - minimum) * (bottom - top) +
                              (maximum - minimum) / 2) / (maximum - minimum));
}

static void black_pixel(uint8_t *row, uint16_t x)
{
  row[x / 8U] |= (uint8_t)(0x80U >> (x % 8U));
}

static void text_row(uint8_t *row, uint16_t x, uint16_t start_y,
                     const char *text, uint16_t y)
{
  if ((y < start_y) || (y >= start_y + 7U)) return;
  while (*text != '\0')
  {
    uint8_t bits = EPD_UC8179_Font5x7_GetRow((uint8_t)*text++, (uint8_t)(y - start_y));
    for (uint8_t column = 0U; column < 5U; column++)
    {
      if ((bits & (uint8_t)(1U << (4U - column))) != 0U)
        black_pixel(row, (uint16_t)(x + column));
    }
    x += 6U;
  }
}

static void label_row(uint8_t *row, const char *text, uint16_t start_y, uint16_t y)
{
  uint16_t width = (uint16_t)(strlen(text) * 6U);
  text_row(row, (uint16_t)(AXIS_X - 4U - width), start_y, text, y);
}

static void draw_range(uint8_t *row, uint16_t x, uint16_t y,
                       uint16_t top, uint16_t bottom, bool dotted)
{
  if ((y < top) || (y > bottom)) return;
  if (!dotted || (y == top) || (y == bottom) || ((y & 1U) == 0U))
  {
    black_pixel(row, x);
    if (!dotted || (y == top) || (y == bottom)) black_pixel(row, (uint16_t)(x + 1U));
  }
}

static void render_graph_row(void *context, uint8_t *row, uint16_t y)
{
  const Graph *g = context;
  for (uint16_t x = STAT_GRAPH_X; x < STAT_GRAPH_X + STAT_GRAPH_WIDTH; x++)
    row[x / 8U] &= (uint8_t)~(0x80U >> (x % 8U));

  text_row(row, 408U, 12U, "31 NAP", y);
  text_row(row, 525U, 12U, "KULSO", y);
  text_row(row, 602U, 12U, "BELSO", y);
  if (g->demo) text_row(row, 751U, 12U, "TESZT", y);
  draw_range(row, 514U, y, 12U, 18U, false);
  draw_range(row, 591U, y, 12U, 18U, true);
  text_row(row, 443U, 27U, "HOMERSEKLET C", y);
  text_row(row, 443U, 113U, "PARATARTALOM %", y);
  label_row(row, g->temperature_labels[0], TEMP_TOP - 3U, y);
  label_row(row, g->temperature_labels[1], (TEMP_TOP + TEMP_BOTTOM) / 2U - 3U, y);
  label_row(row, g->temperature_labels[2], TEMP_BOTTOM - 3U, y);
  label_row(row, "100", HUM_TOP - 3U, y);
  label_row(row, "50", (HUM_TOP + HUM_BOTTOM) / 2U - 3U, y);
  label_row(row, "0", HUM_BOTTOM - 3U, y);

  if (((y >= TEMP_TOP) && (y <= TEMP_BOTTOM)) ||
      ((y >= HUM_TOP) && (y <= HUM_BOTTOM))) black_pixel(row, AXIS_X);
  if ((y == TEMP_TOP) || (y == (TEMP_TOP + TEMP_BOTTOM) / 2U) || (y == TEMP_BOTTOM) ||
      (y == HUM_TOP) || (y == (HUM_TOP + HUM_BOTTOM) / 2U) || (y == HUM_BOTTOM))
  {
    for (uint16_t x = AXIS_X; x <= PLOT_RIGHT; x += 4U) black_pixel(row, x);
  }
  for (uint8_t i = 0U; i < STATISTICS_DAYS; i++)
  {
    const GraphColumn *column = &g->columns[i];
    uint16_t x = (uint16_t)(PLOT_X + i * COLUMN_STEP);
    if ((column->valid & STATISTICS_OUTDOOR_VALID) != 0U)
    {
      draw_range(row, x, y, column->outdoor_temp_top, column->outdoor_temp_bottom, false);
      draw_range(row, x, y, column->outdoor_hum_top, column->outdoor_hum_bottom, false);
    }
    if ((column->valid & STATISTICS_INDOOR_VALID) != 0U)
    {
      draw_range(row, (uint16_t)(x + 5U), y, column->indoor_temp_top, column->indoor_temp_bottom, true);
      draw_range(row, (uint16_t)(x + 5U), y, column->indoor_hum_top, column->indoor_hum_bottom, true);
    }
    if ((i % 5U) == 0U)
    {
      uint16_t label_x = (uint16_t)(x - 6U);
      if (label_x + 30U > STAT_GRAPH_X + STAT_GRAPH_WIDTH)
        label_x = STAT_GRAPH_X + STAT_GRAPH_WIDTH - 30U;
      text_row(row, label_x, DATE_Y, g->dates[i / 5U], y);
    }
  }
}

static void detail_tick(uint8_t *row, uint16_t y, uint16_t tick_y, int value)
{
  char text[6];
  format_number(text, value);
  text_row(row, (uint16_t)(DETAIL_AXIS_X - 4U - strlen(text) * 6U),
           (uint16_t)(tick_y - 3U), text, y);
  if (y == tick_y)
    for (uint16_t x = DETAIL_AXIS_X; x <= DETAIL_RIGHT; x += 4U) black_pixel(row, x);
}

static void render_detail_row(void *context, uint8_t *row, uint16_t y)
{
  const Graph *g = context;
  int step = (g->maximum - g->minimum <= 20) ? 5 : 10;
  for (uint16_t x = STAT_GRAPH_DETAIL_X; x < STAT_GRAPH_DETAIL_X + STAT_GRAPH_DETAIL_WIDTH; x++)
    row[x / 8U] &= (uint8_t)~(0x80U >> (x % 8U));

  text_row(row, DETAIL_PLOT_X, 58U, "HOMERSEKLET C", y);
  text_row(row, DETAIL_PLOT_X, 232U, "PARATARTALOM %", y);
  if ((y >= DETAIL_TEMP_TOP && y <= DETAIL_TEMP_BOTTOM) ||
      (y >= DETAIL_HUM_TOP && y <= DETAIL_HUM_BOTTOM))
    black_pixel(row, DETAIL_AXIS_X);
  for (int value = g->minimum; value <= g->maximum; value += step)
    detail_tick(row, y, map_y(value, g->minimum, g->maximum,
                              DETAIL_TEMP_TOP, DETAIL_TEMP_BOTTOM), value);
  for (int value = 0; value <= 100; value += 25)
    detail_tick(row, y, map_y(value, 0, 100, DETAIL_HUM_TOP, DETAIL_HUM_BOTTOM), value);

  for (uint8_t i = 0U; i < STATISTICS_DAYS; i++)
  {
    const GraphColumn *column = &g->columns[i];
    uint16_t x = (uint16_t)(DETAIL_PLOT_X + i * DETAIL_STEP);
    if ((column->valid & STATISTICS_OUTDOOR_VALID) != 0U)
    {
      draw_range(row, x, y, column->outdoor_temp_top, column->outdoor_temp_bottom, false);
      draw_range(row, x, y, column->outdoor_hum_top, column->outdoor_hum_bottom, false);
    }
    if ((column->valid & STATISTICS_INDOOR_VALID) != 0U)
    {
      draw_range(row, (uint16_t)(x + 8U), y, column->indoor_temp_top, column->indoor_temp_bottom, true);
      draw_range(row, (uint16_t)(x + 8U), y, column->indoor_hum_top, column->indoor_hum_bottom, true);
    }
    text_row(row, x, 397U, g->day_numbers[i], y);
    if ((i % 5U) == 0U)
    {
      uint16_t label_x = (uint16_t)(x - 6U);
      if (label_x + 30U > STAT_GRAPH_DETAIL_X + STAT_GRAPH_DETAIL_WIDTH)
        label_x = STAT_GRAPH_DETAIL_X + STAT_GRAPH_DETAIL_WIDTH - 30U;
      text_row(row, label_x, 411U, g->dates[i / 5U], y);
    }
  }
}

static EPD_UC8179_Status queue_graph(EPD_UC8179 *display,
                                    const Statistics_Day *days,
                                    const RTC_DateTypeDef *last_date,
                                    bool demo, bool detail)
{
  const Statistics_Day *ordered[STATISTICS_DAYS] = {0};
  RTC_DateTypeDef date;
  uint16_t temp_top = detail ? DETAIL_TEMP_TOP : TEMP_TOP;
  uint16_t temp_bottom = detail ? DETAIL_TEMP_BOTTOM : TEMP_BOTTOM;
  uint16_t hum_top = detail ? DETAIL_HUM_TOP : HUM_TOP;
  uint16_t hum_bottom = detail ? DETAIL_HUM_BOTTOM : HUM_BOTTOM;
  int minimum = 0, maximum = 0;
  bool found = false, date_valid = true;

  if (display == NULL || last_date == NULL || last_date->Month < 1U ||
      last_date->Month > 12U || last_date->Year > 99U ||
      last_date->Date < 1U || last_date->Date > month_length(last_date->Year, last_date->Month))
    return EPD_UC8179_INVALID_ARGUMENT;
  if (!display->initialized) return EPD_UC8179_NOT_INITIALIZED;
  if (!display->frame_open) return EPD_UC8179_INVALID_STATE;
  if (display->row_renderer != NULL) return EPD_UC8179_QUEUE_FULL;
  memset(&graph, 0, sizeof(graph));
  graph.demo = demo;
  date = *last_date;
  for (int i = (int)STATISTICS_DAYS - 1; i >= 0; i--)
  {
    if (date_valid)
    {
      two_digits(graph.day_numbers[i], date.Date);
      graph.day_numbers[i][2] = '\0';
      if ((i % 5) == 0)
      {
        char *label = graph.dates[i / 5];
        two_digits(label, date.Month);
        label[2] = '/';
        two_digits(label + 3, date.Date);
        label[5] = '\0';
      }
      if (days != NULL)
      {
        for (uint8_t j = 0U; j < STATISTICS_DAYS; j++)
        {
          if (days[j].year == date.Year && days[j].month == date.Month &&
              days[j].day == date.Date)
          {
            ordered[i] = &days[j];
            break;
          }
        }
      }
      date_valid = previous_date(&date);
    }
  }

  for (uint8_t i = 0U; i < STATISTICS_DAYS; i++)
  {
    const Statistics_Day *d = ordered[i];
    if (d == NULL) continue;
    if ((d->valid & STATISTICS_OUTDOOR_VALID) != 0U)
    {
      if (d->outdoor_low < -40 || d->outdoor_high > 80 ||
          d->outdoor_low > d->outdoor_high || d->outdoor_humidity_high > 100U ||
          d->outdoor_humidity_low > d->outdoor_humidity_high)
        return EPD_UC8179_INVALID_NUMBER;
      if (!found || d->outdoor_low < minimum) minimum = d->outdoor_low;
      if (!found || d->outdoor_high > maximum) maximum = d->outdoor_high;
      found = true;
    }
    if ((d->valid & STATISTICS_INDOOR_VALID) != 0U)
    {
      if (d->indoor_low < -40 || d->indoor_high > 80 ||
          d->indoor_low > d->indoor_high || d->indoor_humidity_high > 100U ||
          d->indoor_humidity_low > d->indoor_humidity_high)
        return EPD_UC8179_INVALID_NUMBER;
      if (!found || d->indoor_low < minimum) minimum = d->indoor_low;
      if (!found || d->indoor_high > maximum) maximum = d->indoor_high;
      found = true;
    }
  }
  if (!found) { minimum = -10; maximum = 30; }
  if (minimum > 0) minimum = 0;
  if (maximum < 0) maximum = 0;
  minimum = (minimum < 0) ? ((minimum - 9) / 10) * 10 : (minimum / 10) * 10;
  maximum = (maximum > 0) ? ((maximum + 9) / 10) * 10 : (maximum / 10) * 10;
  if (maximum == minimum) maximum += 10;
  graph.minimum = minimum;
  graph.maximum = maximum;
  format_number(graph.temperature_labels[0], maximum);
  format_number(graph.temperature_labels[1], (minimum + maximum) / 2);
  format_number(graph.temperature_labels[2], minimum);

  for (uint8_t i = 0U; i < STATISTICS_DAYS; i++)
  {
    const Statistics_Day *d = ordered[i];
    GraphColumn *column = &graph.columns[i];
    if (d == NULL) continue;
    column->valid = d->valid;
    if ((d->valid & STATISTICS_OUTDOOR_VALID) != 0U)
    {
      column->outdoor_temp_top = map_y(d->outdoor_high, minimum, maximum, temp_top, temp_bottom);
      column->outdoor_temp_bottom = map_y(d->outdoor_low, minimum, maximum, temp_top, temp_bottom);
      column->outdoor_hum_top = map_y(d->outdoor_humidity_high, 0, 100, hum_top, hum_bottom);
      column->outdoor_hum_bottom = map_y(d->outdoor_humidity_low, 0, 100, hum_top, hum_bottom);
    }
    if ((d->valid & STATISTICS_INDOOR_VALID) != 0U)
    {
      column->indoor_temp_top = map_y(d->indoor_high, minimum, maximum, temp_top, temp_bottom);
      column->indoor_temp_bottom = map_y(d->indoor_low, minimum, maximum, temp_top, temp_bottom);
      column->indoor_hum_top = map_y(d->indoor_humidity_high, 0, 100, hum_top, hum_bottom);
      column->indoor_hum_bottom = map_y(d->indoor_humidity_low, 0, 100, hum_top, hum_bottom);
    }
  }
  if (detail)
    return EPD_UC8179_DrawRows(display, STAT_GRAPH_DETAIL_X, STAT_GRAPH_DETAIL_Y,
                               STAT_GRAPH_DETAIL_WIDTH, STAT_GRAPH_DETAIL_HEIGHT,
                               render_detail_row, &graph);
  return EPD_UC8179_DrawRows(display, STAT_GRAPH_X, STAT_GRAPH_Y,
                              STAT_GRAPH_WIDTH, STAT_GRAPH_HEIGHT,
                              render_graph_row, &graph);
}

EPD_UC8179_Status StatisticsGraph_Queue(EPD_UC8179 *display,
                                        const Statistics_Day *days,
                                        const RTC_DateTypeDef *last_date, bool demo)
{
  return queue_graph(display, days, last_date, demo, false);
}

EPD_UC8179_Status StatisticsGraph_QueueDetail(EPD_UC8179 *display,
                                              const Statistics_Day *days,
                                              const RTC_DateTypeDef *last_date, bool demo)
{
  return queue_graph(display, days, last_date, demo, true);
}
