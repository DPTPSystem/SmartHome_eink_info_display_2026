#ifndef HEATING_OPTIMIZER_H
#define HEATING_OPTIMIZER_H

/*
 * Adaptiv futesoptimalizalo (csak javaslat, a hoszivattyut nem vezerli).
 * Hardverfuggetlen, dinamikus memoria nelkul; minden homerseklet 0,1 C egysegben.
 * Bemenet: a gephaz DS18B20 1-4 (DS1 = hazi elomeno, DS2 = hoszivattyu elomeno,
 * DS3 = hazi visszatero, DS4 = hoszivattyu visszatero) es a belso AM2320.
 * A feldolgozas orankenti vedrekre epul; a javaslat naponta egyszer keszul.
 * Nem szamol teljesitmenyt, COP-t vagy hatasfokot.
 */

#include <stdint.h>
#include <stdbool.h>
#include <string.h>

/* ---- Kozponti beallitasok (0,1 C egysegben, ha nincs maskent jelezve) ---- */
#define HO_TEMP_INVALID         ((int16_t)0x7FFF)
#define HO_TARGET_DEFAULT       220     /* alap belteri cel */
#define HO_TARGET_MIN           180
#define HO_TARGET_MAX           260
#define HO_TARGET_STEP          5
#define HO_COMFORT_BAND         10      /* komfortsav: cel +/- 1,0 C */
#define HO_HYSTERESIS           5       /* hiszterezis a cel korul: 0,5 C */
#define HO_TREND_MIN            5       /* szignifikans valtozas: 0,5 C / nap */
#define HO_SUPPLY_MIN_C         25      /* javasolt elomeno tartomany, egesz C */
#define HO_SUPPLY_MAX_C         45
#define HO_SUPPLY_DEFAULT_C     35
#define HO_HEATING_MIN          240     /* DS2 ez alatt nem fut a futes */
#define HO_EVAL_HOUR            7       /* a napi kiertekeles ideje */
#define HO_LOG_HOURS            48      /* orankenti naplo hossza */
#define HO_LONG_WINDOW          24      /* hosszu trendablak (ora) */
#define HO_LONG_MIN_VALID       18
#define HO_SHORT_WINDOW         6       /* rovid trendablak (ora) */
#define HO_SHORT_MIN_VALID      4
#define HO_SETTLE_HOURS         36      /* szintvaltas utan ennyi ervenyes ora kell */
#define HO_STALE_MINUTES        120     /* ennyi ideig nincs adat = szenzorhiba */
#define HO_LEVEL_STEP           15      /* DS2 szintvaltas kuszobe: 1,5 C */
#define HO_LEVEL_CONFIRM_HOURS  6       /* ennyi ora tartos elteres = uj szint */
#define HO_CONF_HOURS_1         48      /* megbizhatosagi szintek (ervenyes ora) */
#define HO_CONF_HOURS_2         120
#define HO_CONF_HOURS_3         240
#define HO_FAIL_COLD_HOURS      12      /* tanult "nem eleg" szint kuszobe */
/* Defrost felismeres */
#define HO_DEFROST_DROP         50      /* DS2 esese az alapszinthez kepest: 5 C */
#define HO_DEFROST_REVERSE      20      /* DS2 < DS1 - 2 C: forditott hoaram */
#define HO_DEFROST_RECOVER_BAND 30      /* visszaterashez: DS2 > alap - 3 C */
#define HO_DEFROST_RECOVERY_MIN 30      /* stabil mukodes varakozasa (perc) */
#define HO_DEFROST_MAX_MIN      90      /* ennyi ido utan uj szintnek vesszuk */
/* Hocserelo elemzes */
#define HO_HX_HOT_MIN           (-5)    /* DS2-DS1 ez alatt rendellenes */
#define HO_HX_APPROACH_MAX      100     /* kozelites e felett rossz atadas: 10 C */
#define HO_HX_COLD_MIN          (-10)

#define HO_BINS                 (HO_SUPPLY_MAX_C - HO_SUPPLY_MIN_C + 1)

typedef enum
{
  HO_ST_INITIALIZING = 0,
  HO_ST_COLLECTING_DATA,
  HO_ST_LEARNING,
  HO_ST_NORMAL_OPERATION,
  HO_ST_DEFROST,
  HO_ST_TRANSITION,
  HO_ST_SENSOR_ERROR,
  HO_ST_DATA_INSUFFICIENT,
  HO_ST_RECOMMENDATION_READY,
  HO_ST_DISABLED
} HoState;

typedef enum
{
  HO_REASON_NONE = 0,
  HO_REASON_HOLD,
  HO_REASON_TOO_COLD,
  HO_REASON_TOO_WARM,
  HO_REASON_APPROACH_LOW,
  HO_REASON_APPROACH_HIGH,
  HO_REASON_HX_ABNORMAL,
  HO_REASON_DEFROST,
  HO_REASON_SENSOR,
  HO_REASON_NOT_HEATING,
  HO_REASON_INSUFFICIENT,
  HO_REASON_SETTLING,
  HO_REASON_LIMIT,
  HO_REASON_KNOWN_FAIL,
  HO_REASON_DISABLED,
  HO_REASON_COLLECTING,
  HO_REASON_CONSERVATIVE
} HoReason;

