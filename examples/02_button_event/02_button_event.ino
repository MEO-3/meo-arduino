// Send an event to the edge on every button press.
//
// A button is notify-only: each press is an event, so the edge can neither
// read nor write it.

#include <Meo3.h>

const int buttonPin = 4;

MeoDevice meo;

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);
  meo.withModel("Classroom Button")
     .withProp(MeoProp::Button)
     .begin();
}

void loop() {
  meo.loop();

  static int lastButton = HIGH;
  int button = digitalRead(buttonPin);
  if (button == LOW && lastButton == HIGH) {
    meo.sendNotify(0, 1);
  }
  lastButton = button;
}
