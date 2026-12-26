#include "heating_optimizer.h"
#include <string.h>

volatile int test_result;
#define CHECK(expr) do { if (!(expr)) { test_result = __LINE__; return; } } while (0)

static HeatingOptimizer opt;
static HeatingOptimizer reloaded;
static HeatingOptimizerResult result;
static uint8_t blob[HO_BLOB_MAX];
static uint32_t clock_min;

static HoTime now_time(void)
{
  HoTime t;
  t.year = 26U;
  t.month = 1U;
  t.day = (uint8_t)(1U + clock_min / 1440U);
  t.hour = (uint8_t)((clock_min / 60U) % 24U);
  t.minute = (uint8_t)(clock_min % 60U);
  return t;
}

static void reset(void)
{
  ho_init(&opt);
  ho_set_target(&opt, 220);
  ho_set_supply_setpoint(&opt, 32);
  clock_min = 0U;
}

static void feed_ex(int16_t ds1, int16_t ds2, int16_t ds3, int16_t ds4, int16_t indoor)
{
  HoTime t = now_time();
  HoSample s = {{true, true, true, true}, {ds1, ds2, ds3, ds4}, true, indoor};
  ho_add_sample(&opt, &t, &s);
}

/* Normal hocserelo: DS2 a primer belepo, DS4 a primer kilepo. */
static void feed(int16_t ds4, int16_t indoor)
{
  feed_ex((int16_t)(ds4 + 30), (int16_t)(ds4 + 50),
          (int16_t)(ds4 - 20), ds4, indoor);
}

/* Harom percenkent mintaz; a belso homerseklet base + drift (0,1 C / nap). */
static void run(uint32_t hours, int16_t ds4, int16_t base, int16_t drift)
{
  uint32_t start = clock_min;
  for (uint32_t i = 0U; i < hours * 20U; ++i)
  {
    int16_t indoor = (int16_t)(base + (int32_t)drift * (int32_t)(clock_min - start) / 1440);
    feed(ds4, indoor);
    clock_min += 3U;
  }
}

static void poll_now(void)
{
  HoTime t = now_time();
  ho_poll(&opt, &t);
}

