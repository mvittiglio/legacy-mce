
#ifndef __FLAG_H_
#define __FLAG_H_


/////////////////////////////
// INCLUDES
///////////////////////////////////////
#include <windows.h>



/////////////////////////////
// CLASS DEFINITIONS
///////////////////////////////////////
class Flag
{
  protected:

    //****** protected data

    //Flag
    bool                m_bFlag;

    //Critical section object
    CRITICAL_SECTION   *m_pCriticalSection;



  public:

    //****** public methods

    //Constructors and destructors
                    Flag();
                    ~Flag();

    //Set and reset
    void            Set();
    void            Reset();

    //Query
    bool            IsSet();
};


#endif
