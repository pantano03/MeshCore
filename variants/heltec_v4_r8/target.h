#pragma once

#define RADIOLIB_STATIC_ONLY 1
#include <RadioLib.h>
#include <HeltecV4R8Board.h>
#include <helpers/AutoDiscoverRTCClock.h>
#include <helpers/SensorManager.h>
#include <helpers/radiolib/CustomSX1262Wrapper.h>
#include <helpers/radiolib/HeltecV4FemSX1262Wrapper.h>
typedef HeltecV4FemSX1262Wrapper<HeltecV4R8Board> HeltecV4Wrapper;
#include <helpers/radiolib/RadioLibWrappers.h>
#include <helpers/sensors/EnvironmentSensorManager.h>
#ifdef DISPLAY_CLASS
  #ifdef HELTEC_V4_R8_OLED
    #include <helpers/ui/SSD1306Display.h>
  #elif defined(HELTEC_V4_R8_TFT)
    #include <helpers/ui/ST7789LCDDisplay.h>
  #endif
  #include <helpers/ui/MomentaryButton.h>
  #include <UITask.h>
#endif

extern HeltecV4R8Board board;
extern WRAPPER_CLASS radio_driver;
extern AutoDiscoverRTCClock rtc_clock;
extern EnvironmentSensorManager sensors;

#ifdef DISPLAY_CLASS
  extern DISPLAY_CLASS display;
  extern MomentaryButton user_btn;
  extern UITask ui_task;
#endif

bool radio_init();
mesh::LocalIdentity radio_new_identity();
