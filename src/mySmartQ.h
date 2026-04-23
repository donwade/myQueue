#ifndef __mySmartQ
#define __mySmartQ
#include <Arduino.h>
#include "myQueue.h"

// REF "google simple c++ template class inheritance"
extern void writeJsonToSD(void);

template <typename T>
class mySmartQ: public myRingQueue <T> 
{
    public:
    mySmartQ(uint16_t numElems, char *qName): myRingQueue<T>(numElems) 
    {
        strncpy(cQname, qName, sizeof(cQname));
    };

    private:
        char cQname[30];
        mySmartQ() { assert(0); }; // too small no name
};
#endif

