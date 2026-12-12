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
  uint8_t hx_mask;
  uint16_t outdoor_temp_top, outdoor_temp_bottom;
  uint16_t indoor_temp_top, indoor_temp_bottom;
  uint16_t outdoor_hum_top, outdoor_hum_bottom;
  uint16_t indoor_hum_top, indoor_hum_bottom;
  uint16_t hx_y[STATISTICS_HX_CHANNELS];
} GraphColumn;

typedef struct
{
  GraphColumn columns[STATISTICS_DAYS];
  char dates[7][6];
  char day_numbers[STATISTICS_DAYS][3];
  char temperature_labels[3][6];
  int minimum, maximum;
  uint16_t temp_top, temp_bottom;
  bool demo, draw_out, draw_in, draw_hx, show_hum, detail_legend;
  const char *out_label;
} Graph;

static Graph graph;
static const Statistics_Day *ordered_days[STATISTICS_DAYS];
static const Statistics_Day *ordered_out[STATISTICS_DAYS];
static StatisticsHxDay demo_hx[STATISTICS_DAYS];

static const uint8_t hx_shapes[STATISTICS_HX_CHANNELS][5] =
{
  {0x1F, 0x1F, 0x1F, 0x1F, 0x1F},
  {0x1F, 0x11, 0x11, 0x11, 0x1F},
  {0x04, 0x04, 0x1F, 0x04, 0x04},
  {0x11, 0x0A, 0x04, 0x0A, 0x11}
};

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

static void marker_row(uint8_t *row, uint16_t cx, uint16_t cy, uint8_t shape, uint16_t y)
{
  if ((y + 2U < cy) || (y > cy + 2U)) return;
  uint8_t bits = hx_shapes[shape][y + 2U - cy];
  for (uint8_t column = 0U; column < 5U; column++)
    if ((bits & (uint8_t)(1U << (4U - column))) != 0U)
      black_pixel(row, (uint16_t)(cx - 2U + column));
}

static void legend_row(uint8_t *row, const Graph *g, uint16_t y, uint16_t base_y,
                       uint16_t out_x, uint16_t in_x, uint16_t hx_x, uint16_t hx_step)
{
  if (g->draw_out)
  {
    text_row(row, out_x, base_y, g->out_label, y);
    draw_range(row, (uint16_t)(out_x - 11U), y, base_y, (uint16_t)(base_y + 6U), false);
  }
  if (g->draw_in)
  {
    text_row(row, in_x, base_y, "BELSO", y);
    draw_range(row, (uint16_t)(in_x - 11U), y, base_y, (uint16_t)(base_y + 6U), true);
  }
  if (g->draw_hx)
  {
    for (uint8_t i = 0U; i < STATISTICS_HX_CHANNELS; i++)
    {
      char digit[2] = {(char)('1' + i), '\0'};
      uint16_t x = (uint16_t)(hx_x + i * hx_step);
      marker_row(row, (uint16_t)(x + 2U), (uint16_t)(base_y + 3U), i, y);
      text_row(row, (uint16_t)(x + 8U), base_y, digit, y);
    }
  }
}

static void column_row(uint8_t *row, const Graph *g, const GraphColumn *column,
                       uint16_t x, uint16_t indoor_offset, uint16_t y)
{
  if (g->draw_out && (column->valid & STATISTICS_OUTDOOR_VALID) != 0U)
  {
    draw_range(row, x, y, column->outdoor_temp_top, column->outdoor_temp_bottom, false);
    if (g->show_hum)
      draw_range(row, x, y, column->outdoor_hum_top, column->outdoor_hum_bottom, false);
  }
  if (g->draw_in && (column->valid & STATISTICS_INDOOR_VALID) != 0U)
  {
    draw_range(row, (uint16_t)(x + indoor_offset), y,
               column->indoor_temp_top, column->indoor_temp_bottom, true);
    if (g->show_hum)
      draw_range(row, (uint16_t)(x + indoor_offset), y,
                 column->indoor_hum_top, column->indoor_hum_bottom, true);
  }
  if (g->draw_hx)
  {
    for (uint8_t i = 0U; i < STATISTICS_HX_CHANNELS; i++)
      if ((column->hx_mask & (1U << i)) != 0U)
        marker_row(row, (uint16_t)(x + 2U + (indoor_offset > 5U ? 3U : 0U)),
                   column->hx_y[i], i, y);
  }
}

