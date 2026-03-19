
#ifndef __SETTINGS_H_
#define __SETTINGS_H_

/////////////////////////////
// INCLUDES
///////////////////////////////////////
#include <windows.h>
#include <vector>
#include <string>

using namespace std;


#define COLOR_TINT_RED      0
#define COLOR_TINT_GREEN    1
#define COLOR_TINT_BLUE     2

#define MAJOR_VERSION       1
#define MINOR_VERSION       60


/////////////////////////////
// MESSAGE CONSTANTS
///////////////////////////////////////
#define MESSAGE_SHOW_WAIT       5
#define MESSAGE_DISPLACE_ROWS   1


/////////////////////////////
// CLASS DEFINITIONS
///////////////////////////////////////
class Settings
{
  public:

    //****** public data

    DWORD                       m_iDelay;
    DWORD                       m_iFlipVert;
    DWORD                       m_iFlipHorz;
    DWORD                       m_iLogFile;
    DWORD                       m_iColorTint;
    DWORD                       m_iCycleColors;
    DWORD                       m_iCycleTime;
    DWORD                       m_iDisplaceX;
    DWORD                       m_iDisplaceY;
	DWORD                       m_iKeepRes;
    DWORD                       m_iWinNTFix;
    DWORD                       m_iUseMessages;
    string                      m_strMessageFile;
    DWORD                       m_iMessageDisplay;
    DWORD                       m_iMessageDensity;
    DWORD                       m_iMessageRandom;
    DWORD                       m_iIgnoreMouse;
    DWORD                       m_iIgnoreKeyboard;
    DWORD                       m_iUsePasswd;
	DWORD						m_iCodeTrace;
	DWORD						m_iCodeTraceDensity;


    //****** public methods

    //Constructors and destructors

                    Settings();
                    ~Settings();

    //Read/write settings to registry
    bool            Read();
    bool            Write();

    //Specific log query
    bool            IsLogEnabled();

    //Specific password query
    bool            IsPasswdEnabled();

	//Write to log
	void            ToLog();
};



#endif
