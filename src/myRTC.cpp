
#include <M5Unified.h>
#include <myRTC.h>
#include <WiFi.h>
#include <TimeLib.h>
#include <pretty.h>


#define NTP_TIMEZONE  "EST5EDT,M3.2.0,M11.1.0"

//#define NTP_TIMEZONE  "UTC-8"
#define NTP_SERVER1   "0.pool.ntp.org"
#define NTP_SERVER2   "1.pool.ntp.org"
#define NTP_SERVER3   "2.pool.ntp.org"

// Different versions of the framework have different SNTP header file names and availability.
#if __has_include(<esp_sntp.h>)
    #include <esp_sntp.h>
    #define SNTP_ENABLED 1
#elif __has_include(<sntp.h>)
    #include <sntp.h>
    #define SNTP_ENABLED 1
#endif

#ifndef LINE
#define LINE Serial.printf("%s:%d *** \n", __FUNCTION__, __LINE__)
#endif

static constexpr const char* const dayName[7] = { "Sun", "Mon", "Tue", "Wed", "Thr", "Fri", "Sat" };

tmElements_t te;  //Time elements structure
time_t utcByRTC; // a time stamp

// Define the pin connected to the RTC interrupt (varies by device)
// Core2/CoreInk usually use GPIO 37 or 38 for AXP192

const int RTC_INT_PIN = 37; 
uint32_t RTC_alarmctr;

//-------------------------------------------------------------
void doNothing(void)
{
	RTC_alarmctr++;
}

void (*RTC_callback)(void) = NULL;

void IRAM_ATTR onRtcInterrupt() 
{
  if (RTC_callback) RTC_callback();
  M5.Rtc.clearIRQ(); // ONE SHOT; comment out for retriggerImportant: Clear previous alarm
}

//-------------------------------------------------------------
void setAlarmRelativeHHMMSS(uint8_t hr, uint8_t min, uint8_t sec, void (*usrCB)(void))
{

	if (usrCB)
	{
		// Configure interrupt pin
		pinMode(RTC_INT_PIN, INPUT_PULLUP);
		attachInterrupt(RTC_INT_PIN, onRtcInterrupt, FALLING);
		RTC_callback = usrCB;
	}
	else
	{
		detachInterrupt(RTC_INT_PIN);
		M5.Rtc.clearIRQ(); // Important: Clear previous alarm
		return;
	}
	
	m5::rtc_time_t tmByRTC;

 	M5.Rtc.getTime(&tmByRTC);
	
	Serial.printf("RTC OLD  %02d:%02d:%02d\r\n", 
				tmByRTC.hours, tmByRTC.minutes, tmByRTC.seconds);

	tmByRTC.seconds += sec;
	if (tmByRTC.seconds > 59) 
	{
		tmByRTC.seconds %= 60;
		tmByRTC.minutes++;
	}

	if (tmByRTC.minutes > 59) 
	{
		tmByRTC.minutes %= 60;
		tmByRTC.hours++;
	}

	if (tmByRTC.hours > 23) 
	{
		tmByRTC.hours %= 24;
	}

	Serial.printf("RTC NEW  %02d:%02d:%02d\r\n", 
			      tmByRTC.hours, tmByRTC.minutes, tmByRTC.seconds);


	M5.Rtc.clearIRQ(); // Important: Clear previous alarm
	M5.Rtc.setAlarmIRQ(tmByRTC);
	
	// Turn off power to wake up later
	// M5.Axp.PowerOff(); 
}


