#pragma once

#include <MeshCore.h>
#include <Arduino.h>
#include <helpers/NRF52Board.h>

class WioTrackerL1Board : public NRF52BoardDCDC {
protected:
  uint8_t btn_prev_state;
  bool _is_pa_enabled = false;
  KeyValueStore* _prefs = NULL;

  bool setLoRaFemPaGainEnabled(bool enable);

public:
  bool isLoRaFemPaGainEnabled() const { return _is_pa_enabled; }
  WioTrackerL1Board() : NRF52Board("WioTrackerL1_OTA") {}
  void begin();
  void attachDynamicPrefs(KeyValueStore* prefs);
  bool handleCommand(const char* command, uint32_t sender_timestamp, char* reply) override;

#if defined(P_LORA_TX_LED)
  void onBeforeTransmit() override {
    digitalWrite(P_LORA_TX_LED, HIGH);   // turn TX LED on
  }
  void onAfterTransmit() override {
    digitalWrite(P_LORA_TX_LED, LOW);   // turn TX LED off
  }
#endif

  uint16_t getBattMilliVolts() override {
#ifndef WIO_1W_USB_REPORTS_FULL
#define WIO_1W_USB_REPORTS_FULL 1
#endif
#if WIO_1W_USB_REPORTS_FULL
    // On USB/external power, report a full battery. Run with no battery
    // (e.g. on a car USB adapter), the charger keeps probing for one and the
    // VBAT reading swings up and down. Note: this also hides the real level
    // of a battery that is charging. Build with -D WIO_1W_USB_REPORTS_FULL=0
    // to read the real voltage on USB.
    if (isExternalPowered()) return 4200;
#endif
    int adcvalue = 0;
    analogReadResolution(12);
    analogReference(AR_INTERNAL);
    delay(10);
    adcvalue = analogRead(PIN_VBAT_READ);
    return (adcvalue * ADC_MULTIPLIER * AREF_VOLTAGE) / 4.096;
  }

  const char* getManufacturerName() const override {
    return "Seeed Wio Tracker L1";
  }

  void powerOff() override {
    setLoRaFemPaGainEnabled(false);   // turn Off PA
    NRF52Board::powerOff();
  }
};
