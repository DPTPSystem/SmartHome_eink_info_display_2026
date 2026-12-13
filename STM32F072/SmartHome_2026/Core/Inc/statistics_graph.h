#ifndef STATISTICS_GRAPH_H
#define STATISTICS_GRAPH_H

#include "epd_uc8179.h"
#include "statistics.h"

/* A keret 5 pixeles belso margojan beluli rajzterulet. */
#define STAT_GRAPH_X      404U
#define STAT_GRAPH_Y      11U
#define STAT_GRAPH_WIDTH  385U
#define STAT_GRAPH_HEIGHT 218U

/* Reszletes lap: az ora es a visszagomb savja szabadon marad. */
#define STAT_GRAPH_DETAIL_X      5U
#define STAT_GRAPH_DETAIL_Y      52U
#define STAT_GRAPH_DETAIL_WIDTH  790U
#define STAT_GRAPH_DETAIL_HEIGHT 372U

typedef enum
{
  STAT_VIEW_OUTDOOR = 0,
  STAT_VIEW_MACHINE,
  STAT_VIEW_EXCHANGER,
  STAT_VIEW_COMBINED,
  STAT_VIEW_COUNT
} StatisticsView;

/* A days tomb a beltéri/kulso, a machine a gephaz napi adatai (outdoor_*
 * mezok), a hx a kulteri hocserelo atlagai. Demo modban a hx es a machine
 * adatot a modul maga allitja elo. */
EPD_UC8179_Status StatisticsGraph_QueueView(EPD_UC8179 *display,
                                            StatisticsView view,
                                            const Statistics_Day *days,
                                            const Statistics_Day *machine,
                                            const StatisticsHxDay *hx,
                                            const RTC_DateTypeDef *last_date,
                                            bool demo, bool detail);

EPD_UC8179_Status StatisticsGraph_Queue(EPD_UC8179 *display,
                                        const Statistics_Day *days,
                                        const RTC_DateTypeDef *last_date,
                                        bool demo);
EPD_UC8179_Status StatisticsGraph_QueueDetail(EPD_UC8179 *display,
                                              const Statistics_Day *days,
                                              const RTC_DateTypeDef *last_date,
                                              bool demo);

#endif