void setup_RTC(void) 
{

	if (!M5.Rtc.isEnabled()) 
	{
		Serial.println("RTC not found.");
		for (;;) 
		{
		  vTaskDelay(500);
		}
	}

	Serial.println("RTC found.");

	// It is recommended to set UTC for the RTC and ESP32 internal clocks.
	// setup RTC ( direct setting )
	////                       YYYY  MM  DD      hh  mm  ss
	// M5.Rtc.setDateTime( { { 2021, 12, 31 }, { 12, 34, 56 } } );
	// setup RTC ( NTP auto setting )

	// try 10 times to bring up wifi + ntp.
	int tries;
	for (tries = 0; tries < 10; tries++)
	{
		if (WiFi.status() != WL_CONNECTED)
		{
			WiFi.begin(MY_SSID, MY_SSID_PASSWORD);
		}
		else
		{
			Serial.println("\r\n WiFi Connected.");
			configTzTime(NTP_TIMEZONE, NTP_SERVER1, NTP_SERVER2, NTP_SERVER3);

			Serial.println("\r\n NTP Connected.");
		
			time_t t = time(nullptr) + 1;  // Advance one second.
			while (t > time(nullptr));	   // Synchronization in seconds
			
			break;
			
		}
		delay(500);
	}

	/// USE REAL TIME CLOCK
	
	if (tries == 10)
	{
		Serial.printf(FG_RED "NTP failed ... going to RTC\n" FG_DONE);
		setTime(0);
		
		//for (int i = 0; i < 3; i++)
		{
			m5::rtc_datetime_t tmByRTC = M5.Rtc.getDateTime();
			
			Serial.printf("RTC UTC	:%04d/%02d/%02d (%s)  %02d:%02d:%02d\r\n", 
						tmByRTC.date.year, tmByRTC.date.month, tmByRTC.date.date,
						dayName[tmByRTC.date.weekDay], tmByRTC.time.hours, tmByRTC.time.minutes, tmByRTC.time.seconds);
			
			// take RTC and convert into a "UTC" time
			te.Second = tmByRTC.time.seconds;
			te.Hour = tmByRTC.time.hours;
			te.Minute = tmByRTC.time.minutes;
			te.Day = tmByRTC.date.date;
			te.Month = tmByRTC.date.month;
			te.Year = tmByRTC.date.year - 1970;
			
			utcByRTC =	makeTime(te); 

			time_t sysTime = time(nullptr);

			if (utcByRTC != sysTime)
			{
				// wifi must be missing....
				
				Serial.printf("RTC vs SYSTIME mismatch %d vs %d ... align to RTC\n", utcByRTC, time(nullptr));
				setTime(utcByRTC);
			    setenv("TZ", NTP_TIMEZONE, 1);
				tzset();
				delay(2000);
			}
			
			sysTime = time(nullptr);
			Serial.printf("sysTime time = %d\n", sysTime);
			
			auto tmByESP = gmtime(&sysTime);  // for UTC.
			Serial.printf("ESP32 UTC  :%04d/%02d/%02d (%s)  %02d:%02d:%02d\r\n", 
							tmByESP->tm_year + 1900, tmByESP->tm_mon + 1, tmByESP->tm_mday, 
							dayName[tmByESP->tm_wday], tmByESP->tm_hour, tmByESP->tm_min, tmByESP->tm_sec);
							
			// for local WITH timezone.
			
			auto tmWithTzone = localtime(&sysTime);
	 		Serial.printf("ESP32 wTZ  :%04d/%02d/%02d (%s)  %02d:%02d:%02d  %s\r\n\n", 
							tmWithTzone->tm_year + 1900,tmWithTzone->tm_mon + 1, tmWithTzone->tm_mday, 
							dayName[tmWithTzone->tm_wday], tmWithTzone->tm_hour, tmWithTzone->tm_min, tmWithTzone->tm_sec,
							NTP_TIMEZONE);

			delay(1100);
	    }
	}

	setAlarmRelativeHHMMSS(0,0,30, doNothing);

	show_RTC();
	
}

//---------------------------------------------------------------------------

#include "TimeLib.h"

void show_RTC(void) 
{
	/// USE REAL TIME CLOCK (recommended to always have UTC not local)

	m5::rtc_datetime_t tmByRTC = M5.Rtc.getDateTime();
	
	Serial.printf("RTC UTC  :%04d/%02d/%02d (%s)  %02d:%02d:%02d\r\n", 
				tmByRTC.date.year, tmByRTC.date.month, tmByRTC.date.date,
	            dayName[tmByRTC.date.weekDay], tmByRTC.time.hours, tmByRTC.time.minutes, tmByRTC.time.seconds);

	//----------------------------------------------------------------
	/// USE ESP32 internal tick timer
	// esp32 time contains UTC time (or time from epoch = 0 if not init by NTP)
	
	time_t sysTime = time(nullptr);

	
	sysTime = time(nullptr);
	Serial.printf("sysTime time = %d\n", sysTime);

	auto tmByESP = gmtime(&sysTime);  // for UTC.
	Serial.printf("ESP32 UTC  :%04d/%02d/%02d (%s)  %02d:%02d:%02d\r\n", 
					tmByESP->tm_year + 1900, tmByESP->tm_mon + 1, tmByESP->tm_mday, 
					dayName[tmByESP->tm_wday], tmByESP->tm_hour, tmByESP->tm_min, tmByESP->tm_sec);
					
	//----------------------------------------------------------------

	// for local WITH timezone.
	
	auto tmWithTzone = localtime(&sysTime);
		Serial.printf("ESP32 wTZ  :%04d/%02d/%02d (%s)  %02d:%02d:%02d  %s\r\n\n", 
					tmWithTzone->tm_year + 1900,tmWithTzone->tm_mon + 1, tmWithTzone->tm_mday, 
					dayName[tmWithTzone->tm_wday], tmWithTzone->tm_hour, tmWithTzone->tm_min, tmWithTzone->tm_sec,
					NTP_TIMEZONE);


	Serial.printf("utc epoch %ld \n", time(nullptr));

	// take rtc, put in a unix structure and calc utc
	te.Second = tmWithTzone->tm_sec;
	te.Minute = tmWithTzone->tm_min;
	te.Hour = tmWithTzone->tm_hour;
	te.Day = tmWithTzone->tm_mday;
	te.Month = tmWithTzone->tm_mon + 1;
	te.Year = tmWithTzone->tm_year + 1900  - 1970;

	time_t utc_zoned;
	
	utc_zoned =	makeTime(te); 
	Serial.printf("lcl epoch %ld \n", utc_zoned);


					
}


// test only.
void loop_RTC(void)
{
	Serial.printf("rtc irq hit %d\n", RTC_alarmctr);
}
//-------------------------------------------------------------
