// Push a temperature reading every 5 s and answer reads on demand.
//
// Values are int16, so decimals travel scaled x100: 23.4 °C is sent as 2340.

#include <Meo3.h>

MeoDevice meo;

// Fake sensor, °C x100.
static int16_t readTemperature() {
  return random(2000, 3100);
}

void setup() {
  meo.withModel("Temperature Sensor")
     .withProp(MeoProp::Temperature, nullptr, readTemperature)
     .begin();
}

void loop() {
  meo.loop();

  static unsigned long last = 0;
  if (millis() - last > 5000) {
    last = millis();
    meo.sendNotify(0, readTemperature());
  }
}