#define HO_HX_HOT_NEGATIVE   0x01U
#define HO_HX_HOT_HIGH       0x02U
#define HO_HX_PRIMARY_NEG    0x04U
#define HO_HX_SECONDARY_NEG  0x08U
#define HO_HX_COLD_NEGATIVE  0x10U
#define HO_HX_COLD_HIGH      0x20U

typedef struct
{
  uint8_t year, month, day, hour, minute;
} HoTime;

typedef struct
{
  bool ds_valid[4];
  int16_t ds[4];
  bool indoor_valid;
  int16_t indoor;
} HoSample;

typedef struct
{
  int16_t ds[4];
  int16_t indoor;
  uint8_t valid;
} HoHour;

typedef struct
{
  int32_t sum[4];
  uint8_t count[4];
  int32_t indoor_sum;
  uint8_t indoor_count;
  uint8_t normal;
  uint8_t excluded;
} HoBucket;

typedef struct
{
  uint16_t hours;
  uint16_t cold;
} HoBin;

typedef struct
{
  int16_t target;
  uint8_t enabled;
  uint8_t supply_setpoint_c;

  HoBucket bucket;
  bool clock_set;
  uint32_t cur_hour;
  uint32_t now_min;

  HoHour log[HO_LOG_HOURS];
  uint8_t log_count;
  uint8_t log_head;
  uint32_t log_last_hour;

  HoBin bins[HO_BINS];
  uint16_t total_valid_hours;
  uint16_t hours_at_level;
  int16_t level;
  int16_t pending_level;
  uint8_t pending_count;

  uint8_t defrost_state;
  bool baseline_valid;
  int16_t baseline;
  uint32_t defrost_since;

  bool have_sample;
  uint32_t last_sample_min;
  uint8_t last_quality;
  bool not_heating;
  HoSample last_sample;

  uint32_t last_eval_ymd;
  int8_t reco_c;
  uint8_t reason;
  uint8_t hx_flags;
  bool save_needed;
} HeatingOptimizer;

typedef struct
{
  uint8_t state;
  uint8_t data_quality;      /* 0 jo, 1 kizart (defrost), 2 hianyzo/ervenytelen */
  uint8_t confidence;        /* 0..3 */
  uint8_t reason;
  uint8_t hx_flags;
  bool recommendation_available;
  int16_t current_supply_c;  /* egesz C, 0 = ismeretlen */
  int16_t recommended_supply_c;
  int16_t indoor_temperature;
  int16_t indoor_target;
  int16_t indoor_error;
  int16_t primary_delta;
  int16_t secondary_delta;
  int16_t hot_side_approach;
  int16_t cold_side_approach;
  uint16_t valid_hours;
} HeatingOptimizerResult;

/* ---- Segedfuggvenyek ---- */

static inline int16_t ho_abs16(int16_t v) { return (int16_t)(v < 0 ? -v : v); }

static inline bool ho_time_valid(const HoTime *t)
{
  return t->year <= 99U && t->month >= 1U && t->month <= 12U && t->day >= 1U &&
         t->day <= 31U && t->hour < 24U && t->minute < 60U;
}

