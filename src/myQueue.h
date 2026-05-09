#include <Arduino.h>
#include <cstdint>
#include <cassert>
#include <iostream>
#include <cstdint>
#include <vector>

#ifndef __SIMPLEQ
#define __SIMPLEQ

// TIP lesson learned. Templates in H file? Forget to return value and it WILL crash

//---------------------------------------------------------------------------
#define DISABLED_IRQs 0  // 0 = IRQ/callbacks allowed


#define USE_INLINE
#ifdef USE_INLINE
    #define INLINE inline
#else
    #define INLINE
#endif

extern portMUX_TYPE myMux;

#ifndef LINE
#define LINE Serial.printf("%s:%d\n", __FUNCTION__, __LINE__);delay(100);
#endif


//	TIP https://esp32.com/viewtopic.php?t=5644#:~:text=Re:%20How%20to%20know%20if%20inside%20interrupt%20?&text=Yes%2C%20there's%20a%20FreeRTOS%20function%20called%20xPortInIsrContext(),the%20calling%20CPU%20is%20inside%20an%20ISR.
INLINE void LOCK()
{
    if(!DISABLED_IRQs)
    {
        xPortInIsrContext() ? portENTER_CRITICAL_ISR(&myMux): portENTER_CRITICAL(&myMux);
    }
    else
    {
        //std::cerr << "LOCK" << std::endl;
    }
}

INLINE void UNLOCK()
{
    if (!DISABLED_IRQs) 
    {
        xPortInIsrContext() ? portEXIT_CRITICAL_ISR(&myMux) : portEXIT_CRITICAL(&myMux);
    }
    else
    {
        //std::cerr << "UNLOCK" << std::endl;
    }
}


// NOTE : must use {} to ensure the return is executed !!!
#define RETURN(...) {UNLOCK(); return __VA_ARGS__; }

//---------------------------------------------------------------------------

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
            std::vector <T> internal;// (numElements, 0);

    	};

        ~myRingQueue()
        {
        };

        bool flightRecorder(T input) // always writes, old is overstruck
        {
            LOCK();
            T *val = new T (input);
            
            

            //if (iCount == numElems )
            //{
            //     if (DISABLED_IRQs) std::cerr << "Q-FULL write = " << write << " read = " << read << std::endl;
            //     RETURN (false);   // cannot overstrike data waiting to be iRead.
            //}


            // TIP the ".at" function in vectors. Pretest index, throw if bad
            // if ok, carry on with the read or write operation as if [index] was used
            // internal.at(99) = 333;  // test for bad index
            
            internal.at(iWrite) = *val;

            if (DISABLED_IRQs)
            {
                std::cerr << "addItem [ w=" << iWrite  << " ] = " << val << std::endl;
            }

            inc(iWrite);


            if (++iCount > numElems) 
            {
                //writer has just overstruck reader.
                //move reader by one to denote overstruck/never-read
                inc(iRead);

                if (DISABLED_IRQs)
                {
                    std::cerr << "\tread moves [r=" << iRead  << "] = " << internal[iRead]  << std::endl;
                }
                iCount--;   // freeze count
            }

            if (DISABLED_IRQs)
            {
                std::cerr << "iCount =" << iCount << std::endl;
            }

            if (DISABLED_IRQs)
            {
                std::cerr << " w=" << iWrite  << "  r="<< iRead << std::endl;
                std::cerr << std::endl;
            }
 
            RETURN (true);
        }; 
        

        void flush(void)
        {
            LOCK;
            iCount = iRead = iWrite = 0;
            UNLOCK;
        }

        bool addItem(T &val)
        {
            LOCK();
            if (iCount == numElems )
            {
                 if (DISABLED_IRQs) std::cerr << "Q-FULL write = " << write << " read = " << read << std::endl;
                 RETURN (false);   // cannot overstrike data waiting to be iRead.
            }


            // TIP the ".at" function in vectors. Pretest index, throw if bad
            // if ok, carry on with the read or write operation as if [index] was used
            // internal.at(99) = 333;  // test for bad index
             internal[iWrite] = val;

            if (DISABLED_IRQs) std::cerr << "addItem [" << iWrite << "] = " << val << std::endl;
 
            inc(iWrite);
            iCount++;

            RETURN (true);
        }; 

        uint16_t numItemsAvail(void)
        {
            return (numElems - iCount);
        }

        uint16_t numItemsInQ(void)
        {
            return (iCount);
        }

        inline bool bIsEmpty()
        {   
            return !iCount;
        }     

        inline bool bIsFull()
        {
            return (iCount == numElems);
        } 
         

        inline bool peek(T &item)
        {
            LOCK();
            if (!iCount) RETURN(false);
            item = internal[iRead];
            RETURN(true);
        }

        bool removeItem(T &value)
        {
            LOCK();
            if (!iCount)
            {
                if (DISABLED_IRQs)  std::cerr << "remove ... nothing to read=write (" << read << ")" << std::endl;
                RETURN(false);
            }

            value = internal[iRead];

            if (DISABLED_IRQs) std::cerr << "removeItem [" << iRead << "] = " << value << std::endl;

            inc(iRead);     
            iCount--;
            
            RETURN(true);
        }; 

        bool  getAverage(float &result)
        {
            LOCK();
            result = 1234.678;
            if (!iCount) RETURN(false);  // nothing in Q
            uint16_t xRead  = iRead;
            uint16_t xWrite = iWrite;

            uint16_t xCount = iCount;
            float temp = 0.0;
            
            while (xCount--)
            {
                temp += (float) internal[xRead];
                inc(xRead);
                //Serial.printf("xxx %f \n", temp);
            }
            
            temp /= (float) iCount;
            result = temp;
            RETURN(true);    
        }

        bool saveState(void)
        {
            xWrite  = iWrite;
            xRead   = iRead;
            xCount  = iCount;
            return true;
        }

        bool restoreState(void)
        {
            iWrite  = xWrite;
            iRead   = xRead;
            iCount  = xCount;
            return true;    
        }


        private:

        inline uint16_t inc(uint16_t &foo)
        {
            //tested and correct.
            foo < (numElems-1) ? foo++ : foo = 0; 
            return foo;
        }


        uint16_t numElems; 
        uint16_t iWrite;
        uint16_t iRead;
        uint16_t iCount;

        // used for save and restore state.
        uint16_t xWrite;
        uint16_t xRead;
        uint16_t xCount;
        std::vector <T>  internal;

};

#endif //__SIMPLEQ

