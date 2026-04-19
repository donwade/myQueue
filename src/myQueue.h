#include <Arduino.h>
#include <cstdint>
#include <cassert>
#include <iostream>
#include <cstdint>
#include <vector>

#ifndef __SIMPLEQ
#define __SIMPLEQ

#define LINE Serial.printf("%s:%d\n", __FUNCTION__, __LINE__);delay(100);

template <typename T>
class myRingQueue
{
    public:
    	myRingQueue() { assert(0); } // not allowed

    	myRingQueue(uint16_t numElements) : iWrite(0), iRead(0), iCount(0)
    	{
            std::cerr << "creating " << numElements << " of type " << __PRETTY_FUNCTION__ << std::endl;
            numElems = numElements;
            //internal = new T [numElements];  // ()=init to zero... neat
            internal = std::vector<T> (numElements, 0);

    	};

        ~myRingQueue()
        {
        };
        
        bool addItem(T &val)
        {
            if (iCount == numElems )
            {
                 std::cerr << "Q-FULL write = " << write << " read = " << read << std::endl;
                 return false;   // cannot overstrike data waiting to be iRead.
            }


            // TIP the ".at" function in vectors. Pretest index, throw if bad
            // if ok, carry on with the read or write operation as if [index] was used
            // internal.at(99) = 333;  // test for bad index
             internal[iWrite] = val;

            std::cerr << "addItem [" << iWrite << "] = " << val << std::endl;
 
            iWrite++;
            if (iWrite == numElems) iWrite = 0;

            iCount++;

            return true;
        }; 

        uint16_t freeItems(void)
        {
            return (numElems - iCount);
        }

        uint16_t busyItems(void)
        {
            return (iCount);
        }
         
        bool removeItem(T &value)
        {
            if (!iCount)
            {
                std::cerr << "remove ... nothing to read=write (" << read << ")" << std::endl;
                return false;
            }

            value = internal[iRead];

            std::cerr << "removeItem [" << iRead << "] = " << value << std::endl;
     
            iRead  = (iRead + 1) % numElems;
            iCount--;
            
            return true;
        }; 

        bool  getAverage(float &result)
        {
            result = 1234.678;
            if (!iCount) return false;  // nothing in Q
            uint16_t xRead  = iRead;
            uint16_t xWrite = iWrite;

            uint16_t xCount = iCount;
            float temp = 0.0;
            
            while (xCount--)
            {
                temp += (float) internal[xRead];
                xRead++;
                if (xRead == numElems) xRead = 0;
                Serial.printf("xxx %f \n", temp);
            }
            
            temp /= (float) iCount;
            result = temp;
            return true;    
        }

    private:
        uint16_t numElems; 
        uint16_t iWrite;
        uint16_t iRead;
        uint16_t iCount;
        std::vector <T>  internal;

};

#endif //__SIMPLEQ

