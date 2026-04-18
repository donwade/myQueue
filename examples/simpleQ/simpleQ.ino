#include <Arduino.h>
#include <ArduinoJson.h>
#include <SD.h>

#include "_m5Core2-only.h"
#include "_viewController.h"

#include <myQueue.h>
#include <JsonIO.h>


void setup(void)
{
    Serial.begin(921600);
    _setup_M5();
    delay(3000);
    _setup_SD();

    Serial.printf("hi don\n");
    delay(2000);
    writeJsonToSD();
    Serial.printf("done\n");

}

void loop(void)
{
    delay(-1);
}
