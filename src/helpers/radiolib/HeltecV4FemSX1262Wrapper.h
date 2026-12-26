#pragma once

// Heltec WiFi LoRa 32 V4 (V4.2 GC1109 FEM, V4.3 / V4.3.1 KCT8103L FEM, R2 and R8):
// the SX1262 feeds a front-end module with a ~7-13 dB PA. Stock MeshCore sends the
// TX power setting straight to the SX1262, so "set tx 22" drives the FEM far into
// compression, and the setting has nothing to do with the power at the antenna.
//
// With this wrapper the TX power setting (app slider, "set tx N") is the wanted
// power at the antenna port, in dBm, and is converted to an SX1262 drive level
// with the FEM's gain curve. Gain per SX1262 drive level 0..21 dBm, from
// Meshtastic (src/mesh/LoRaFEMInterface.cpp, measured by Heltec):
//   GC1109   (V4.2): 11 dB up to 15 dBm drive, compresses to 7 dB at 21 -> ~28 dBm max
//   KCT8103L (V4.3): 13 dB up to 13 dBm drive, compresses to 7 dB at 21 -> ~28 dBm max
//
// Heltec rates the high-power V4.3 at 28 +/- 1 dBm, and the curves are flat at
// 28 dBm from 17 dBm drive up. So 28 is the top setting (MAX_LORA_TX_POWER), and
// the wrapper always uses the lowest drive that reaches the wanted power: 28 ->
// drive 17, not 21, so the FEM is not pushed further into compression (less heat
// and current for no gain). A setting above the curve's top is treated as 28.
// The SAW filter option sits at U10, in the receive path before the LNA, so it does
// not reduce transmit power.
//
// -D HELTEC_V4_MAX_DRIVE_DBM=N caps the drive (default 21, as in Meshtastic;
// with the curves above it is never reached). With no FEM detected the setting is passed through as before.

#include <helpers/radiolib/CustomSX1262Wrapper.h>

#ifndef HELTEC_V4_MAX_DRIVE_DBM
#define HELTEC_V4_MAX_DRIVE_DBM 21
#endif

template <class BOARD>
class HeltecV4FemSX1262Wrapper : public CustomSX1262Wrapper {
  BOARD& _hv4_board;
  int8_t _requested_dbm = LORA_TX_POWER;
  int8_t _drive_dbm = LORA_TX_POWER;

  static int8_t gainAt(LoRaFEMType fem, int8_t drive) {
    static const int8_t gc1109[22]   = {11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,10,10, 9, 9, 8, 7};
    static const int8_t kct8103l[22] = {13,13,13,13,13,13,13,13,13,13,13,13,13,13,12,12,11,11,10, 9, 8, 7};
    const int8_t* t;
    if (fem == GC1109_PA) t = gc1109;
    else if (fem == KCT8103L_PA) t = kct8103l;
    else return 0;
    if (drive < 0) drive = 0;
    if (drive > 21) drive = 21;
    return t[drive];
  }

public:
  HeltecV4FemSX1262Wrapper(CustomSX1262& radio, BOARD& board)
    : CustomSX1262Wrapper(radio, board), _hv4_board(board) { }

  LoRaFEMType femType() const { return _hv4_board.loRaFEMControl.getFEMType(); }

  static bool hasPa(LoRaFEMType fem) { return fem == GC1109_PA || fem == KCT8103L_PA; }

  // SX1262 drive level for a wanted output at the antenna port.
  static int8_t driveFor(int8_t wanted_dbm, LoRaFEMType fem) {
    if (!hasPa(fem)) return constrain(wanted_dbm, -9, 22);

    int8_t max_out = -128;
    for (int8_t d = 0; d <= HELTEC_V4_MAX_DRIVE_DBM; d++) {
      int8_t out = d + gainAt(fem, d);
      if (out > max_out) max_out = out;
    }
    if (wanted_dbm > max_out) wanted_dbm = max_out;   // above the curve's top (28): same as asking for the top

    // lowest drive giving the highest output not above the wanted power
    int8_t best = -9, best_out = -128;
    for (int8_t d = -9; d <= HELTEC_V4_MAX_DRIVE_DBM; d++) {
      int8_t out = d + gainAt(fem, d);
      if (out <= wanted_dbm && out > best_out) { best = d; best_out = out; }
    }
    return best;
  }

  // Hides RadioLibWrapper::setTxPower (callers use radio_driver, whose static
  // type is WRAPPER_CLASS).
  void setTxPower(int8_t dbm) {
    _requested_dbm = dbm;
    _drive_dbm = driveFor(dbm, femType());
    RadioLibWrapper::setTxPower(_drive_dbm);
  }

  int8_t getRequestedTxPower() const { return _requested_dbm; }
  int8_t getDriveDbm() const { return _drive_dbm; }
  int8_t getEstimatedOutputDbm() const { return _drive_dbm + gainAt(femType(), _drive_dbm); }

  void describePa(char* reply) const {
    LoRaFEMType fem = femType();
    sprintf(reply, "> fem %s, tx setting %d, sx1262 drive %d, est. output %d dBm",
            fem == KCT8103L_PA ? "KCT8103L (V4.3)" : fem == GC1109_PA ? "GC1109 (V4.2)" : "none",
            (int)_requested_dbm, (int)_drive_dbm, (int)getEstimatedOutputDbm());
  }
};
