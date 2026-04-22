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

	int k;
	test.peek(k);    // what is first item we put in?
	std::cerr << "found " << k << std::endl;
	delay(4000);
	
	assert(k == 70);
	
	assert(test.bIsFull() == 1);
	Serial.printf("num items in Q = %d\n", test.numItemsInQ());

	float avg;
	test.getAverage(avg);
	Serial.printf("avg found = %f for %d items \n", avg, test.numItemsInQ());
	
	Serial.println("start reading");

	Serial.println ("removing 3 items");
	
	// remove just 3 items.
	bPass = true;
	for(j = 1; test.removeItem(i) && j< 3; j++) {};

	assert(test.bIsFull() == false);
	assert(test.bIsEmpty() == false);
	Serial.printf("num items in Q = %d\n", test.numItemsInQ());

	// add 10 items, but we only have 3 spaces open
	// only 3 items should be seen as added then.
	
	for(j = 1; test.addItem(j) && j< 10; j++) {};

	assert(test.bIsFull() == true);
	assert(test.bIsEmpty() == false);
	Serial.printf("num items in Q = %d\n", test.numItemsInQ());
	
	Serial.println("i'm done");
	
}

void loop(void)
{
    while(true) delay(1000);
}