static void render_graph_row(void *context, uint8_t *row, uint16_t y)
{
  const Graph *g = context;
  uint16_t temp_mid = (uint16_t)((g->temp_top + g->temp_bottom) / 2U);
  for (uint16_t x = STAT_GRAPH_X; x < STAT_GRAPH_X + STAT_GRAPH_WIDTH; x++)
    row[x / 8U] &= (uint8_t)~(0x80U >> (x % 8U));

  text_row(row, 408U, 12U, "31 NAP", y);
  legend_row(row, g, y, 12U, 525U, 602U, 450U, 24U);
  if (g->demo) text_row(row, 751U, 12U, "TESZT", y);
  text_row(row, 443U, 27U, "HOMERSEKLET C", y);
  label_row(row, g->temperature_labels[0], g->temp_top - 3U, y);
  label_row(row, g->temperature_labels[1], temp_mid - 3U, y);
  label_row(row, g->temperature_labels[2], g->temp_bottom - 3U, y);
  if (g->show_hum)
  {
    text_row(row, 443U, 113U, "PARATARTALOM %", y);
    label_row(row, "100", HUM_TOP - 3U, y);
    label_row(row, "50", (HUM_TOP + HUM_BOTTOM) / 2U - 3U, y);
    label_row(row, "0", HUM_BOTTOM - 3U, y);
  }

  if (((y >= g->temp_top) && (y <= g->temp_bottom)) ||
      (g->show_hum && (y >= HUM_TOP) && (y <= HUM_BOTTOM))) black_pixel(row, AXIS_X);
  if ((y == g->temp_top) || (y == temp_mid) || (y == g->temp_bottom) ||
      (g->show_hum && ((y == HUM_TOP) || (y == (HUM_TOP + HUM_BOTTOM) / 2U) || (y == HUM_BOTTOM))))
  {
    for (uint16_t x = AXIS_X; x <= PLOT_RIGHT; x += 4U) black_pixel(row, x);
  }
  for (uint8_t i = 0U; i < STATISTICS_DAYS; i++)
  {
    const GraphColumn *column = &g->columns[i];
    uint16_t x = (uint16_t)(PLOT_X + i * COLUMN_STEP);
    column_row(row, g, column, x, 5U, y);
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
  if (g->detail_legend) legend_row(row, g, y, 58U, 330U, 450U, 560U, 30U);
  if (g->show_hum) text_row(row, DETAIL_PLOT_X, 232U, "PARATARTALOM %", y);
  if ((y >= g->temp_top && y <= g->temp_bottom) ||
      (g->show_hum && y >= DETAIL_HUM_TOP && y <= DETAIL_HUM_BOTTOM))
    black_pixel(row, DETAIL_AXIS_X);
  for (int value = g->minimum; value <= g->maximum; value += step)
    detail_tick(row, y, map_y(value, g->minimum, g->maximum,
                              g->temp_top, g->temp_bottom), value);
  if (g->show_hum)
    for (int value = 0; value <= 100; value += 25)
      detail_tick(row, y, map_y(value, 0, 100, DETAIL_HUM_TOP, DETAIL_HUM_BOTTOM), value);

  for (uint8_t i = 0U; i < STATISTICS_DAYS; i++)
  {
    const GraphColumn *column = &g->columns[i];
    uint16_t x = (uint16_t)(DETAIL_PLOT_X + i * DETAIL_STEP);
    column_row(row, g, column, x, 8U, y);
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

static const Statistics_Day *find_day(const Statistics_Day *days, const RTC_DateTypeDef *date)
{
  if (days == NULL) return NULL;
  for (uint8_t j = 0U; j < STATISTICS_DAYS; j++)
    if (days[j].year == date->Year && days[j].month == date->Month &&
        days[j].day == date->Date) return &days[j];
  return NULL;
}

static const StatisticsHxDay *find_hx(const StatisticsHxDay *hx, const RTC_DateTypeDef *date)
{
  if (hx == NULL) return NULL;
  for (uint8_t j = 0U; j < STATISTICS_DAYS; j++)
    if ((hx[j].mask & STATISTICS_HX_KNOWN) != 0U && hx[j].year == date->Year &&
        hx[j].month == date->Month && hx[j].day == date->Date) return &hx[j];
  return NULL;
}

static int hx_degrees(int16_t tenths)
{
  return (tenths >= 0) ? (tenths + 5) / 10 : -((-tenths + 5) / 10);
}

static bool hx_channel_valid(const StatisticsHxDay *d, uint8_t channel)
{
  return (d->mask & (1U << channel)) != 0U && d->average[channel] >= -550 &&
         d->average[channel] <= 1250;
}

static void fill_demo_hx(const Statistics_Day *days)
{
  for (uint8_t i = 0U; i < STATISTICS_DAYS; i++)
  {
    demo_hx[i].year = days[i].year;
    demo_hx[i].month = days[i].month;
    demo_hx[i].day = days[i].day;
    demo_hx[i].mask = (uint8_t)(STATISTICS_HX_KNOWN | 0x0FU);
    demo_hx[i].average[0] = (int16_t)(400 + (i * 53U) % 150U);
    demo_hx[i].average[1] = (int16_t)(520 + (i * 41U) % 160U);
    demo_hx[i].average[2] = (int16_t)(330 + (i * 29U) % 100U);
    demo_hx[i].average[3] = (int16_t)(450 + (i * 47U) % 130U);
  }
}

static EPD_UC8179_Status queue_graph(EPD_UC8179 *display, StatisticsView view,
                                    const Statistics_Day *days,
                                    const Statistics_Day *machine,
                                    const StatisticsHxDay *hx,
                                    const RTC_DateTypeDef *last_date,
                                    bool demo, bool detail)
{
  RTC_DateTypeDef date;
  uint16_t temp_top = detail ? DETAIL_TEMP_TOP : TEMP_TOP;
  uint16_t temp_bottom = detail ? DETAIL_TEMP_BOTTOM : TEMP_BOTTOM;
  uint16_t hum_top = detail ? DETAIL_HUM_TOP : HUM_TOP;
  uint16_t hum_bottom = detail ? DETAIL_HUM_BOTTOM : HUM_BOTTOM;
  int minimum = 0, maximum = 0;
  bool found = false, date_valid = true;

  if (display == NULL || last_date == NULL || last_date->Month < 1U ||
      last_date->Month > 12U || last_date->Year > 99U ||
      last_date->Date < 1U || last_date->Date > month_length(last_date->Year, last_date->Month) ||
      (unsigned)view >= (unsigned)STAT_VIEW_COUNT)
    return EPD_UC8179_INVALID_ARGUMENT;
  if (!display->initialized) return EPD_UC8179_NOT_INITIALIZED;
  if (!display->frame_open) return EPD_UC8179_INVALID_STATE;
  if (display->row_renderer != NULL) return EPD_UC8179_QUEUE_FULL;
  memset(&graph, 0, sizeof(graph));
  memset(ordered_days, 0, sizeof(ordered_days));
  memset(ordered_out, 0, sizeof(ordered_out));
  graph.demo = demo;
  graph.draw_out = (view == STAT_VIEW_OUTDOOR || view == STAT_VIEW_MACHINE);
  graph.draw_in = (view != STAT_VIEW_EXCHANGER);
  graph.draw_hx = (view == STAT_VIEW_EXCHANGER || view == STAT_VIEW_COMBINED);
  graph.show_hum = (view != STAT_VIEW_EXCHANGER);
  graph.detail_legend = (view != STAT_VIEW_OUTDOOR);
  graph.out_label = (view == STAT_VIEW_MACHINE) ? "GEPHAZ" : "KULSO";
  if (view == STAT_VIEW_MACHINE && demo) machine = days;
  if (demo && graph.draw_hx && days != NULL)
  {
    fill_demo_hx(days);
    hx = demo_hx;
  }
  if (!graph.show_hum) temp_bottom = hum_bottom;
  graph.temp_top = temp_top;
  graph.temp_bottom = temp_bottom;
  date = *last_date;
  for (int i = (int)STATISTICS_DAYS - 1; i >= 0; i--)
  {
    if (date_valid)
    {
      const StatisticsHxDay *h;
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
      ordered_days[i] = find_day(days, &date);
      ordered_out[i] = (view == STAT_VIEW_MACHINE) ? find_day(machine, &date) : ordered_days[i];
      h = graph.draw_hx ? find_hx(hx, &date) : NULL;
      if (h != NULL)
      {
        for (uint8_t c = 0U; c < STATISTICS_HX_CHANNELS; c++)
        {
          if (!hx_channel_valid(h, c)) continue;
          int value = hx_degrees(h->average[c]);
          graph.columns[i].hx_mask |= (uint8_t)(1U << c);
          graph.columns[i].hx_y[c] = (uint16_t)(value + 1000);
          if (!found || value < minimum) minimum = value;
          if (!found || value > maximum) maximum = value;
          found = true;
        }
      }
      date_valid = previous_date(&date);
    }
  }

  for (uint8_t i = 0U; i < STATISTICS_DAYS; i++)
  {
    const Statistics_Day *d = ordered_days[i];
    const Statistics_Day *o = ordered_out[i];
    if (graph.draw_out && o != NULL && (o->valid & STATISTICS_OUTDOOR_VALID) != 0U)
    {
      if (o->outdoor_low < -40 || o->outdoor_high > 80 ||
          o->outdoor_low > o->outdoor_high || o->outdoor_humidity_high > 100U ||
          o->outdoor_humidity_low > o->outdoor_humidity_high)
        return EPD_UC8179_INVALID_NUMBER;
      if (!found || o->outdoor_low < minimum) minimum = o->outdoor_low;
      if (!found || o->outdoor_high > maximum) maximum = o->outdoor_high;
      found = true;
    }
    if (graph.draw_in && d != NULL && (d->valid & STATISTICS_INDOOR_VALID) != 0U)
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
    const Statistics_Day *d = ordered_days[i];
    const Statistics_Day *o = ordered_out[i];
    GraphColumn *column = &graph.columns[i];
    if (graph.draw_out && o != NULL && (o->valid & STATISTICS_OUTDOOR_VALID) != 0U)
    {
      column->valid |= STATISTICS_OUTDOOR_VALID;
      column->outdoor_temp_top = map_y(o->outdoor_high, minimum, maximum, temp_top, temp_bottom);
      column->outdoor_temp_bottom = map_y(o->outdoor_low, minimum, maximum, temp_top, temp_bottom);
      column->outdoor_hum_top = map_y(o->outdoor_humidity_high, 0, 100, hum_top, hum_bottom);
      column->outdoor_hum_bottom = map_y(o->outdoor_humidity_low, 0, 100, hum_top, hum_bottom);
    }
    if (graph.draw_in && d != NULL && (d->valid & STATISTICS_INDOOR_VALID) != 0U)
    {
      column->valid |= STATISTICS_INDOOR_VALID;
      column->indoor_temp_top = map_y(d->indoor_high, minimum, maximum, temp_top, temp_bottom);
      column->indoor_temp_bottom = map_y(d->indoor_low, minimum, maximum, temp_top, temp_bottom);
      column->indoor_hum_top = map_y(d->indoor_humidity_high, 0, 100, hum_top, hum_bottom);
      column->indoor_hum_bottom = map_y(d->indoor_humidity_low, 0, 100, hum_top, hum_bottom);
    }
    for (uint8_t c = 0U; c < STATISTICS_HX_CHANNELS; c++)
      if ((column->hx_mask & (1U << c)) != 0U)
        column->hx_y[c] = map_y((int)column->hx_y[c] - 1000, minimum, maximum,
                                temp_top, temp_bottom);
  }
  if (detail)
    return EPD_UC8179_DrawRows(display, STAT_GRAPH_DETAIL_X, STAT_GRAPH_DETAIL_Y,
                               STAT_GRAPH_DETAIL_WIDTH, STAT_GRAPH_DETAIL_HEIGHT,
                               render_detail_row, &graph);
  return EPD_UC8179_DrawRows(display, STAT_GRAPH_X, STAT_GRAPH_Y,
                              STAT_GRAPH_WIDTH, STAT_GRAPH_HEIGHT,
                              render_graph_row, &graph);
}

EPD_UC8179_Status StatisticsGraph_QueueView(EPD_UC8179 *display, StatisticsView view,
                                            const Statistics_Day *days,
                                            const Statistics_Day *machine,
                                            const StatisticsHxDay *hx,
                                            const RTC_DateTypeDef *last_date,
                                            bool demo, bool detail)
{
  return queue_graph(display, view, days, machine, hx, last_date, demo, detail);
}

EPD_UC8179_Status StatisticsGraph_Queue(EPD_UC8179 *display,
                                        const Statistics_Day *days,
                                        const RTC_DateTypeDef *last_date, bool demo)
{
  return queue_graph(display, STAT_VIEW_OUTDOOR, days, NULL, NULL, last_date, demo, false);
}

EPD_UC8179_Status StatisticsGraph_QueueDetail(EPD_UC8179 *display,
                                              const Statistics_Day *days,
                                              const RTC_DateTypeDef *last_date, bool demo)
{
  return queue_graph(display, STAT_VIEW_OUTDOOR, days, NULL, NULL, last_date, demo, true);
}
