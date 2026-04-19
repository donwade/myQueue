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

	myRingQueue<int> test(5);

	int i= 69;
	int j;

	bool bPass = true;
	
	while (bPass)
	{
		bPass = test.addItem(++i);
	}

	float avg;
	test.getAverage(avg);
	Serial.printf("avg= %f\n", avg);
	
	Serial.println("start reading");

	// remove just 3 items.
	bPass = true;
	for(j = 1; test.removeItem(i) && j< 3; j++) {};

	// add 10 items, but we only have 3 spaces open
	for(j = 1; test.addItem(j) && j< 10; j++) {};
	
	Serial.println("i'm done");
	
}

void loop(void)
{
    while(true) delay(1000);
}
