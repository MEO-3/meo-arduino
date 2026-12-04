// Control the built-in LED from the edge.
//
// Declares a switch property and drives LED_BUILTIN with it. The edge writes
// it over MQTT on meo/v1/device/<deviceId>/req and waits for this device's reply:
//
//   {"seq":1,"op":2,"prop":0,"value":1}
//
// value 0 turns the LED off, non-zero on. "op":1 reads the last value.
// deviceId is the device's Wi-Fi MAC, lowercase hex without separators.
//
// On first boot the device is unprovisioned and advertises over BLE; provision
// it from the edge before sending commands. To skip provisioning while
// developing, uncomment the withWifi()/withBroker() calls below.

#include <Arduino.h>
#include <Meo3.h>

#define LED_BUILTIN 8

MeoDevice meo;

// Switch write handler. Returning false replies MEO_ERR_HANDLE_FAILED to the
// edge; here the write always succeeds.
static bool handleLed(int16_t value) {
    digitalWrite(LED_BUILTIN, value ? LOW : HIGH);
    Serial.printf("[LED] %s\n", value ? "on" : "off");
    return true;
}

void setup()
{
    Serial.begin(115200);
    delay(500); // let USB CDC enumerate before the first print

    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);


    // Declare the property before begin(): the edge reads the declarations off
    // the BLE device info characteristic while provisioning.
    meo.withModel("MEO LED Demo")
        .withProp(MeoProp::Switch, handleLed);

    // Development shortcut — bypasses BLE provisioning:
    // meo.withWifi("your-ssid", "your-password")
    //     .withBroker("192.168.1.10", 1883);

    if (!meo.begin())
    {
        Serial.println("[ERROR] begin() failed - halting");
        while (true)
        {
            delay(1000);
        }
    }

    Serial.println(meo.isProvisioned()
                       ? "[INFO] Provisioned - waiting for commands"
                       : "[INFO] Not provisioned - BLE advertising");
}

void loop()
{
    meo.loop();
}
