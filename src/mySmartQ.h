#ifndef __mySmartQ
#define __mySmartQ
#include <Arduino.h>
#include <iostream>

#include "myQueue.h"

// REF "google simple c++ template class inheritance"
extern void writeJsonToSD(void);

template <typename Q>
class mySmartQ: public myRingQueue <Q> 
{
    public:
    mySmartQ(uint16_t numElems, char *qName): myRingQueue<Q>(numElems) 
    {
        strncpy(cQname, qName, sizeof(cQname));
    };

    // TIP use this pointer to gain access to base class.
    // normally NOT required but its a templated base class
    // but these functions have no templated aspect in their signature.
    // that requires 'this->blah'

    bool save2File(void)
    {
        JsonDocument doc;
        doc["sensor"] = "gps";
        doc["time"] = 1351824120;
        
        JsonArray data = doc["data"].to<JsonArray>();
        data.add(48.756080);
        data.add(2.302038);
        
        // 2. Open file for writing
        
        File myFile = SD.open("/data.json", FILE_WRITE);
        if (myFile)
        {
        
            // 3. Serialize JSON to file
            if (serializeJson(doc, myFile) == 0) {
                Serial.println(F("Failed to write to file"));
            }
            myFile.close();
            Serial.println(F("JSON saved to SD card"));
        } else
        {
            Serial.println(F("Error opening data.json"));
        }


        this->saveState();
        while (!this->bIsEmpty())
        {
            Q item;
            this->removeItem(item);
            Serial.println(item);
        }

        this->restoreState();
        return true;
    }



    private:
        char cQname[30];
        mySmartQ() { assert(0); }; // too small no name
};
#endif

