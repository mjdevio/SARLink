#include <Arduino.h>
#include "target.h"

HeltecV3Board board;

#if defined(P_LORA_SCLK)
  static SPIClass spi;
  CustomSX1262 radio = new Module(8, 14, 12, 13, spi);
#else
  CustomSX1262 radio = new Module(8, 14, 12, 13);
#endif

WRAPPER_CLASS radio_driver(radio, board);

ESP32RTCClock fallback_clock;
AutoDiscoverRTCClock rtc_clock(fallback_clock);

#if ENV_INCLUDE_GPS
  #include <helpers/sensors/MicroNMEALocationProvider.h>
  MicroNMEALocationProvider nmea = MicroNMEALocationProvider(Serial1, &rtc_clock);
  EnvironmentSensorManager sensors = EnvironmentSensorManager(nmea);
#else
  EnvironmentSensorManager sensors;
#endif

bool radio_init() {
  fallback_clock.begin();
  rtc_clock.begin(Wire);
  
#if defined(P_LORA_SCLK)
  spi.begin(P_LORA_SCLK, P_LORA_MISO, P_LORA_MOSI, P_LORA_NSS);
  int state = ((CustomSX1262*) &radio)->std_init(&spi);
  Serial.printf("Radio Init Status: %d\n", state);
  return state == RADIOLIB_ERR_NONE;
#else
  int state = ((CustomSX1262*) &radio)->std_init();
  Serial.printf("Radio Init Status: %d\n", state);
  return state == RADIOLIB_ERR_NONE;
#endif
}

mesh::LocalIdentity radio_new_identity() {
  RadioNoiseListener rng(radio);
  return mesh::LocalIdentity(&rng);  // create new random identity
}