static void run_tests(void)
{
  ho_init(&opt);
  CHECK(opt.supply_setpoint_c == 35U);

  /* A javaslat a beallitason alapul, a DS4 kulon mert szint. */
  reset();
  ho_set_supply_setpoint(&opt, 35);
  run(5U * 24U + 8U, 330, 205, 0);
  ho_result(&opt, &result);
  CHECK(result.current_supply_c == 33 && result.recommended_supply_c == 36);
  ho_set_supply_setpoint(&opt, 36);
  CHECK(opt.reco_c == 0 && opt.hours_at_level == 0U && opt.reason == HO_REASON_SETTLING);
  run(24U, 330, 205, 0);
  CHECK(opt.reco_c == 0 && opt.reason == HO_REASON_SETTLING);

  /* A tanult sikertelen szintek a DS4-hez tartoznak. */
  reset();
  ho_set_supply_setpoint(&opt, 35);
  run(5U * 24U + 8U, 330, 240, 0);
  opt.bins[32 - HO_SUPPLY_MIN_C].hours = 30U;
  opt.bins[32 - HO_SUPPLY_MIN_C].cold = 25U;
  ho_evaluate(&opt, 260107UL);
  CHECK(opt.reco_c == 0 && opt.reason == HO_REASON_KNOWN_FAIL);

  /* T01: stabil, komfortsavban: nincs javaslat. T06: normal hocserelo. */
  reset();
  run(5U * 24U + 8U, 320, 220, 0);
  ho_result(&opt, &result);
  CHECK(opt.reco_c == 0 && opt.reason == HO_REASON_HOLD);
  CHECK(!result.recommendation_available && result.confidence == 2U);
  CHECK(result.current_supply_c == 32 && result.state == HO_ST_LEARNING);
  CHECK(result.primary_delta == 50 && result.secondary_delta == 50);
  CHECK(result.hot_side_approach == 20 && result.cold_side_approach == 20);
  CHECK(opt.hx_flags == 0U && result.data_quality == 0U);

  /* T04: komfortsav alatt: kevés tapasztalatnal 1 fok, sok adatnal 2 fok. */
  reset();
  run(5U * 24U + 8U, 320, 205, 0);
  CHECK(opt.reco_c == 33 && opt.reason == HO_REASON_TOO_COLD);
  reset();
  run(10U * 24U + 8U, 320, 205, 0);
  ho_result(&opt, &result);
  CHECK(result.confidence == 3U && opt.reco_c == 34);
  CHECK(result.state == HO_ST_RECOMMENDATION_READY && result.recommended_supply_c == 34);

  /* T02: tartosan es egyre csokkeno belso homerseklet. */
  reset();
  run(5U * 24U + 8U, 320, 270, -12);
  CHECK(opt.reco_c == 33);
  reset();
  run(5U * 24U + 8U, 320, 273, -12);
  CHECK(opt.reco_c == 33 && opt.reason == HO_REASON_APPROACH_LOW);

  /* T03/T05: komfortsav felett, meleg. */
  reset();
  run(5U * 24U + 8U, 320, 226, 0);
  CHECK(opt.reco_c == 31 && opt.reason == HO_REASON_TOO_WARM);
  reset();
  run(10U * 24U + 8U, 320, 240, 0);
  CHECK(opt.reco_c == 30);
  reset();
  run(3U * 24U + 8U, 320, 240, 0);
  CHECK(opt.reco_c == 31 && ho_confidence(&opt) == 1U);
  /* Keves adatnal a komfortsavon belul nincs csokkentes. */
  reset();
  run(3U * 24U + 8U, 320, 227, 0);
  CHECK(opt.reco_c == 0 && opt.reason == HO_REASON_CONSERVATIVE);

  /* T11: kevés tanulóadat: nincs javaslat. */
  reset();
  run(8U, 320, 200, 0);
  CHECK(opt.reco_c == 0 && opt.reason == HO_REASON_COLLECTING);
  ho_result(&opt, &result);
  CHECK(result.state == HO_ST_COLLECTING_DATA && result.confidence == 0U);

  /* Rovid, egyetlen oras belso ugras nem valt ki javaslatot. */
  reset();
  run(5U * 24U + 3U, 320, 220, 0);
  run(1U, 320, 190, 0);
  run(4U, 320, 220, 0);
  CHECK(opt.reco_c == 0);

  /* T07: rendellenes hocserelo-viszony elnyomja a javaslatot. */
  reset();
  for (uint32_t i = 0U; i < (5U * 24U + 8U) * 20U; ++i)
  {
    feed_ex(385, 370, 300, 320, 205);
    clock_min += 3U;
  }
  CHECK(opt.reco_c == 0 && opt.reason == HO_REASON_HX_ABNORMAL);
  CHECK((opt.hx_flags & HO_HX_HOT_NEGATIVE) != 0U);

  /* T08: gyanus defrost; a kizart ora nem kerul a tanulasba. */
  reset();
  run(2U * 24U + 10U, 320, 220, 0);
  {
    feed_ex(349, 350, 300, 315, 220); clock_min += 3U;
    CHECK(opt.defrost_state == HO_DF_SUSPECTED && opt.last_quality == 1U);
    feed_ex(348, 340, 300, 308, 220); clock_min += 3U;
    CHECK(opt.defrost_state == HO_DF_CONFIRMED);
    ho_result(&opt, &result);
    CHECK(result.state == HO_ST_DEFROST && result.data_quality == 1U);
    feed_ex(340, 280, 300, 270, 220); clock_min += 3U;
    CHECK(opt.defrost_state == HO_DF_CONFIRMED);
    /* T09: harom egymast koveto visszaallt minta. */
    feed(320, 220); clock_min += 3U;
    CHECK(opt.defrost_state == HO_DF_RECOVERY);
    ho_result(&opt, &result);
    CHECK(result.state == HO_ST_TRANSITION);
    feed(320, 220); clock_min += 3U;
    CHECK(opt.defrost_state == HO_DF_RECOVERY);
    feed(320, 220); clock_min += 3U;
    CHECK(opt.defrost_state == HO_DF_NORMAL);
  }

  /* Defrost alatt nincs javaslat. */
  reset();
  run(5U * 24U + 6U, 320, 205, 0);
  feed_ex(349, 350, 300, 315, 205); clock_min += 3U;
  feed_ex(348, 340, 300, 308, 205); clock_min += 3U;
  ho_result(&opt, &result);
  CHECK(opt.defrost_state == HO_DF_CONFIRMED && !result.recommendation_available);

  /* T10: hianyzo adat: elavult mintak -> szenzorhiba, nincs javaslat. */
  reset();
  run(5U * 24U, 320, 205, 0);
  clock_min += 3U * 60U;
  poll_now();
  ho_result(&opt, &result);
  CHECK(result.state == HO_ST_SENSOR_ERROR && result.data_quality == 2U);
  clock_min += 28U * 60U;
  poll_now();
  CHECK(opt.reco_c == 0 && opt.reason == HO_REASON_SENSOR);
  /* Ervenytelen DS2 nem kerul a naploba. */
  reset();
  run(5U, 320, 220, 0);
  {
    uint16_t before = opt.total_valid_hours;
    for (uint8_t i = 0U; i < 12U; ++i)
    {
      HoTime t = now_time();
      HoSample s = {{true, false, true, true}, {300, 0, 250, 270}, true, 220};
      ho_add_sample(&opt, &t, &s);
      clock_min += 3U;
    }
    run(2U, 320, 220, 0);
    CHECK(opt.total_valid_hours <= before + 2U);
  }

  /* T12: tartos DS4-valtozas = uj szint, rovid ingadozas nem. */
  reset();
  run(3U * 24U, 320, 220, 0);
  run(2U, 350, 220, 0);
  run(6U, 320, 220, 0);
  CHECK(ho_round_c(opt.level) == 32);
  CHECK(opt.hours_at_level >= 6U);
  run(10U, 360, 220, 0);
  CHECK(ho_round_c(opt.level) == 36 && opt.hours_at_level < 6U);
  /* Nagy visszavetel (hosszu defrost-szeru eltérés) is uj szinttel vegzodik. */
  reset();
  run(3U * 24U, 320, 220, 0);
  run(12U, 260, 220, 0);
  CHECK(opt.defrost_state == HO_DF_NORMAL && ho_round_c(opt.level) == 26);

  /* Uj szint utan a beallasi idoben nincs ujabb javaslat (nincs oszcillacio). */
  reset();
  run(5U * 24U + 8U, 320, 205, 0);
  CHECK(opt.reco_c == 33);
  run(24U, 340, 205, 0);
  CHECK(opt.reco_c == 0 && opt.reason == HO_REASON_SETTLING);

  /* T14: naponta legfeljebb egy kiertekeles. */
  reset();
  run(5U * 24U + 8U, 320, 205, 0);
  {
    uint32_t evaluated = opt.last_eval_ymd;
    CHECK(opt.reco_c == 33 && evaluated == 260106UL);
    run(10U, 320, 240, 0);
    CHECK(opt.last_eval_ymd == evaluated && opt.reco_c == 33);
  }

  /* T15: hatarertekek. */
  reset();
  ho_set_supply_setpoint(&opt, 45);
  run(5U * 24U + 8U, 450, 205, 0);
  CHECK(opt.reco_c == 0 && opt.reason == HO_REASON_LIMIT);
  reset();
  ho_set_supply_setpoint(&opt, 25);
  run(5U * 24U + 8U, 250, 240, 0);
  CHECK(opt.reco_c == 0 && opt.reason == HO_REASON_LIMIT);
  reset();
  ho_set_supply_setpoint(&opt, 26);
  run(10U * 24U + 8U, 260, 240, 0);
  CHECK(opt.reco_c == HO_SUPPLY_MIN_C);
  reset();
  ho_set_supply_setpoint(&opt, 44);
  run(10U * 24U + 8U, 440, 205, 0);
  CHECK(opt.reco_c == HO_SUPPLY_MAX_C);

  /* Kikapcsolt allapotban nincs javaslat, a tanulas folytatodik. */
  reset();
  ho_set_enabled(&opt, false);
  run(5U * 24U + 8U, 320, 205, 0);
  ho_result(&opt, &result);
  CHECK(opt.reco_c == 0 && result.state == HO_ST_DISABLED && opt.total_valid_hours > 100U);

  /* Cel hofok szamolas es hatarolas. */
  ho_set_target(&opt, 300);
  CHECK(opt.target == HO_TARGET_MAX);
  ho_set_target(&opt, 100);
  CHECK(opt.target == HO_TARGET_MIN);
  ho_set_target(&opt, 223);
  CHECK(opt.target == 225);
  ho_set_supply_setpoint(&opt, 100);
  CHECK(opt.supply_setpoint_c == HO_SUPPLY_MAX_C);
  ho_set_supply_setpoint(&opt, 0);
  CHECK(opt.supply_setpoint_c == HO_SUPPLY_MIN_C);

  test_result = 1;
}

