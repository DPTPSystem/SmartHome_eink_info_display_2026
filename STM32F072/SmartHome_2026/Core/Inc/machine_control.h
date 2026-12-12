#ifndef MACHINE_CONTROL_H
#define MACHINE_CONTROL_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define MACHINE_CONTROL_SIZE 16U
#define MACHINE_CONTROL_REQUEST 0xD4U
#define MACHINE_CONTROL_RESPONSE 0xD5U
#define MACHINE_CONTROL_VERSION 1U
#define MACHINE_CONTROL_READ 0U
#define MACHINE_CONTROL_WRITE 1U
#define MACHINE_DEFAULT_INTERVAL 15U
#define MACHINE_DEFAULT_SENSORS 4U
#define MACHINE_MAX_INTERVAL 60U
#define MACHINE_MAX_SENSORS 6U

typedef struct
{
  uint16_t id;
  uint8_t operation;
  uint8_t interval;
  uint8_t sensors;
} MachineControl;

static inline void machine_control_encode(uint8_t *data, uint8_t kind,
                                          const MachineControl *control)
{
  memset(data, 0, MACHINE_CONTROL_SIZE);
  data[0] = kind;
  data[1] = MACHINE_CONTROL_VERSION;
  data[2] = (uint8_t)(control->id >> 8U);
  data[3] = (uint8_t)control->id;
  data[4] = control->operation;
  data[5] = control->interval;
  data[6] = control->sensors;
}

static inline bool machine_control_decode(const uint8_t *data, uint8_t kind,
                                           MachineControl *control)
{
  if (data[0] != kind || data[1] != MACHINE_CONTROL_VERSION ||
      data[4] > MACHINE_CONTROL_WRITE)
    return false;
  for (uint8_t i = 7U; i < MACHINE_CONTROL_SIZE; ++i)
    if (data[i] != 0U) return false;
  if ((kind == MACHINE_CONTROL_RESPONSE || data[4] == MACHINE_CONTROL_WRITE) &&
      (data[5] < 1U || data[5] > MACHINE_MAX_INTERVAL ||
       data[6] > MACHINE_MAX_SENSORS))
    return false;
  control->id = (uint16_t)(((uint16_t)data[2] << 8U) | data[3]);
  control->operation = data[4];
  control->interval = data[5];
  control->sensors = data[6];
  return true;
}

#endif
