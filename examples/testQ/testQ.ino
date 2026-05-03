#include <Arduino.h>
#include <ArduinoJson.h>
#include <SD.h>
#include <iostream>

#include "_m5Core2-only.h"
#include "_viewController.h"

#include <mySmartQ.h>
#include <myRTC.h>

#define QSIZE 5

void setup(void)
{
    Serial.begin(921600);
    _setup_M5();
    
    delay(3000);
    _setup_SD();
    
	setup_RTC();

    Serial.printf("hi don\n");
    delay(2000);
    writeJsonToSD();
    Serial.printf("done\n");

	mySmartQ<int> testQ(QSIZE, "HELLO");

	int i= 69;
	int j = 0;
	int k;
	
	uint16_t roll = 0;

	for (k = 30; k < 50; k++)	// do 80 writes in flight mode
	{
		testQ.flightRecorder(k); 
		//Serial.printf("k = %d \n", k);
	}

	int peak;
	k--;  				 // last value written into q
	testQ.peek(peak);    // should be QSIZE less than what was last written
	std::cerr << "flight recorder peek = " << peak << " last wrote =" << k << std::endl;
	assert( peak == (k - QSIZE + 1));  // 


	testQ.flush();
	bool bPass = true;
	
	while (bPass)
	{
		bPass = testQ.addItem(++i);
	}

	testQ.peek(k);    // what is first item we put in?
	std::cerr << "found " << k << std::endl;
	delay(4000);
	
	assert(k == 70);
	
	assert(testQ.bIsFull());
	Serial.printf("num items in Q = %d\n", testQ.numItemsInQ());

	testQ.save2File();


	float avg;
	testQ.getAverage(avg);
	Serial.printf("avg found = %f for %d items \n", avg, testQ.numItemsInQ());
	
	Serial.println("start reading");

	Serial.println ("removing 3 items");
	
	// remove just 3 items.
	bPass = true;
	for(j = 1; testQ.removeItem(i) && j< 3; j++) {};

	assert(testQ.bIsFull() == false);
	assert(testQ.bIsEmpty() == false);
	Serial.printf("num items in Q = %d\n", testQ.numItemsInQ());

	// add 10 items, but we only have 3 spaces open
	// only 3 items should be seen as added then.
	
	for(j = 1; testQ.addItem(j) && j< 10; j++) {};

	assert(testQ.bIsFull() == true);
	assert(testQ.bIsEmpty() == false);
	Serial.printf("num items in Q = %d\n", testQ.numItemsInQ());
	
	Serial.println("i'm done");
	
}

void loop(void)
{
    delay(1000);
    loop_RTC();
}
