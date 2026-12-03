// Send an event to the edge on every button press.
//
// The cap has no handlers: the edge can read its last value (1 after the
// first press, 0 before), and a write is rejected as not supported.

#include <Meo3.h>

const int buttonPin = 4;

MeoDevice meo;

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);
  meo.withModel("Classroom Button")
     .withCap(MeoCap::Generic)
     .begin();
}

void loop() {
  meo.loop();

  static int lastButton = HIGH;
  int button = digitalRead(buttonPin);
  if (button == LOW && lastButton == HIGH) {
    meo.sendEvent(0, 1);
  }
  lastButton = button;
}