static inline uint32_t ho_abs_hour(const HoTime *t)
{
  static const uint16_t cumulative[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
  uint32_t days = (uint32_t)t->year * 365U + ((uint32_t)t->year + 3U) / 4U +
                  cumulative[t->month - 1U] + t->day - 1U;
  if (t->month > 2U && (t->year % 4U) == 0U) days++;
  return days * 24U + t->hour;
}

static inline uint32_t ho_ymd(const HoTime *t)
{
  return (uint32_t)t->year * 10000U + (uint32_t)t->month * 100U + t->day;
}

static inline int16_t ho_clamp_target(int16_t target)
{
  if (target < HO_TARGET_MIN) target = HO_TARGET_MIN;
  if (target > HO_TARGET_MAX) target = HO_TARGET_MAX;
  return (int16_t)(((target + HO_TARGET_STEP / 2) / HO_TARGET_STEP) * HO_TARGET_STEP);
}

static inline int16_t ho_round_c(int16_t tenths) { return (int16_t)((tenths + 5) / 10); }

static inline void ho_clear_learning(HeatingOptimizer *o)
{
  int16_t target = o->target;
  uint8_t enabled = o->enabled;
  uint8_t supply_setpoint_c = o->supply_setpoint_c;
  memset(o, 0, sizeof(*o));
  o->target = target;
  o->enabled = enabled;
  o->supply_setpoint_c = supply_setpoint_c;
  o->level = HO_TEMP_INVALID;
  o->save_needed = true;
}

static inline void ho_init(HeatingOptimizer *o)
{
  memset(o, 0, sizeof(*o));
  o->target = HO_TARGET_DEFAULT;
  o->enabled = 1U;
  o->supply_setpoint_c = HO_SUPPLY_DEFAULT_C;
  o->level = HO_TEMP_INVALID;
}

static inline void ho_set_supply_setpoint(HeatingOptimizer *o, int16_t setpoint_c)
{
  if (setpoint_c < HO_SUPPLY_MIN_C) setpoint_c = HO_SUPPLY_MIN_C;
  if (setpoint_c > HO_SUPPLY_MAX_C) setpoint_c = HO_SUPPLY_MAX_C;
  if (o->supply_setpoint_c == (uint8_t)setpoint_c) return;
  o->supply_setpoint_c = (uint8_t)setpoint_c;
  o->hours_at_level = 0U;
  o->reco_c = 0;
  o->reason = HO_REASON_SETTLING;
  o->save_needed = true;
}

static inline void ho_set_target(HeatingOptimizer *o, int16_t target)
{
  o->target = ho_clamp_target(target);
  o->reco_c = 0;
  o->save_needed = true;
}

static inline void ho_set_enabled(HeatingOptimizer *o, bool enabled)
{
  o->enabled = enabled ? 1U : 0U;
  if (!enabled) o->reco_c = 0;
  o->save_needed = true;
}

static inline uint8_t ho_confidence(const HeatingOptimizer *o)
{
  return o->total_valid_hours < HO_CONF_HOURS_1 ? 0U :
         o->total_valid_hours < HO_CONF_HOURS_2 ? 1U :
         o->total_valid_hours < HO_CONF_HOURS_3 ? 2U : 3U;
}

/* ---- Orankenti naplo ---- */

static inline void ho_log_push(HeatingOptimizer *o, const HoHour *entry)
{
  o->log[o->log_head] = *entry;
  o->log_head = (uint8_t)((o->log_head + 1U) % HO_LOG_HOURS);
  if (o->log_count < HO_LOG_HOURS) o->log_count++;
}

/* k = 0 a legujabb bejegyzes. */
static inline const HoHour *ho_log_get(const HeatingOptimizer *o, uint8_t k)
{
  return &o->log[(o->log_head + HO_LOG_HOURS - 1U - k) % HO_LOG_HOURS];
}

static inline void ho_log_gap(HeatingOptimizer *o, uint32_t first_hour, uint32_t last_hour)
{
  HoHour empty = {{HO_TEMP_INVALID, HO_TEMP_INVALID, HO_TEMP_INVALID, HO_TEMP_INVALID},
                  HO_TEMP_INVALID, 0U};
  if (last_hour < first_hour) return;
  if (last_hour - first_hour >= HO_LOG_HOURS) first_hour = last_hour - (HO_LOG_HOURS - 1U);
  for (uint32_t h = first_hour; h <= last_hour; ++h) ho_log_push(o, &empty);
  o->log_last_hour = last_hour;
}

/* ---- Tanulas: szintbecsles es szintenkenti statisztika ---- */

static inline void ho_learn_hour(HeatingOptimizer *o, const HoHour *e)
{
  int16_t lvl = ho_round_c(e->ds[1]);
  if (o->total_valid_hours < 0xFFFFU) o->total_valid_hours++;

  if (o->level == HO_TEMP_INVALID)
  {
    o->level = e->ds[1];
    o->hours_at_level = 0U;
    o->pending_count = 0U;
  }
  else if (ho_abs16((int16_t)(e->ds[1] - o->level)) >= HO_LEVEL_STEP)
  {
    if (o->pending_count != 0U &&
        ho_abs16((int16_t)(e->ds[1] - o->pending_level)) < HO_LEVEL_STEP)
    {
      o->pending_level = (int16_t)(((int32_t)o->pending_level * o->pending_count + e->ds[1]) /
                                   (o->pending_count + 1U));
      o->pending_count++;
    }
    else
    {
      o->pending_level = e->ds[1];
      o->pending_count = 1U;
    }
    if (o->pending_count >= HO_LEVEL_CONFIRM_HOURS)
    {
      o->level = o->pending_level;
      o->pending_count = 0U;
      o->hours_at_level = 0U;
      o->reco_c = 0;
      o->save_needed = true;
    }
  }
  else
  {
    o->pending_count = 0U;
    o->level = (int16_t)(o->level + (e->ds[1] - o->level) / 4);
    if (o->hours_at_level < 0xFFFFU) o->hours_at_level++;
  }

  if (lvl >= HO_SUPPLY_MIN_C && lvl <= HO_SUPPLY_MAX_C)
  {
    HoBin *bin = &o->bins[lvl - HO_SUPPLY_MIN_C];
    if (bin->hours < 0xFFFFU) bin->hours++;
    if (e->indoor < o->target - HO_COMFORT_BAND && bin->cold < 0xFFFFU) bin->cold++;
  }
}

static inline void ho_close_bucket(HeatingOptimizer *o)
{
  HoHour entry;
  const HoBucket *b = &o->bucket;
  for (uint8_t i = 0U; i < 4U; ++i)
    entry.ds[i] = b->count[i] != 0U ? (int16_t)(b->sum[i] / b->count[i]) : HO_TEMP_INVALID;
  entry.indoor = b->indoor_count != 0U ? (int16_t)(b->indoor_sum / b->indoor_count)
                                       : HO_TEMP_INVALID;
  /* Ervenyes ora: legalabb egy normal minta, a kizart mintak nem tobbek a normalnal. */
  entry.valid = (b->normal != 0U && b->normal >= b->excluded &&
                 entry.ds[0] != HO_TEMP_INVALID && entry.ds[1] != HO_TEMP_INVALID &&
                 entry.indoor != HO_TEMP_INVALID) ? 1U : 0U;
  ho_log_push(o, &entry);
  o->log_last_hour = o->cur_hour;
  if (entry.valid != 0U) ho_learn_hour(o, &entry);
  memset(&o->bucket, 0, sizeof(o->bucket));
}

/* ---- Trend- es hocserelo-elemzes ---- */

typedef struct
{
  uint8_t count;
  int16_t mean;
  int16_t drift_per_day;
} HoWindow;

/* Az utolso n ora ervenyes belso homersekletenek atlaga es egyenesillesztese. */
static inline bool ho_indoor_window(const HeatingOptimizer *o, uint8_t n, uint8_t min_valid,
                                    HoWindow *w)
{
  int32_t sx = 0, sy = 0, sxy = 0, sxx = 0;
  int32_t count = 0;
  if (n > o->log_count) n = o->log_count;
  for (uint8_t k = 0U; k < n; ++k)
  {
    const HoHour *e = ho_log_get(o, k);
    int32_t x = (int32_t)(n - 1U - k);
    if (e->valid == 0U) continue;
    sx += x;
    sy += e->indoor;
    sxy += x * e->indoor;
    sxx += x * x;
    count++;
  }
  w->count = (uint8_t)count;
  w->mean = 0;
  w->drift_per_day = 0;
  if (count < min_valid || count < 2) return false;
  w->mean = (int16_t)(sy / count);
  {
    int32_t den = count * sxx - sx * sx;
    int32_t num = count * sxy - sx * sy;
    if (den != 0) w->drift_per_day = (int16_t)(24 * num / den);
  }
  return true;
}

static inline uint8_t ho_hx_flags(int16_t ds1, int16_t ds2, int16_t ds3, int16_t ds4)
{
  uint8_t flags = 0U;
  int16_t hot = (int16_t)(ds2 - ds1);
  if (hot < HO_HX_HOT_MIN) flags |= HO_HX_HOT_NEGATIVE;
  if (hot > HO_HX_APPROACH_MAX) flags |= HO_HX_HOT_HIGH;
  if (ds3 != HO_TEMP_INVALID && ds4 != HO_TEMP_INVALID)
  {
    int16_t cold = (int16_t)(ds4 - ds3);
    if ((int16_t)(ds2 - ds4) < 0) flags |= HO_HX_PRIMARY_NEG;
    if ((int16_t)(ds1 - ds3) < 0) flags |= HO_HX_SECONDARY_NEG;
    if (cold < HO_HX_COLD_MIN) flags |= HO_HX_COLD_NEGATIVE;
    if (cold > HO_HX_APPROACH_MAX) flags |= HO_HX_COLD_HIGH;
  }
  return flags;
}

/* Az utolso n ervenyes ora csatornankenti atlaga a hocserelo-elemzeshez. */
static inline bool ho_hx_means(const HeatingOptimizer *o, uint8_t n, int16_t mean[4])
{
  int32_t sum[4] = {0, 0, 0, 0};
  uint8_t cnt[4] = {0, 0, 0, 0};
  uint8_t used = 0U;
  if (n > o->log_count) n = o->log_count;
  for (uint8_t k = 0U; k < n; ++k)
  {
    const HoHour *e = ho_log_get(o, k);
    if (e->valid == 0U) continue;
    used++;
    for (uint8_t i = 0U; i < 4U; ++i)
      if (e->ds[i] != HO_TEMP_INVALID) { sum[i] += e->ds[i]; cnt[i]++; }
  }
  for (uint8_t i = 0U; i < 4U; ++i)
    mean[i] = cnt[i] != 0U ? (int16_t)(sum[i] / cnt[i]) : HO_TEMP_INVALID;
  return used != 0U;
}

/* ---- Napi kiertekeles ---- */

static inline bool ho_bin_failing(const HeatingOptimizer *o, int16_t level_c)
{
  const HoBin *bin;
  if (level_c < HO_SUPPLY_MIN_C || level_c > HO_SUPPLY_MAX_C) return false;
  bin = &o->bins[level_c - HO_SUPPLY_MIN_C];
  return bin->cold >= HO_FAIL_COLD_HOURS && (uint32_t)bin->cold * 2U > bin->hours;
}

static inline bool ho_stale(const HeatingOptimizer *o)
{
  return !o->have_sample || (o->now_min - o->last_sample_min) > HO_STALE_MINUTES;
}

static inline void ho_evaluate(HeatingOptimizer *o, uint32_t ymd)
{
  HoWindow lng, shrt;
  int16_t means[4];
  int16_t lower, upper, error, projected;
  int16_t current_c, next_c;
  uint8_t conf = ho_confidence(o);
  int8_t direction = 0;
  uint8_t step = 1U;
  uint8_t reason;

  o->last_eval_ymd = ymd;
  o->save_needed = true;
  o->reco_c = 0;
  for (uint8_t i = 0U; i < HO_BINS; ++i)
    o->bins[i].cold = (uint16_t)(o->bins[i].cold - o->bins[i].cold / 8U);

  if (o->enabled == 0U) { o->reason = HO_REASON_DISABLED; return; }
  if (ho_stale(o)) { o->reason = HO_REASON_SENSOR; return; }
  if (o->defrost_state != 0U) { o->reason = HO_REASON_DEFROST; return; }
  if (conf == 0U || o->level == HO_TEMP_INVALID) { o->reason = HO_REASON_COLLECTING; return; }
  if (o->hours_at_level < HO_SETTLE_HOURS) { o->reason = HO_REASON_SETTLING; return; }
  if (!ho_indoor_window(o, HO_LONG_WINDOW, HO_LONG_MIN_VALID, &lng))
  {
    o->reason = HO_REASON_INSUFFICIENT;
    return;
  }
  if (!ho_indoor_window(o, HO_SHORT_WINDOW, HO_SHORT_MIN_VALID, &shrt)) shrt.mean = lng.mean;

  o->hx_flags = 0U;
  if (ho_hx_means(o, HO_SHORT_WINDOW, means) && means[0] != HO_TEMP_INVALID &&
      means[1] != HO_TEMP_INVALID)
  {
    o->hx_flags = ho_hx_flags(means[0], means[1], means[2], means[3]);
    if (o->hx_flags != 0U) { o->reason = HO_REASON_HX_ABNORMAL; return; }
  }

  lower = (int16_t)(o->target - HO_COMFORT_BAND);
  upper = (int16_t)(o->target + HO_COMFORT_BAND);
  error = (int16_t)(lng.mean - o->target);
  projected = (int16_t)(lng.mean + lng.drift_per_day);
  current_c = o->supply_setpoint_c;

  if (error < -HO_HYSTERESIS && lng.drift_per_day < HO_TREND_MIN &&
      shrt.mean < o->target - HO_HYSTERESIS)
  {
    direction = 1;
    reason = HO_REASON_TOO_COLD;
    if (conf == 3U && lng.mean < lower) step = 2U;
  }
  else if (error > HO_HYSTERESIS && lng.drift_per_day > -HO_TREND_MIN &&
           shrt.mean > o->target + HO_HYSTERESIS)
  {
    direction = -1;
    reason = HO_REASON_TOO_WARM;
    if (conf == 3U && lng.mean > upper) step = 2U;
    /* Keves adatnal csak a komfortsav feletti allapotnal csokkentunk. */
    if (conf == 1U && lng.mean <= upper) { o->reason = HO_REASON_CONSERVATIVE; return; }
  }
  else if (projected < lower && lng.drift_per_day < -HO_TREND_MIN)
  {
    direction = 1;
    reason = HO_REASON_APPROACH_LOW;
  }
  else if (projected > upper && lng.drift_per_day > HO_TREND_MIN)
  {
    direction = -1;
    reason = HO_REASON_APPROACH_HIGH;
    if (conf == 1U) { o->reason = HO_REASON_CONSERVATIVE; return; }
  }
  else
  {
    o->reason = HO_REASON_HOLD;
    return;
  }

  if (direction < 0)
  {
    /* A tanult szintek DS2-meresek, nem a hoszivattyu beallitasai. */
    while (step > 0U && ho_bin_failing(o, (int16_t)(ho_round_c(o->level) - step))) step--;
    if (step == 0U) { o->reason = HO_REASON_KNOWN_FAIL; return; }
  }
  next_c = (int16_t)(current_c + direction * (int16_t)step);
  if (next_c < HO_SUPPLY_MIN_C) next_c = HO_SUPPLY_MIN_C;
  if (next_c > HO_SUPPLY_MAX_C) next_c = HO_SUPPLY_MAX_C;
  if (next_c == current_c) { o->reason = HO_REASON_LIMIT; return; }
  o->reco_c = (int8_t)next_c;
  o->reason = reason;
}

/* ---- Idokezeles ---- */

static inline void ho_advance(HeatingOptimizer *o, const HoTime *t)
{
  uint32_t hour = ho_abs_hour(t);
  o->now_min = hour * 60U + t->minute;
  if (!o->clock_set)
  {
    o->clock_set = true;
    o->cur_hour = hour;
    if (o->log_count != 0U)
    {
      if (hour <= o->log_last_hour) { o->log_count = 0U; o->log_head = 0U; }
      else ho_log_gap(o, o->log_last_hour + 1U, hour - 1U);
    }
    return;
  }
  if (hour < o->cur_hour)
  {
    /* Az ora visszaallitva: a naplo idorendje ervenytelen. */
    memset(&o->bucket, 0, sizeof(o->bucket));
    o->log_count = 0U;
    o->log_head = 0U;
    o->cur_hour = hour;
    return;
  }
  if (hour > o->cur_hour)
  {
    ho_close_bucket(o);
    ho_log_gap(o, o->cur_hour + 1U, hour - 1U);
    o->cur_hour = hour;
    if (t->hour == HO_EVAL_HOUR && ho_ymd(t) != o->last_eval_ymd) ho_evaluate(o, ho_ymd(t));
  }
}

/* Defrost allapotgep: true, ha a minta normal mukodesbol szarmazik. */
static inline bool ho_defrost_update(HeatingOptimizer *o, bool ds1_valid, int16_t ds1, int16_t ds2)
{
  bool low = o->baseline_valid && (ds2 < o->baseline - HO_DEFROST_DROP);
  bool reversed = ds1_valid && (ds2 < ds1 - HO_DEFROST_REVERSE);
  bool recovered = o->baseline_valid && (ds2 >= o->baseline - HO_DEFROST_RECOVER_BAND) &&
                   (!ds1_valid || ds2 >= ds1);
  if (!o->baseline_valid)
  {
    o->baseline = ds2;
    o->baseline_valid = true;
  }
  switch (o->defrost_state)
  {
    case 0:
      if (low || reversed) { o->defrost_state = 1U; o->defrost_since = o->now_min; }
      else o->baseline = (int16_t)((o->baseline * 7 + ds2) / 8);
      break;
    case 1:
      if (recovered) { o->defrost_state = 2U; o->defrost_since = o->now_min; }
      else if (o->now_min - o->defrost_since > HO_DEFROST_MAX_MIN)
      {
        /* Hosszu elteres: nem defrost, hanem uj beallitas. */
        o->baseline = ds2;
        o->defrost_state = 2U;
        o->defrost_since = o->now_min;
      }
      break;
    default:
      if (low || reversed) { o->defrost_state = 1U; o->defrost_since = o->now_min; }
      else if (o->now_min - o->defrost_since >= HO_DEFROST_RECOVERY_MIN) o->defrost_state = 0U;
      break;
  }
  return o->defrost_state == 0U;
}

/* Minden beerkezo merescsomaghoz egyszer hivando. */
static inline void ho_add_sample(HeatingOptimizer *o, const HoTime *t, const HoSample *s)
{
  bool normal = false;
  if (!ho_time_valid(t)) return;
  ho_advance(o, t);
  o->last_sample = *s;
  o->last_sample_min = o->now_min;
  o->have_sample = true;
  o->not_heating = false;
  if (!s->ds_valid[1])
  {
    o->last_quality = 2U;
    o->bucket.excluded++;
    return;
  }
  if (s->ds[1] < HO_HEATING_MIN)
  {
    o->not_heating = true;
    o->last_quality = 2U;
    o->bucket.excluded++;
    return;
  }
  normal = ho_defrost_update(o, s->ds_valid[0], s->ds[0], s->ds[1]);
  if (!normal)
  {
    o->last_quality = 1U;
    if (o->bucket.excluded < 255U) o->bucket.excluded++;
    return;
  }
  o->last_quality = s->ds_valid[0] && s->indoor_valid ? 0U : 2U;
  if (o->bucket.normal < 255U) o->bucket.normal++;
  for (uint8_t i = 0U; i < 4U; ++i)
  {
    if (s->ds_valid[i] && o->bucket.count[i] < 255U)
    {
      o->bucket.sum[i] += s->ds[i];
      o->bucket.count[i]++;
    }
  }
  if (s->indoor_valid && o->bucket.indoor_count < 255U)
  {
    o->bucket.indoor_sum += s->indoor;
    o->bucket.indoor_count++;
  }
}

/* Percenkent hivhato: orahatar, napi kiertekeles, elavult adatok kezelese. */
static inline void ho_poll(HeatingOptimizer *o, const HoTime *t)
{
  if (!ho_time_valid(t)) return;
  ho_advance(o, t);
}

/* ---- Eredmeny ---- */

static inline void ho_result(const HeatingOptimizer *o, HeatingOptimizerResult *r)
{
  int16_t means[4];
  bool stale = ho_stale(o);
  uint8_t conf = ho_confidence(o);
  memset(r, 0, sizeof(*r));
  r->confidence = conf;
  r->valid_hours = o->total_valid_hours;
  r->indoor_target = o->target;
  r->hx_flags = o->hx_flags;
  r->data_quality = o->last_quality;
  r->current_supply_c = o->level == HO_TEMP_INVALID ? 0 : ho_round_c(o->level);
  r->reason = o->reason;
  if (o->last_sample.indoor_valid)
  {
    r->indoor_temperature = o->last_sample.indoor;
    r->indoor_error = (int16_t)(o->last_sample.indoor - o->target);
  }
  for (uint8_t i = 0U; i < 4U; ++i)
    means[i] = o->last_sample.ds_valid[i] ? o->last_sample.ds[i] : HO_TEMP_INVALID;
  if (means[1] != HO_TEMP_INVALID && means[3] != HO_TEMP_INVALID)
    r->primary_delta = (int16_t)(means[1] - means[3]);
  if (means[0] != HO_TEMP_INVALID && means[2] != HO_TEMP_INVALID)
    r->secondary_delta = (int16_t)(means[0] - means[2]);
  if (means[1] != HO_TEMP_INVALID && means[0] != HO_TEMP_INVALID)
    r->hot_side_approach = (int16_t)(means[1] - means[0]);
  if (means[3] != HO_TEMP_INVALID && means[2] != HO_TEMP_INVALID)
    r->cold_side_approach = (int16_t)(means[3] - means[2]);

  if (o->enabled == 0U)
  {
    r->state = HO_ST_DISABLED;
    r->reason = HO_REASON_DISABLED;
  }
  else if (!o->have_sample)
  {
    r->state = HO_ST_INITIALIZING;
    r->reason = HO_REASON_COLLECTING;
  }
  else if (stale)
  {
    r->state = HO_ST_SENSOR_ERROR;
    r->reason = HO_REASON_SENSOR;
    r->data_quality = 2U;
  }
  else if (o->defrost_state == 1U)
  {
    r->state = HO_ST_DEFROST;
    r->reason = HO_REASON_DEFROST;
  }
  else if (o->defrost_state == 2U)
  {
    r->state = HO_ST_TRANSITION;
    r->reason = HO_REASON_DEFROST;
  }
  else if (o->not_heating)
  {
    r->state = HO_ST_DATA_INSUFFICIENT;
    r->reason = HO_REASON_NOT_HEATING;
  }
  else if (o->reco_c != 0)
  {
    r->state = HO_ST_RECOMMENDATION_READY;
    r->recommendation_available = true;
    r->recommended_supply_c = o->reco_c;
  }
  else if (o->reason == HO_REASON_INSUFFICIENT)
    r->state = HO_ST_DATA_INSUFFICIENT;
  else if (conf == 0U)
    r->state = HO_ST_COLLECTING_DATA;
  else
    r->state = conf < 3U ? HO_ST_LEARNING : HO_ST_NORMAL_OPERATION;
}

static inline const char *ho_reason_text(uint8_t reason)
{
  switch (reason)
  {
    case HO_REASON_HOLD: return "MARAD, KOMFORTBAN";
    case HO_REASON_TOO_COLD: return "BELSO HIDEG, EMELES";
    case HO_REASON_TOO_WARM: return "BELSO MELEG, CSOKKENTES";
    case HO_REASON_APPROACH_LOW: return "KOMFORT ALSO HATARA, EMELES";
    case HO_REASON_APPROACH_HIGH: return "KOMFORT FELSO HATARA";
    case HO_REASON_HX_ABNORMAL: return "HOCSERELO RENDELLENES";
    case HO_REASON_DEFROST: return "LEOLVASZTAS, VARAKOZAS";
    case HO_REASON_SENSOR: return "NINCS FRISS ADAT";
    case HO_REASON_NOT_HEATING: return "NEM FUT";
    case HO_REASON_INSUFFICIENT: return "KEVES ADAT";
    case HO_REASON_SETTLING: return "BEALLAS UTAN VARAKOZAS";
    case HO_REASON_LIMIT: return "HATARERTEK, NINCS VALTOZ.";
    case HO_REASON_KNOWN_FAIL: return "KORABBAN NEM ELEGSEGES";
    case HO_REASON_DISABLED: return "KIKAPCSOLVA";
    case HO_REASON_COLLECTING: return "ADATGYUJTES";
    case HO_REASON_CONSERVATIVE: return "OVATOS, MEG TANUL";
    default: return "";
  }
}

/* ---- Tartos tarolas (verziozott, CRC-vel vedett blob) ---- */

#define HO_BLOB_MAGIC     0x484FU
#define HO_BLOB_VERSION   2U
#define HO_BLOB_HEADER    8U
#define HO_BLOB_ENTRY     11U
#define HO_BLOB_FIXED_V1  (2U + 1U + 2U + 2U + 2U + 2U + 1U + 4U + 1U + 1U + 1U + 4U + HO_BINS * 4U)
#define HO_BLOB_FIXED     (HO_BLOB_FIXED_V1 + 1U)
#define HO_BLOB_MAX       (((HO_BLOB_HEADER + HO_BLOB_FIXED + HO_LOG_HOURS * HO_BLOB_ENTRY) + 1U) & ~1U)

static inline uint16_t ho_crc16(const uint8_t *data, uint16_t length)
{
  uint16_t crc = 0xFFFFU;
  for (uint16_t i = 0U; i < length; ++i)
  {
    crc ^= (uint16_t)((uint16_t)data[i] << 8U);
    for (uint8_t bit = 0U; bit < 8U; ++bit)
      crc = (crc & 0x8000U) ? (uint16_t)((crc << 1U) ^ 0x1021U) : (uint16_t)(crc << 1U);
  }
  return crc;
}

static inline void ho_put16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8U); }
static inline void ho_put32(uint8_t *p, uint32_t v) { ho_put16(p, (uint16_t)v); ho_put16(p + 2, (uint16_t)(v >> 16U)); }
static inline uint16_t ho_get16(const uint8_t *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8U)); }
static inline uint32_t ho_get32(const uint8_t *p) { return ho_get16(p) | ((uint32_t)ho_get16(p + 2) << 16U); }

