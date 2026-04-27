
#include <M5Unified.h>
#include <myRTC.h>
#include <WiFi.h>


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


void setup_RTC(void) 
{

	M5.Display.setRotation(1);
	M5.Display.setTextFont(&fonts::FreeMonoBold9pt7b);
	if (!M5.Rtc.isEnabled()) 
	{
		Serial.println("RTC not found.");
		M5.Display.println("RTC not found.");
		for (;;) 
		{
		  vTaskDelay(500);
		}
	}

	Serial.println("RTC found.");
	M5.Display.println("RTC found.\n");

	// It is recommended to set UTC for the RTC and ESP32 internal clocks.
	// setup RTC ( direct setting )
	////                       YYYY  MM  DD      hh  mm  ss
	// M5.Rtc.setDateTime( { { 2021, 12, 31 }, { 12, 34, 56 } } );
	// setup RTC ( NTP auto setting )

	// try 10 times to bring up wifi + ntp.
	for (int i = 0; i < 10; i++)
	{
		if (WiFi.status() != WL_CONNECTED)
		{
			WiFi.begin(MY_SSID, MY_SSID_PASSWORD);
		}
		else
		{
			Serial.println("\r\n WiFi Connected.");
			M5.Display.print("Connected.");
			configTzTime(NTP_TIMEZONE, NTP_SERVER1, NTP_SERVER2, NTP_SERVER3);

			Serial.println("\r\n NTP Connected.");
		
			time_t t = time(nullptr) + 1;  // Advance one second.
			while (t > time(nullptr));	   // Synchronization in seconds
			
			M5.Rtc.setDateTime(gmtime(&t));  // set hardware.
			break;
			
		}
		delay(500);
	}

	delay(1600);
	M5.Display.clear();
	
	LINE;
	struct tm timeInfo;
	while (!getLocalTime(&timeInfo, 1000));

	
	show_RTC();
	LINE;
	
}

//---------------------------------------------------------------------------

void show_RTC(void) 
{
	for (int i = 0; i < 3; i++)
	{
		M5.Display.setCursor(0, 0);

		/// REAL TIME CLOCK
		
		auto tm_RTC = M5.Rtc.getDateTime();
		
		Serial.printf("RTC   UTC  :%04d/%02d/%02d (%s)  %02d:%02d:%02d\r\n", 
					tm_RTC.date.year, tm_RTC.date.month, tm_RTC.date.date,
		            dayName[tm_RTC.date.weekDay], tm_RTC.time.hours, tm_RTC.time.minutes, tm_RTC.time.seconds);
		            
		M5.Display.printf("RTC   UTC  :%04d/%02d/%02d (%s)  %02d:%02d:%02d", 
							tm_RTC.date.year, tm_RTC.date.month, tm_RTC.date.date,
		                	dayName[tm_RTC.date.weekDay], tm_RTC.time.hours, tm_RTC.time.minutes, tm_RTC.time.seconds);

		/// ESP32 internal timer
		
		auto t = time(nullptr);
		auto tm_lcl = gmtime(&t);  // for UTC.
		Serial.printf("ESP32 UTC  :%04d/%02d/%02d (%s)  %02d:%02d:%02d\r\n", 
						tm_lcl->tm_year + 1900, tm_lcl->tm_mon + 1, tm_lcl->tm_mday, 
						dayName[tm_lcl->tm_wday], tm_lcl->tm_hour, tm_lcl->tm_min, tm_lcl->tm_sec);
						
		M5.Display.setCursor(0, 40);
		
		M5.Display.printf("ESP32 UTC  :%04d/%02d/%02d (%s)  %02d:%02d:%02d", 
							tm_lcl->tm_year + 1900, tm_lcl->tm_mon + 1, tm_lcl->tm_mday, 
							dayName[tm_lcl->tm_wday], tm_lcl->tm_hour, tm_lcl->tm_min, tm_lcl->tm_sec);

		// for local WITH timezone.
		
		auto wTimzone = localtime(&t);
		Serial.printf("ESP32 %s:%04d/%02d/%02d (%s)  %02d:%02d:%02d\r\n", 
						NTP_TIMEZONE, wTimzone->tm_year + 1900,wTimzone->tm_mon + 1, wTimzone->tm_mday, 
						dayName[wTimzone->tm_wday], wTimzone->tm_hour, wTimzone->tm_min, wTimzone->tm_sec);

		M5.Display.setCursor(0, 80);
		
		M5.Display.printf("ESP32 %s:%04d/%02d/%02d (%s)  %02d:%02d:%02d", 
							NTP_TIMEZONE, wTimzone->tm_year + 1900, wTimzone->tm_mon + 1, wTimzone->tm_mday, 
							dayName[wTimzone->tm_wday], wTimzone->tm_hour, wTimzone->tm_min, wTimzone->tm_sec);

		delay(1100);
    }
}
