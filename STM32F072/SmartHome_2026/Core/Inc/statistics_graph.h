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

EPD_UC8179_Status StatisticsGraph_Queue(EPD_UC8179 *display,
                                        const Statistics_Day *days,
                                        const RTC_DateTypeDef *last_date,
                                        bool demo);
EPD_UC8179_Status StatisticsGraph_QueueDetail(EPD_UC8179 *display,
                                              const Statistics_Day *days,
                                              const RTC_DateTypeDef *last_date,
                                              bool demo);

#endif
