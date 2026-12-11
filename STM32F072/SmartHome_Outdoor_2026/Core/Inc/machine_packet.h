#ifndef MACHINE_PACKET_H
#define MACHINE_PACKET_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define MACHINE_PACKET_SIZE 16U
#define MACHINE_PACKET_MAGIC 0xD3U
#define MACHINE_SENSOR_COUNT 6U
#define MACHINE_AM_VALID 0x40U
#define MACHINE_SEQUENCE 0x80U

typedef struct
{
  bool am_valid;
  float temperature;
  float humidity;
  float voltage;
  bool sensor_valid[MACHINE_SENSOR_COUNT];
  float sensor_temperature[MACHINE_SENSOR_COUNT];
  uint8_t sequence;
} MachinePacket;

static inline int16_t machine_tenths(float value)
{
  return (int16_t)(value * 10.0f + (value < 0.0f ? -0.5f : 0.5f));
}

static inline void machine_packet_encode(uint8_t *data, const MachinePacket *packet)
{
  memset(data, 0, MACHINE_PACKET_SIZE);
  data[0] = MACHINE_PACKET_MAGIC;
  data[1] = packet->sequence & MACHINE_SEQUENCE;
  if (packet->am_valid)
  {
    uint16_t temperature = (uint16_t)machine_tenths(packet->temperature);
    uint16_t humidity = (uint16_t)machine_tenths(packet->humidity);
    data[1] |= MACHINE_AM_VALID;
    data[2] = (uint8_t)(temperature >> 8U);
    data[3] = (uint8_t)temperature;
    data[4] = (uint8_t)(humidity >> 8U);
    data[5] = (uint8_t)humidity;
  }
  for (uint8_t i = 0U; i < MACHINE_SENSOR_COUNT; ++i)
  {
    if (packet->sensor_valid[i])
    {
      uint16_t value = (uint16_t)(machine_tenths(packet->sensor_temperature[i]) + 550);
      data[1] |= (uint8_t)(1U << i);
      for (uint8_t bit = 0U; bit < 11U; ++bit)
      {
        uint8_t offset = (uint8_t)(i * 11U + bit);
        if ((value & (1U << bit)) != 0U)
          data[6U + offset / 8U] |= (uint8_t)(1U << (offset % 8U));
      }
    }
  }
  data[15] = (uint8_t)machine_tenths(packet->voltage);
}

static inline bool machine_packet_decode(const uint8_t *data, MachinePacket *packet)
{
  if (data[0] != MACHINE_PACKET_MAGIC || (data[14] & 0xFCU) != 0U ||
      data[15] > 100U)
    return false;

  memset(packet, 0, sizeof(*packet));
  packet->sequence = data[1] & MACHINE_SEQUENCE;
  packet->voltage = (float)data[15] / 10.0f;
  packet->am_valid = (data[1] & MACHINE_AM_VALID) != 0U;
  if (packet->am_valid)
  {
    int16_t temperature = (int16_t)(((uint16_t)data[2] << 8U) | data[3]);
    uint16_t humidity = (uint16_t)(((uint16_t)data[4] << 8U) | data[5]);
    if (temperature < -400 || temperature > 800 || humidity > 1000U)
      return false;
    packet->temperature = (float)temperature / 10.0f;
    packet->humidity = (float)humidity / 10.0f;
  }
  for (uint8_t i = 0U; i < MACHINE_SENSOR_COUNT; ++i)
  {
    packet->sensor_valid[i] = (data[1] & (1U << i)) != 0U;
    if (packet->sensor_valid[i])
    {
      uint16_t value = 0U;
      for (uint8_t bit = 0U; bit < 11U; ++bit)
      {
        uint8_t offset = (uint8_t)(i * 11U + bit);
        if ((data[6U + offset / 8U] & (1U << (offset % 8U))) != 0U)
          value |= (uint16_t)(1U << bit);
      }
      if (value > 1800U)
        return false;
      packet->sensor_temperature[i] = (float)((int16_t)value - 550) / 10.0f;
    }
  }
  return true;
}

static inline void machine_packet_ack(uint8_t *ack, uint8_t sequence)
{
  memset(ack, 0, MACHINE_PACKET_SIZE);
  ack[0] = 1U;
  ack[1] = MACHINE_PACKET_MAGIC;
  ack[2] = sequence & MACHINE_SEQUENCE;
}

static inline bool machine_packet_ack_matches(const uint8_t *ack, uint8_t sequence)
{
  return ack[0] == 1U && ack[1] == MACHINE_PACKET_MAGIC &&
         ack[2] == (sequence & MACHINE_SEQUENCE);
}

#endif