static void run_defrost_tests(void)
{
  HoTime t;
  HoSample invalid = {{true, true, true, false}, {300, 270, 250, 320}, true, 220};

  /* A tenyleges meresekkel gyulnek az orak es a hocserelo nem rendellenes. */
  reset();
  for (uint32_t i = 0U; i < 128U * 60U; ++i)
  {
    feed_ex(314, 333, 268, 313, 205);
    clock_min++;
  }
  poll_now();
  CHECK(opt.defrost_state == HO_DF_NORMAL && opt.total_valid_hours >= 120U);
  CHECK(opt.hx_flags == 0U && opt.reco_c == 33 && opt.reason == HO_REASON_TOO_COLD);
  ho_result(&opt, &result);
  CHECK(result.primary_delta == 20 && result.secondary_delta == 46 &&
        result.hot_side_approach == 19 && result.cold_side_approach == 45);
  CHECK((ho_hx_flags(314, 310, 268, 313) & HO_HX_PRIMARY_NEG) != 0U);
  CHECK(ho_hx_flags(314, 333, 268, 313) == 0U);

  reset();
  for (uint32_t i = 0U; i < (3U * 24U + 8U) * 60U; ++i)
  {
    feed_ex(314, 310, 268, 333, 205);
    clock_min++;
  }
  CHECK((opt.hx_flags & HO_HX_PRIMARY_NEG) != 0U &&
        opt.reason == HO_REASON_HX_ABNORMAL && opt.reco_c == 0);

  /* A valos normal alaphoz kepest a primer elojelvaltas es visszaallas. */
  reset();
  for (uint8_t i = 0U; i < 4U; ++i)
  {
    feed_ex(314, 333, 268, 313, 220);
    clock_min++;
  }
  CHECK(opt.defrost_state == HO_DF_NORMAL);
  feed_ex(313, 304, 268, 315, 220); clock_min++;
  CHECK(opt.defrost_state == HO_DF_SUSPECTED);
  feed_ex(312, 295, 268, 313, 220); clock_min++;
  CHECK(opt.defrost_state == HO_DF_CONFIRMED);
  for (uint8_t i = 0U; i < 3U; ++i)
  {
    feed_ex(314, 333, 268, 313, 220);
    clock_min++;
  }
  CHECK(opt.defrost_state == HO_DF_NORMAL);

  /* Egyetlen tuske vagy ugyanabban a percben ismetelt minta nem igazol. */
  reset();
  run(1U, 320, 220, 0);
  feed_ex(349, 350, 300, 315, 220);
  CHECK(opt.defrost_state == HO_DF_SUSPECTED);
  feed_ex(348, 340, 300, 308, 220);
  CHECK(opt.defrost_state == HO_DF_SUSPECTED);
  clock_min++;
  feed(320, 220);
  CHECK(opt.defrost_state == HO_DF_NORMAL);

  /* A szekunder oldal egyideju esese nem kesleltetett reakcio. */
  reset();
  run(1U, 320, 220, 0);
  feed_ex(338, 350, 288, 315, 220);
  CHECK(opt.defrost_state == HO_DF_NORMAL);
  clock_min++;
  feed_ex(349, 350, 280, 315, 220);
  CHECK(opt.defrost_state == HO_DF_NORMAL);

  /* Azonos homersekletvaltozas 1 perc alatt gyors, 3 perc alatt nem. */
  reset();
  run(1U, 320, 220, 0);
  feed_ex(350, 360, 300, 315, 220); clock_min++;
  feed_ex(349, 350, 300, 315, 220);
  CHECK(opt.defrost_state == HO_DF_SUSPECTED);
  reset();
  run(1U, 320, 220, 0);
  feed_ex(350, 360, 300, 315, 220); clock_min += 3U;
  feed_ex(349, 350, 300, 315, 220);
  CHECK(opt.defrost_state == HO_DF_NORMAL);

  /* A leolvasas vizsgalata DS2 24 fok ala esese utan is folytatodik. */
  reset();
  for (uint8_t i = 0U; i < 4U; ++i)
  {
    feed_ex(260, 275, 210, 225, 220);
    clock_min++;
  }
  CHECK(opt.defrost_state == HO_DF_NORMAL);
  feed_ex(259, 255, 210, 220, 220); clock_min++;
  CHECK(opt.defrost_state == HO_DF_SUSPECTED);
  feed_ex(258, 245, 210, 213, 220); clock_min++;
  CHECK(opt.defrost_state == HO_DF_CONFIRMED);
  feed_ex(255, 230, 210, 200, 220); clock_min++;
  CHECK(opt.defrost_state == HO_DF_CONFIRMED);
  ho_result(&opt, &result);
  CHECK(result.state == HO_ST_DEFROST && !result.recommendation_available);

  /* A 24 fok alatti stabil DS2 sem tiltja a felismero kezdo allapotat. */
  reset();
  for (uint8_t i = 0U; i < 4U; ++i)
  {
    feed_ex(200, 220, 150, 170, 220);
    clock_min++;
  }
  CHECK(opt.defrost_state == HO_DF_NORMAL && opt.not_heating);
  feed_ex(199, 200, 150, 165, 220); clock_min++;
  CHECK(opt.defrost_state == HO_DF_SUSPECTED);
  feed_ex(198, 190, 150, 158, 220); clock_min++;
  CHECK(opt.defrost_state == HO_DF_CONFIRMED);

  /* A primer kilepo 24 fok alatt is lehet normalis, ha a belepo meleg. */
  reset();
  for (uint8_t i = 0U; i < 4U; ++i)
  {
    feed_ex(245, 250, 210, 230, 220);
    clock_min++;
  }
  CHECK(opt.defrost_state == HO_DF_NORMAL && !opt.not_heating && opt.last_quality == 0U);

  /* Allitsunk elo egy masodik igazolt ciklust a visszaallasi teszthez. */
  reset();
  for (uint8_t i = 0U; i < 4U; ++i)
  {
    feed_ex(260, 275, 210, 225, 220);
    clock_min++;
  }
  feed_ex(259, 255, 210, 220, 220); clock_min++;
  feed_ex(258, 245, 210, 213, 220); clock_min++;
  CHECK(opt.defrost_state == HO_DF_CONFIRMED);

  /* Visszaallast ujabb elteres megszakitja. */
  feed_ex(260, 275, 210, 225, 220); clock_min++;
  CHECK(opt.defrost_state == HO_DF_RECOVERY);
  feed_ex(258, 245, 210, 213, 220); clock_min++;
  CHECK(opt.defrost_state == HO_DF_CONFIRMED);

  /* Nem ragad be: a 45 percet tullepve ujra bizonytalan. */
  for (uint8_t i = 0U; i < 46U && opt.defrost_state != HO_DF_UNAVAILABLE; ++i)
  {
    feed_ex(258, 245, 210, 213, 220);
    clock_min++;
  }
  CHECK(opt.defrost_state == HO_DF_UNAVAILABLE);
  ho_result(&opt, &result);
  CHECK(!result.recommendation_available);

  /* Kieses, hianyzo szenzor es ora-visszaallitas uj alapot igenyel. */
  reset();
  run(1U, 320, 220, 0);
  clock_min += 4U;
  poll_now();
  CHECK(opt.defrost_state == HO_DF_UNAVAILABLE);
  ho_result(&opt, &result);
  CHECK(!result.recommendation_available && result.data_quality == 2U);
  run(1U, 320, 220, 0);
  for (uint8_t sensor = 0U; sensor < 4U; ++sensor)
  {
    for (uint8_t i = 0U; i < 4U; ++i) invalid.ds_valid[i] = i != sensor;
    t = now_time();
    ho_add_sample(&opt, &t, &invalid);
    CHECK(opt.defrost_state == HO_DF_UNAVAILABLE && opt.last_quality == 2U);
    run(1U, 320, 220, 0);
  }
  run(1U, 320, 220, 0);
  CHECK(opt.defrost_state == HO_DF_NORMAL);
  clock_min -= 10U;
  poll_now();
  CHECK(opt.defrost_state == HO_DF_UNAVAILABLE);

  /* Hianyzo beltéri adat mellett a regi javaslat nem jelenhet meg. */
  reset();
  run(5U * 24U + 8U, 320, 205, 0);
  CHECK(opt.reco_c != 0);
  invalid = (HoSample){{true, true, true, true}, {350, 370, 300, 320}, false, 0};
  t = now_time();
  ho_add_sample(&opt, &t, &invalid);
  ho_result(&opt, &result);
  CHECK(result.state == HO_ST_SENSOR_ERROR && !result.recommendation_available);
  test_result = 1;
}

