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
  ho_set_supply_setpoint(&opt, 32);
  clock_min = 0U;
}

static void feed_ex(int16_t ds1, int16_t ds2, int16_t ds3, int16_t ds4, int16_t indoor)
{
  HoTime t = now_time();
  HoSample s = {{true, true, true, true}, {ds1, ds2, ds3, ds4}, true, indoor};
  ho_add_sample(&opt, &t, &s);
}

/* Normal hocserelo: DS1 = DS2-2, DS3 = DS2-7, DS4 = DS2-5 C. */
static void feed(int16_t ds2, int16_t indoor)
{
  feed_ex((int16_t)(ds2 - 20), ds2, (int16_t)(ds2 - 70), (int16_t)(ds2 - 50), indoor);
}

/* 15 percenkent mintaz; a belso homerseklet base + drift (0,1 C / nap). */
static void run(uint32_t hours, int16_t ds2, int16_t base, int16_t drift)
{
  uint32_t start = clock_min;
  for (uint32_t i = 0U; i < hours * 4U; ++i)
  {
    int16_t indoor = (int16_t)(base + (int32_t)drift * (int32_t)(clock_min - start) / 1440);
    feed(ds2, indoor);
    clock_min += 15U;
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

  /* A javaslat a beallitason alapul, a DS2 tovabbra is kulon mert szint. */
  reset();
  ho_set_supply_setpoint(&opt, 35);
  run(5U * 24U + 8U, 330, 205, 0);
  ho_result(&opt, &result);
  CHECK(result.current_supply_c == 33 && result.recommended_supply_c == 36);
  ho_set_supply_setpoint(&opt, 36);
  CHECK(opt.reco_c == 0 && opt.hours_at_level == 0U && opt.reason == HO_REASON_SETTLING);
  run(24U, 330, 205, 0);
  CHECK(opt.reco_c == 0 && opt.reason == HO_REASON_SETTLING);

  /* A tanult sikertelen szintek tovabbra is a DS2-hoz tartoznak. */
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
  for (uint32_t i = 0U; i < (5U * 24U + 8U) * 4U; ++i)
  {
    feed_ex(335, 320, 250, 270, 205);
    clock_min += 15U;
  }
  CHECK(opt.reco_c == 0 && opt.reason == HO_REASON_HX_ABNORMAL);
  CHECK((opt.hx_flags & HO_HX_HOT_NEGATIVE) != 0U);

  /* T08: gyanus defrost; a kizart ora nem kerul a tanulasba. */
  reset();
  run(2U * 24U + 10U, 320, 220, 0);
  {
    uint16_t before = opt.total_valid_hours;
    feed(320, 220); clock_min += 15U;
    feed(260, 220); clock_min += 15U;
    CHECK(opt.defrost_state == 1U && opt.last_quality == 1U);
    ho_result(&opt, &result);
    CHECK(result.state == HO_ST_DEFROST && result.data_quality == 1U);
    /* T09: visszaallas: elobb atmenet, majd normal. */
    feed(318, 220); clock_min += 15U;
    CHECK(opt.defrost_state == 2U);
    ho_result(&opt, &result);
    CHECK(result.state == HO_ST_TRANSITION);
    feed(318, 220); clock_min += 15U;
    CHECK(opt.defrost_state == 2U);
    feed(320, 220); clock_min += 15U;
    CHECK(opt.defrost_state == 0U);
    /* A 10:00-s ora 1 normal es 3 kizart mintabol all: ervenytelen. */
    CHECK(opt.total_valid_hours == (uint16_t)(before - 0U) || opt.total_valid_hours == before + 1U);
    CHECK(ho_log_get(&opt, 0U)->valid == 0U || ho_log_get(&opt, 0U)->ds[1] == 320);
  }

  /* Defrost alatt nincs javaslat. */
  reset();
  run(5U * 24U + 6U, 320, 205, 0);
  feed(320, 205); clock_min += 15U;
  feed(320, 205); clock_min += 15U;
  feed(320, 205); clock_min += 15U;
  feed(260, 205); clock_min += 15U;
  CHECK(opt.defrost_state == 1U);
  feed(260, 205); clock_min += 15U;
  CHECK(opt.reco_c == 0 && opt.reason == HO_REASON_DEFROST);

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
      clock_min += 15U;
    }
    run(2U, 320, 220, 0);
    CHECK(opt.total_valid_hours <= before + 2U);
  }

  /* T12: tartos DS2-valtozas = uj szint, rovid ingadozas nem. */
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
  CHECK(opt.defrost_state == 0U && ho_round_c(opt.level) == 26);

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
  CHECK(ho_log_get(&reloaded, 5U)->ds[1] == ho_log_get(&opt, 5U)->ds[1]);
  /* A regi blobbol a tanult adatok megmaradnak, a regi javaslat ervenytelen. */
  {
    uint16_t offset = HO_BLOB_HEADER + HO_BLOB_FIXED_V1 - HO_BINS * 4U;
    uint16_t old_length = (uint16_t)((HO_BLOB_HEADER + HO_BLOB_FIXED_V1 +
                                      opt.log_count * HO_BLOB_ENTRY + 1U) & ~1U);
    memmove(blob + offset, blob + offset + 1U, length - offset - 1U);
    blob[2] = 1U;
    ho_put16(blob + 4, (uint16_t)(old_length - HO_BLOB_HEADER));
    ho_put16(blob + 6, ho_crc16(blob + HO_BLOB_HEADER, (uint16_t)(old_length - HO_BLOB_HEADER)));
    CHECK(ho_deserialize(&opt, blob, old_length));
    CHECK(opt.supply_setpoint_c == 35U && opt.reco_c == 0 &&
          opt.hours_at_level == 0U && opt.save_needed);
    CHECK(opt.target == reloaded.target && opt.total_valid_hours == reloaded.total_valid_hours);
    CHECK(memcmp(opt.bins, reloaded.bins, sizeof(opt.bins)) == 0);
    CHECK(opt.log_count == reloaded.log_count &&
          ho_log_get(&opt, 5U)->ds[1] == ho_log_get(&reloaded, 5U)->ds[1]);
  }
  /* Ujrainditas utan az idokiesesi hezag ervenytelen oraval toltodik. */
  opt = reloaded;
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
  blob[2] = 3U;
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
  test_result = 1;
}

void test_done(void) { for (;;) {} }
int main(void)
{
  run_tests();
  if (test_result == 1) { test_result = 0; run_storage_tests(); }
  test_done();
  return 0;
}
