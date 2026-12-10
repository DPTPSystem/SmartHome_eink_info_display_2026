#ifndef STATISTICS_DEMO_H
#define STATISTICS_DEMO_H

#include "statistics.h"

/* Csak megjelenitesi minta: nem kerul a belso Flash adatlapjaira. */
#define DEMO_DAY(month, day, oh, ol, ohh, ohl, ih, il, ihh, ihl) \
  {26U, month, day, STATISTICS_OUTDOOR_VALID | STATISTICS_INDOOR_VALID, \
   oh, ol, ohh, ohl, ih, il, ihh, ihl}

static const Statistics_Day statistics_demo[STATISTICS_DAYS] =
{
  DEMO_DAY(11,10,  8,  1, 86, 62, 23, 20, 54, 43),
  DEMO_DAY(11,11,  9,  2, 82, 59, 23, 20, 53, 42),
  DEMO_DAY(11,12,  7, -1, 90, 67, 22, 19, 55, 44),
  DEMO_DAY(11,13,  5, -3, 92, 70, 22, 19, 56, 45),
  DEMO_DAY(11,14,  4, -4, 94, 72, 22, 19, 57, 46),
  DEMO_DAY(11,15,  6, -2, 88, 65, 23, 20, 54, 43),
  DEMO_DAY(11,16, 10,  1, 83, 58, 23, 20, 52, 41),
  DEMO_DAY(11,17, 12,  4, 80, 55, 24, 21, 51, 40),
  DEMO_DAY(11,18, 11,  3, 84, 60, 23, 20, 53, 42),
  DEMO_DAY(11,19,  8,  0, 89, 64, 23, 20, 55, 44),
  DEMO_DAY(11,20,  5, -2, 91, 69, 22, 19, 56, 45),
  DEMO_DAY(11,21,  3, -5, 95, 73, 22, 19, 58, 47),
  DEMO_DAY(11,22,  2, -6, 96, 76, 22, 19, 59, 48),
  DEMO_DAY(11,23,  4, -4, 93, 70, 23, 20, 57, 45),
  DEMO_DAY(11,24,  7, -1, 87, 63, 23, 20, 55, 43),
  DEMO_DAY(11,25,  9,  2, 82, 58, 23, 20, 53, 42),
  DEMO_DAY(11,26, 11,  3, 79, 54, 24, 21, 52, 40),
  DEMO_DAY(11,27,  8,  1, 85, 61, 23, 20, 54, 42),
  DEMO_DAY(11,28,  6, -2, 90, 66, 23, 20, 55, 44),
  DEMO_DAY(11,29,  3, -5, 94, 72, 22, 19, 57, 46),
  DEMO_DAY(11,30,  1, -7, 96, 78, 22, 19, 59, 48),
  DEMO_DAY(12, 1,  2, -6, 95, 75, 22, 19, 58, 47),
  DEMO_DAY(12, 2,  4, -4, 91, 69, 23, 20, 56, 45),
  DEMO_DAY(12, 3,  7, -1, 87, 63, 23, 20, 54, 43),
  DEMO_DAY(12, 4, 10,  2, 81, 57, 23, 20, 52, 41),
  DEMO_DAY(12, 5, 12,  4, 78, 53, 24, 21, 50, 39),
  DEMO_DAY(12, 6,  9,  1, 84, 60, 23, 20, 53, 42),
  DEMO_DAY(12, 7,  6, -2, 89, 66, 23, 20, 55, 44),
  DEMO_DAY(12, 8,  4, -4, 93, 71, 22, 19, 57, 46),
  DEMO_DAY(12, 9,  5, -3, 90, 67, 23, 20, 56, 44),
  DEMO_DAY(12,10,  7, -1, 85, 61, 23, 20, 54, 43)
};

#undef DEMO_DAY
#endif