static void run_storage_tests(void)
{
  uint16_t length;
  /* T13: ujrainditas utan a tanult adat megmarad. */
  reset();
  ho_set_target(&opt, 215);
  ho_set_supply_setpoint(&opt, 35);
  run(5U * 24U + 8U, 320, 205, 0);
  CHECK(opt.reco_c == 36);
  length = ho_serialize(&opt, blob);
  CHECK(length <= HO_BLOB_MAX && (length & 1U) == 0U);
  CHECK(ho_deserialize(&reloaded, blob, length));
  CHECK(reloaded.target == 215 && reloaded.total_valid_hours == opt.total_valid_hours);
  CHECK(reloaded.supply_setpoint_c == 35U);
  CHECK(reloaded.level == opt.level && reloaded.log_count == opt.log_count);
  CHECK(reloaded.reco_c == 36 && reloaded.last_eval_ymd == opt.last_eval_ymd);
  CHECK(memcmp(reloaded.bins, opt.bins, sizeof(opt.bins)) == 0);
  CHECK(ho_log_get(&reloaded, 0U)->indoor == ho_log_get(&opt, 0U)->indoor);
  CHECK(ho_log_get(&reloaded, 5U)->ds[3] == ho_log_get(&opt, 5U)->ds[3]);
  blob[2] = 4U;
  CHECK(ho_deserialize(&reloaded, blob, length));
  CHECK(reloaded.total_valid_hours == opt.total_valid_hours &&
        reloaded.hours_at_level == opt.hours_at_level && reloaded.level == opt.level &&
        reloaded.log_count == opt.log_count && reloaded.target == opt.target &&
        reloaded.supply_setpoint_c == opt.supply_setpoint_c &&
        reloaded.reco_c == 0 && reloaded.save_needed);
  CHECK(memcmp(reloaded.bins, opt.bins, sizeof(opt.bins)) == 0);
  for (uint8_t k = 0U; k < opt.log_count; ++k)
  {
    const HoHour *old_hour = ho_log_get(&opt, k);
    const HoHour *new_hour = ho_log_get(&reloaded, k);
    CHECK(memcmp(old_hour->ds, new_hour->ds, sizeof(old_hour->ds)) == 0 &&
          old_hour->indoor == new_hour->indoor && old_hour->valid == new_hour->valid);
  }
  reloaded.indoor_offset = -15;
  reloaded.enabled = 0U;
  length = ho_serialize(&reloaded, blob);
  blob[2] = 3U;
  CHECK(ho_deserialize(&opt, blob, length));
  CHECK(opt.target == 215 && opt.enabled == 0U && opt.supply_setpoint_c == 35U &&
        opt.indoor_offset == -15 && opt.total_valid_hours == 0U &&
        opt.log_count == 0U && opt.reco_c == 0 && opt.save_needed);
  {
    length = ho_serialize(&reloaded, blob);
    uint16_t offset = HO_BLOB_HEADER + HO_BLOB_FIXED_V1 - HO_BINS * 4U + 1U;
    uint16_t old_length = (uint16_t)(length - 2U);
    memmove(blob + offset, blob + offset + 2U, length - offset - 2U);
    blob[2] = 2U;
    ho_put16(blob + 4, (uint16_t)(old_length - HO_BLOB_HEADER));
    ho_put16(blob + 6, ho_crc16(blob + HO_BLOB_HEADER, (uint16_t)(old_length - HO_BLOB_HEADER)));
    CHECK(ho_deserialize(&opt, blob, old_length));
    CHECK(opt.target == 215 && opt.enabled == 0U && opt.supply_setpoint_c == 35U &&
          opt.indoor_offset == 0 && opt.reco_c == 0 &&
          opt.total_valid_hours == 0U && opt.log_count == 0U && opt.save_needed);
  }
  /* A regi blobok beallitasai megmaradnak, a korabbi tanulas torlodik. */
  {
    length = ho_serialize(&reloaded, blob);
    uint16_t offset = HO_BLOB_HEADER + HO_BLOB_FIXED_V1 - HO_BINS * 4U;
    uint16_t old_length = (uint16_t)((HO_BLOB_HEADER + HO_BLOB_FIXED_V1 +
                                      reloaded.log_count * HO_BLOB_ENTRY + 1U) & ~1U);
    memmove(blob + offset, blob + offset + 3U, length - offset - 3U);
    blob[2] = 1U;
    ho_put16(blob + 4, (uint16_t)(old_length - HO_BLOB_HEADER));
    ho_put16(blob + 6, ho_crc16(blob + HO_BLOB_HEADER, (uint16_t)(old_length - HO_BLOB_HEADER)));
    CHECK(ho_deserialize(&opt, blob, old_length));
    CHECK(opt.supply_setpoint_c == 35U && opt.enabled == 0U && opt.reco_c == 0 &&
          opt.hours_at_level == 0U && opt.save_needed);
    CHECK(opt.target == reloaded.target && opt.indoor_offset == 0 &&
          opt.total_valid_hours == 0U && opt.log_count == 0U);
    for (uint8_t i = 0U; i < HO_BINS; ++i)
      CHECK(opt.bins[i].hours == 0U && opt.bins[i].cold == 0U);
  }
  /* Ujrainditas utan az idokiesesi hezag ervenytelen oraval toltodik. */
  opt = reloaded;
  opt.enabled = 1U;
  clock_min += 3U * 60U;
  poll_now();
  CHECK(ho_log_get(&opt, 0U)->valid == 0U && opt.log_count == HO_LOG_HOURS);
  /* A frissen ujraindult eszkoz adatai nem elavultak a masodik mintaig. */
  run(2U, 320, 205, 0);
  ho_result(&opt, &result);
  CHECK(result.state != HO_ST_SENSOR_ERROR);

  /* Serult vagy ismeretlen verzioju adat biztonsagosan alapertekre all. */
  length = ho_serialize(&reloaded, blob);
  blob[HO_BLOB_HEADER + 20U] ^= 0x55U;
  CHECK(!ho_deserialize(&opt, blob, length));
  CHECK(opt.target == HO_TARGET_DEFAULT && opt.log_count == 0U && opt.total_valid_hours == 0U);
  length = ho_serialize(&reloaded, blob);
  blob[2] = 6U;
  CHECK(!ho_deserialize(&opt, blob, length));
  length = ho_serialize(&reloaded, blob);
  blob[HO_BLOB_HEADER + HO_BLOB_FIXED_V1 - HO_BINS * 4U] = 99U;
  ho_put16(blob + 6, ho_crc16(blob + HO_BLOB_HEADER, (uint16_t)(length - HO_BLOB_HEADER)));
  CHECK(!ho_deserialize(&opt, blob, length));
  memset(blob, 0xFF, sizeof(blob));
  CHECK(!ho_deserialize(&opt, blob, HO_BLOB_MAX));
  CHECK(opt.enabled == 1U && opt.level == HO_TEMP_INVALID);

  /* Tanulas torlese megtartja a beallitasokat. */
  reset();
  ho_set_target(&opt, 230);
  ho_set_supply_setpoint(&opt, 37);
  run(24U, 320, 220, 0);
  ho_clear_learning(&opt);
  CHECK(opt.target == 230 && opt.supply_setpoint_c == 37U &&
        opt.total_valid_hours == 0U && opt.log_count == 0U);
  CHECK(ho_set_indoor_offset(&opt, -100));
  CHECK(ho_compensate_indoor(20.5f, opt.indoor_offset) == 10.5f);
  CHECK(!ho_set_indoor_offset(&opt, -101) && opt.indoor_offset == -100);
  CHECK(!ho_set_indoor_offset(&opt, 101) && opt.indoor_offset == -100);
  length = ho_serialize(&opt, blob);
  CHECK(ho_deserialize(&reloaded, blob, length) && reloaded.indoor_offset == -100);
  ho_clear_learning(&reloaded);
  CHECK(reloaded.indoor_offset == -100);
  ho_put16(blob + HO_BLOB_HEADER + HO_BLOB_FIXED_V1 - HO_BINS * 4U + 1U, 101U);
  ho_put16(blob + 6, ho_crc16(blob + HO_BLOB_HEADER, (uint16_t)(length - HO_BLOB_HEADER)));
  CHECK(!ho_deserialize(&reloaded, blob, length));

  reset();
  run(5U * 24U + 8U, 320, 205, 0);
  CHECK(opt.reason == HO_REASON_TOO_COLD);
  uint16_t hours_before_offset = opt.total_valid_hours;
  uint8_t logs_before_offset = opt.log_count;
  CHECK(ho_set_indoor_offset(&opt, 15));
  CHECK(opt.log_count == logs_before_offset && opt.total_valid_hours == hours_before_offset &&
        opt.hours_at_level == 0U && opt.reco_c == 0 &&
        opt.supply_setpoint_c == 32U && opt.target == 220);
  CHECK(!ho_set_indoor_offset(&opt, 15));
  run(5U * 24U + 8U, 320, (int16_t)(ho_compensate_indoor(20.5f, opt.indoor_offset) * 10), 0);
  CHECK(opt.reason == HO_REASON_HOLD);
  length = ho_serialize(&opt, blob);
  CHECK(ho_deserialize(&reloaded, blob, length) && reloaded.indoor_offset == 15);
  test_result = 1;
}

void test_done(void) { for (;;) {} }
int main(void)
{
  run_tests();
  if (test_result == 1) { test_result = 0; run_defrost_tests(); }
  if (test_result == 1) { test_result = 0; run_storage_tests(); }
  test_done();
  return 0;
}
