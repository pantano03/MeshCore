#pragma once

// Wio Tracker L1 Pro 1W: the SX1262 feeds an external ~1 W PA (enabled by
// LORA_PWR_EN, the "radio.fem.txgain" setting). With the PA on, the TX power
// the user sets (app slider, "set tx N") is treated as the power at the
// antenna port, and is converted here to an SX1262 drive level.
//
// PA gain per SX1262 drive level, from Meshtastic PR #12827 (bench points:
// drive 2/5/9/12 dBm -> 20.1/23.1/26.1/28.1 dBm out; Seeed's datasheet Fig. 7
// reads ~20.5/23.3/27.0/28.8).
//
// Seeed's Wio-SX1262-1W datasheet: drive 12 dBm at most, above 15 "the risk of
// module damage is extremely high". So the drive is capped at 12, which is
// roughly 28-29 dBm (~0.65-0.75 W) at the antenna port. A setting of 29 or 30
// gives that same maximum.

#include <helpers/radiolib/CustomSX1262Wrapper.h>
#include "WioTrackerL1Board.h"

#ifndef WIO_1W_MAX_DRIVE_DBM
#define WIO_1W_MAX_DRIVE_DBM 12
#endif

class WioL1_1W_SX1262Wrapper : public CustomSX1262Wrapper {
  WioTrackerL1Board& _wio_board;
  int8_t _requested_dbm = LORA_TX_POWER;
  int8_t _drive_dbm = LORA_TX_POWER;

  static int8_t paGainAt(int8_t drive) {
    if (drive <= 5) return 18;
    if (drive <= 9) return 17;
    return 16;
  }

public:
  WioL1_1W_SX1262Wrapper(CustomSX1262& radio, WioTrackerL1Board& board)
    : CustomSX1262Wrapper(radio, board), _wio_board(board) { }

  // SX1262 drive level for a wanted output, given the PA state.
  static int8_t driveFor(int8_t wanted_dbm, bool pa_on) {
    if (!pa_on) {
      // no PA gain: the setting is the SX1262 output, as on other boards
      return constrain(wanted_dbm, -9, 22);
    }
    int8_t best = -9;
    for (int8_t d = -9; d <= WIO_1W_MAX_DRIVE_DBM; d++) {
      if (d + paGainAt(d) <= wanted_dbm) best = d;
    }
    return best;
  }

  // Hides RadioLibWrapper::setTxPower (callers use radio_driver, whose static
  // type is WRAPPER_CLASS).
  void setTxPower(int8_t dbm) {
    _requested_dbm = dbm;
    reapplyTxPower();
  }

  // Called again whenever the PA is switched on or off.
  void reapplyTxPower() {
    _drive_dbm = driveFor(_requested_dbm, _wio_board.isLoRaFemPaGainEnabled());
    RadioLibWrapper::setTxPower(_drive_dbm);
  }

  int8_t getRequestedTxPower() const { return _requested_dbm; }
  int8_t getDriveDbm() const { return _drive_dbm; }
  int8_t getEstimatedOutputDbm() const {
    return _wio_board.isLoRaFemPaGainEnabled() ? _drive_dbm + paGainAt(_drive_dbm) : _drive_dbm;
  }
};