/* A blob az orankenti naplot idorendben (legregebbi elol) tarolja. Visszaadja a hosszat. */
static inline uint16_t ho_serialize(const HeatingOptimizer *o, uint8_t *blob)
{
  uint8_t *p = blob + HO_BLOB_HEADER;
  uint16_t length;
  memset(blob, 0xFF, HO_BLOB_MAX);
  ho_put16(p, (uint16_t)o->target); p += 2;
  *p++ = o->enabled;
  ho_put16(p, o->total_valid_hours); p += 2;
  ho_put16(p, o->hours_at_level); p += 2;
  ho_put16(p, (uint16_t)o->level); p += 2;
  ho_put16(p, (uint16_t)o->pending_level); p += 2;
  *p++ = o->pending_count;
  ho_put32(p, o->last_eval_ymd); p += 4;
  *p++ = (uint8_t)o->reco_c;
  *p++ = o->reason;
  *p++ = o->log_count;
  ho_put32(p, o->log_last_hour); p += 4;
  *p++ = o->supply_setpoint_c;
  for (uint8_t i = 0U; i < HO_BINS; ++i)
  {
    ho_put16(p, o->bins[i].hours); p += 2;
    ho_put16(p, o->bins[i].cold); p += 2;
  }
  for (uint8_t k = o->log_count; k > 0U; --k)
  {
    const HoHour *e = ho_log_get(o, (uint8_t)(k - 1U));
    for (uint8_t i = 0U; i < 4U; ++i) { ho_put16(p, (uint16_t)e->ds[i]); p += 2; }
    ho_put16(p, (uint16_t)e->indoor); p += 2;
    *p++ = e->valid;
  }
  length = (uint16_t)(p - blob);
  length = (uint16_t)((length + 1U) & ~1U);
  ho_put16(blob, HO_BLOB_MAGIC);
  blob[2] = (uint8_t)HO_BLOB_VERSION;
  blob[3] = 0U;
  ho_put16(blob + 4, (uint16_t)(length - HO_BLOB_HEADER));
  ho_put16(blob + 6, ho_crc16(blob + HO_BLOB_HEADER, (uint16_t)(length - HO_BLOB_HEADER)));
  return length;
}

