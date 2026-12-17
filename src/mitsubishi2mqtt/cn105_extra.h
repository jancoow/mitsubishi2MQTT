/*
  Extra CN105 data that the HeatPump library does not expose.

  Parses complete received packets (header + data + checksum, as passed to
  the HeatPump packet callback):

    fc 62 01 30 10 | d0 d1 ... d15 | checksum
    index:  0..4   |  5  6 ...  20 |   21

  0x06 reply:  d5-d6 (idx 10-11) = input power of the outdoor unit in W
               d7-d8 (idx 12-13) = energy counter in 0.1 kWh
  0x03 reply:  d5    (idx 10)    = outdoor temperature, (x - 128) / 2 C, 0 = n/a
               d7    (idx 12)    = second temperature, (x - 128) / 2 C, meaning unknown
               d11-d13 (idx 16-18) = operating time in minutes
  0x06 reply:  d4    (idx 9)     = operating (compressor running for this unit)
  0x09 reply:  d3    (idx 8)     = sub mode (normal/warmup/defrost/preheat/standby/off)
               d4    (idx 9)     = stage (idle .. diffuse)
               d5    (idx 10)    = auto sub mode

  On a multi-split only one indoor unit reports the outdoor unit's power and
  energy; the others report 0.
*/
#pragma once

#include <stdint.h>

struct Cn105Extra {
  bool     hasPower   = false;
  uint16_t powerW     = 0;
  bool     hasEnergy  = false;
  double   energyKwh  = 0;
  bool     hasOutdoor = false;
  float    outdoorC   = 0;
  bool     hasRuntime = false;
  uint32_t runtimeMin = 0;
  bool     hasTemp2   = false;
  float    temp2C     = 0;
  bool     hasOperating = false;
  bool     operating  = false;
  bool     hasSubMode = false;
  uint8_t  subMode    = 0;
  uint8_t  stage      = 0;
  uint8_t  autoSubMode = 0;
};

inline const char* cn105SubModeName(uint8_t v) {
  switch (v) {
    case 0x00: return "normal";
    case 0x01: return "warmup";
    case 0x02: return "defrost";
    case 0x04: return "preheat";
    case 0x08: return "standby";
    case 0x10: return "off";
  }
  return nullptr;
}

inline const char* cn105StageName(uint8_t v) {
  static const char* names[] = {"idle", "low", "gentle", "medium", "moderate", "high", "diffuse"};
  return v < 7 ? names[v] : nullptr;
}

inline const char* cn105AutoSubModeName(uint8_t v) {
  switch (v) {
    case 0x00: return "auto_off";
    case 0x01: return "auto_cool";
    case 0x02: return "auto_heat";
    case 0x03: return "auto_leader";
    case 0x40: return "auto_inactive";
    case 0x41: return "auto_idle";
    case 0x43: return "auto_active";
  }
  return nullptr;
}

// Returns the packet type that was parsed (0x03 or 0x06), or 0 if ignored.
inline uint8_t cn105ParseExtra(const uint8_t* p, unsigned int len, Cn105Extra& out) {
  if (len < 22) return 0;
  if (p[0] != 0xfc || p[1] != 0x62 || p[4] != 0x10) return 0;

  // verify checksum over header + 16 data bytes
  uint8_t sum = 0;
  for (int i = 0; i < 21; i++) sum += p[i];
  if ((uint8_t)(0xfc - sum) != p[21]) return 0;

  switch (p[5]) {
    case 0x06:
      out.powerW    = ((uint16_t)p[10] << 8) | p[11];
      out.hasPower  = true;
      out.energyKwh = (((uint16_t)p[12] << 8) | p[13]) / 10.0;
      out.hasEnergy = true;
      out.operating = p[9] != 0;
      out.hasOperating = true;
      return 0x06;

    case 0x03:
      if (p[10] != 0x00) {
        out.outdoorC   = ((int)p[10] - 128) / 2.0f;
        out.hasOutdoor = true;
      }
      if (p[12] != 0x00) {
        out.temp2C   = ((int)p[12] - 128) / 2.0f;
        out.hasTemp2 = true;
      }
      out.runtimeMin = ((uint32_t)p[16] << 16) | ((uint32_t)p[17] << 8) | p[18];
      out.hasRuntime = true;
      return 0x03;

    case 0x09:
      out.subMode     = p[8];
      out.stage       = p[9];
      out.autoSubMode = p[10];
      out.hasSubMode  = true;
      return 0x09;
  }
  return 0;
}