static inline bool ho_valid_level(int16_t level)
{
  return level == HO_TEMP_INVALID || (level >= 0 && level <= 900);
}

/* Hibas vagy ismeretlen verzioju blobnal az alapertekek maradnak, es false jon vissza. */
static inline bool ho_deserialize(HeatingOptimizer *o, const uint8_t *blob, uint16_t available)
{
  const uint8_t *p;
  uint16_t payload;
  uint16_t fixed;
  uint8_t count;
  uint8_t version;
  if (available < HO_BLOB_HEADER + HO_BLOB_FIXED_V1 || ho_get16(blob) != HO_BLOB_MAGIC ||
      (blob[2] != 1U && blob[2] != HO_BLOB_VERSION))
  {
    ho_init(o);
    return false;
  }
  version = blob[2];
  fixed = version == 1U ? HO_BLOB_FIXED_V1 : HO_BLOB_FIXED;
  payload = ho_get16(blob + 4);
  if (payload < fixed || (uint32_t)payload + HO_BLOB_HEADER > available ||
      (uint32_t)payload + HO_BLOB_HEADER > HO_BLOB_MAX ||
      ho_crc16(blob + HO_BLOB_HEADER, payload) != ho_get16(blob + 6))
  {
    ho_init(o);
    return false;
  }
  ho_init(o);
  p = blob + HO_BLOB_HEADER;
  o->target = (int16_t)ho_get16(p); p += 2;
  o->enabled = *p++;
  o->total_valid_hours = ho_get16(p); p += 2;
  o->hours_at_level = ho_get16(p); p += 2;
  o->level = (int16_t)ho_get16(p); p += 2;
  o->pending_level = (int16_t)ho_get16(p); p += 2;
  o->pending_count = *p++;
  o->last_eval_ymd = ho_get32(p); p += 4;
  o->reco_c = (int8_t)*p++;
  o->reason = *p++;
  count = *p++;
  o->log_last_hour = ho_get32(p); p += 4;
  if (version == HO_BLOB_VERSION) o->supply_setpoint_c = *p++;
  else
  {
    o->reco_c = 0;
    o->hours_at_level = 0U;
    o->reason = HO_REASON_SETTLING;
    o->save_needed = true;
  }
  if (o->target < HO_TARGET_MIN || o->target > HO_TARGET_MAX || o->enabled > 1U ||
      o->supply_setpoint_c < HO_SUPPLY_MIN_C || o->supply_setpoint_c > HO_SUPPLY_MAX_C ||
      !ho_valid_level(o->level) || !ho_valid_level(o->pending_level) ||
      count > HO_LOG_HOURS || payload < fixed + (uint16_t)count * HO_BLOB_ENTRY ||
      (o->reco_c != 0 && (o->reco_c < HO_SUPPLY_MIN_C || o->reco_c > HO_SUPPLY_MAX_C)))
  {
    ho_init(o);
    return false;
  }
  for (uint8_t i = 0U; i < HO_BINS; ++i)
  {
    o->bins[i].hours = ho_get16(p); p += 2;
    o->bins[i].cold = ho_get16(p); p += 2;
  }
  for (uint8_t k = 0U; k < count; ++k)
  {
    HoHour e;
    for (uint8_t i = 0U; i < 4U; ++i) { e.ds[i] = (int16_t)ho_get16(p); p += 2; }
    e.indoor = (int16_t)ho_get16(p); p += 2;
    e.valid = *p++;
    if (e.valid > 1U) { ho_init(o); return false; }
    ho_log_push(o, &e);
  }
  return true;
}

#endif
