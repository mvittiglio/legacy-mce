
/////////////////////////////
// INCLUDES
///////////////////////////////////////
#include "settings.h"
#include "ddwrap.h"
#include "log.h"


/////////////////////////////
// LOCAL FUNCTIONS
///////////////////////////////////////
char *GUIDToString( GUID *guid );
bool SetRegVal( HKEY hkKey, char *pszValueName, DWORD dwValue );
bool QueryRegVal( HKEY hkKey, char *pszValueName, DWORD *pdwValue );
bool SetRegStringVal( HKEY hkKey, char *pszValueName, string strValue );
bool QueryRegStringVal( HKEY hkKey, char *pszValueName, string *pstrValue );
HKEY CreateSubKey( HKEY hkMain, char *pszName );


/////////////////////////////
// GLOBAL DATA
///////////////////////////////////////
char szMainKey[]               = "Software\\ChaosSoft\\Matrix Code Emulator\0";
char szWidthKey[]              = "Width\0";
char szHeightKey[]             = "Height\0";
char szBPPKey[]                = "BPP\0";
char szDensityKey[]            = "Density\0";
char szHighlightDensityKey[]   = "HighlightDensity\0";
char szSpeedKey[]              = "Speed\0";
char szFlipHorzKey[]           = "FlipGlyphsHorz\0";
char szFlipVertKey[]           = "FlipGlyphsVert\0";
char szLogKey[]                = "Log\0";
char szTintKey[]               = "Tint\0";
char szColorCycleKey[]         = "ColorCycle\0";
char szColorCycleTimeKey[]     = "ColorCycleTime\0";
char szDisplaceXKey[]          = "DisplaceX\0";
char szDisplaceYKey[]          = "DisplaceY\0";
char szKeepResKey[]            = "KeepRes\0";
char szWinNTFixKey[]           = "WinNTFix\0";
char szUseMessagesKey[]        = "UseMessages\0";
char szMessageFileKey[]        = "MessageFile\0";
char szMessageDisplayKey[]     = "MessageDisplay\0";
char szMessageDensityKey[]     = "MessageDensity\0";
char szMessageRandomKey[]      = "MessageRandom\0";
char szIgnoreMouseKey[]        = "IgnoreMouse\0";
char szIgnoreKeyboardKey[]     = "IgnoreKeyboard\0";
char szCodeTraceKey[]          = "CodeTrace\0";
char szCodeTraceDensityKey[]   = "CodeTraceDensity\0";



/////////////////////////////
// Settings Constructor
// ********************
//
// PURPOSE: Initialize variables to default value, allocate memory
// RETURNS: N/A
///////////////////////////////////////////////////////////////
Settings::Settings()
{
  m_iDelay              = 30;
  m_iColorTint          = COLOR_TINT_GREEN;
  m_iKeepRes            = 0;
  m_iWinNTFix           = 0;
  m_iUseMessages        = 1;
  m_iMessageDisplay     = 4;
  m_iMessageDensity     = 15;
  m_iMessageRandom      = 1;
  m_iIgnoreMouse        = 0;
  m_iIgnoreKeyboard     = 0;
  m_iUsePasswd          = 0;
  m_iCodeTrace          = 0;
  m_iCodeTraceDensity   = 30;
}

/////////////////////////////
// Settings Destructor
// *******************
//
// PURPOSE: Deallocate memory
// RETURNS: N/A
///////////////////////////////////////////////////////////////
Settings::~Settings()
{
}

/////////////////////////////
// Settings::IsLogEnabled
// **********************
//
// PURPOSE: Read log setting from registry
// RETURNS: true if log enabled, false otherwise
///////////////////////////////////////////////////////////////
bool Settings::IsLogEnabled()
{
  HKEY hkMain;
  DWORD dwDisp;

  //Open HKEY_CURRENT_USER\Software
  if(ERROR_SUCCESS != RegCreateKeyEx(	HKEY_CURRENT_USER,
                                      szMainKey,
                                      0,
                                      "",
                                      REG_OPTION_NON_VOLATILE,
                                      KEY_ALL_ACCESS,
                                      NULL,
                                      &hkMain,
                                      &dwDisp))
  {
    Log( "[Settings::IsLogEnabled] Unable to open/create main software registry key" );
    return true;
  }

  if( !QueryRegVal( hkMain, szLogKey, &m_iLogFile ) )
  {
    m_iLogFile = 0;

    if( !SetRegVal( hkMain, szLogKey, m_iLogFile ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::IsLogEnabled] Unable to create log flag value" );

      return true;
    }
  }

  RegCloseKey( hkMain );

  return( ( m_iLogFile ) ? true : false );
}

/////////////////////////////
// Settings::IsPasswdEnabled
// **********************
//
// PURPOSE: Read password setting from registry
// RETURNS: true if log enabled, false otherwise
///////////////////////////////////////////////////////////////
bool Settings::IsPasswdEnabled()
{
  HKEY hkMain;
  DWORD dwDisp;

  m_iUsePasswd = 0;

  //Open HKEY_CURRENT_USER\Software
  if(ERROR_SUCCESS != RegCreateKeyEx(	HKEY_CURRENT_USER,
                                      "Control Panel\\Desktop",
                                      0,
                                      "",
                                      REG_OPTION_NON_VOLATILE,
                                      KEY_ALL_ACCESS,
                                      NULL,
                                      &hkMain,
                                      &dwDisp))
  {
    Log( "[Settings::IsPasswdEnabled] Unable to open/create main software registry key" );
    return true;
  }

  if( !QueryRegVal( hkMain, "ScreenSaveUsePassword", &m_iUsePasswd ) )
  {
	string strVal = "";

    if( !QueryRegStringVal( hkMain, "ScreenSaverIsSecure", &strVal ) )
      Log( "[Settings::IsPasswdEnabled] Unable to query passwd flag value" );
	else
	  m_iUsePasswd = atoi( strVal.c_str() );
  }

  RegCloseKey( hkMain );

  return( ( m_iUsePasswd ) ? true : false );
}

/////////////////////////////
// Settings::Read
// **************
//
// PURPOSE: Read settings from registry
// RETURNS: true if successful, false otherwise
///////////////////////////////////////////////////////////////
bool Settings::Read()
{
  //Read 'global' settings affecting all screens
  HKEY hkMain;
  HKEY hkGUID;
  DWORD dwDisp;

  //Open HKEY_CURRENT_USER\Software
  if(ERROR_SUCCESS != RegCreateKeyEx(	HKEY_CURRENT_USER,
                                      szMainKey,
                                      0,
                                      "",
                                      REG_OPTION_NON_VOLATILE,
                                      KEY_ALL_ACCESS,
                                      NULL,
                                      &hkMain,
                                      &dwDisp))
  {
    Log( "[Settings::Read] Unable to open/create main software registry key" );
    return false;
  }

  //Set default values
  m_iDelay          = 30;
  m_iFlipVert       = 0;
  m_iFlipHorz       = 0;
  m_iLogFile        = 0;
  m_iColorTint      = COLOR_TINT_GREEN;
  m_iCycleColors    = 0;
  m_iCycleTime      = 60;
  m_iDisplaceX      = 0;
  m_iDisplaceY      = 0;
  m_iWinNTFix           = 0;
  m_iUseMessages        = 1;
  m_iMessageDisplay     = 4;
  m_iMessageDensity     = 15;
  m_iMessageRandom      = 1;
  m_iIgnoreMouse        = 0;
  m_iIgnoreKeyboard     = 0;
  m_iCodeTrace          = 0;
  m_iCodeTraceDensity   = 30;


  if( !QueryRegVal( hkMain, szSpeedKey, &m_iDelay ) )
  {
    if( !SetRegVal( hkMain, szSpeedKey, m_iDelay ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create speed value" );

      return false;
    }
  }

  if( !QueryRegVal( hkMain, szFlipHorzKey, &m_iFlipHorz ) )
  {
    if( !SetRegVal( hkMain, szFlipHorzKey, m_iFlipHorz ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create horizontal flipping value" );

      return false;
    }
  }
  
  if( !QueryRegVal( hkMain, szFlipVertKey, &m_iFlipVert ) )
  {
    if( !SetRegVal( hkMain, szFlipVertKey, m_iFlipVert ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create vertical flipping value" );

      return false;
    }
  }
  
  if( !QueryRegVal( hkMain, szLogKey, &m_iLogFile ) )
  {
    if( !SetRegVal( hkMain, szLogKey, m_iLogFile ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create log flag value" );

      return false;
    }
  }
  
  if( !QueryRegVal( hkMain, szTintKey, &m_iColorTint ) )
  {
    if( !SetRegVal( hkMain, szTintKey, m_iColorTint ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create tint value" );

      return false;
    }
  }

  if( !QueryRegVal( hkMain, szColorCycleKey, &m_iCycleColors ) )
  {
    if( !SetRegVal( hkMain, szColorCycleKey, m_iCycleColors ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create color cycle value" );

      return false;
    }
  }
  
  if( !QueryRegVal( hkMain, szColorCycleTimeKey, &m_iCycleTime ) )
  {
    if( !SetRegVal( hkMain, szColorCycleTimeKey, m_iCycleTime ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create color cycle time value" );

      return false;
    }
  }
  
  if( !QueryRegVal( hkMain, szDisplaceXKey, &m_iDisplaceX ) )
  {
    if( !SetRegVal( hkMain, szDisplaceXKey, m_iDisplaceX ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create x displace value" );

      return false;
    }
  }

  if( !QueryRegVal( hkMain, szDisplaceYKey, &m_iDisplaceY ) )
  {
    if( !SetRegVal( hkMain, szDisplaceYKey, m_iDisplaceY ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create y displace value" );

      return false;
    }
  }

  if( !QueryRegVal( hkMain, szKeepResKey, &m_iKeepRes ) )
  {
    if( !SetRegVal( hkMain, szKeepResKey, m_iKeepRes ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create keep resolution flag value" );

      return false;
    }
  }

  if( !QueryRegVal( hkMain, szWinNTFixKey, &m_iWinNTFix ) )
  {
    if( !SetRegVal( hkMain, szWinNTFixKey, m_iWinNTFix ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create WinNT fix flag value" );

      return false;
    }
  }

  if( !QueryRegVal( hkMain, szUseMessagesKey, &m_iUseMessages ) )
  {
    if( !SetRegVal( hkMain, szUseMessagesKey, m_iUseMessages ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create use message flag value" );

      return false;
    }
  }

  if( !QueryRegStringVal( hkMain, szMessageFileKey, &m_strMessageFile ) )
  {
    if( !SetRegStringVal( hkMain, szMessageFileKey, "none" ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create message filename value" );

      return false;
    }
  }

  if( !QueryRegVal( hkMain, szMessageDisplayKey, &m_iMessageDisplay ) )
  {
    if( !SetRegVal( hkMain, szMessageDisplayKey, m_iMessageDisplay ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create message display value" );

      return false;
    }
  }

  if( !QueryRegVal( hkMain, szMessageDensityKey, &m_iMessageDensity ) )
  {
    if( !SetRegVal( hkMain, szMessageDensityKey, m_iMessageDensity ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create message density value" );

      return false;
    }
  }

  if( !QueryRegVal( hkMain, szMessageRandomKey, &m_iMessageRandom ) )
  {
    if( !SetRegVal( hkMain, szMessageRandomKey, m_iMessageRandom ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create message random value" );

      return false;
    }
  }

  if( !QueryRegVal( hkMain, szIgnoreMouseKey, &m_iIgnoreMouse ) )
  {
    if( !SetRegVal( hkMain, szIgnoreMouseKey, m_iIgnoreMouse ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create ignore mouse flag value" );

      return false;
    }
  }
/*
  if( !QueryRegVal( hkMain, szIgnoreKeyboardKey, &m_iIgnoreKeyboard ) )
  {
    if( !SetRegVal( hkMain, szIgnoreKeyboardKey, m_iIgnoreKeyboard ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create ignore mouse flag value" );

      return false;
    }
  }
*/
  if( !QueryRegVal( hkMain, szCodeTraceKey, &m_iCodeTrace ) )
  {
    if( !SetRegVal( hkMain, szCodeTraceKey, m_iCodeTrace ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create code trace value" );

      return false;
    }
  }

  if( !QueryRegVal( hkMain, szCodeTraceDensityKey, &m_iCodeTraceDensity ) )
  {
    if( !SetRegVal( hkMain, szCodeTraceDensityKey, m_iCodeTraceDensity ) )
    {
      RegCloseKey( hkMain );
      
      Log( "[Settings::Read] Unable to create code trace density value" );

      return false;
    }
  }

  for( vector<Screen*>::iterator pNode = Screen::s_pScreens->begin(); pNode != Screen::s_pScreens->end(); ++pNode )
  {
    //Set default values
    Screen *pScreen             = *pNode;

    DWORD iWidth                  = 640;
    DWORD iHeight                 = 480;
    DWORD iBPP                    = 16;

    pScreen->m_iDensity          = 250;
    pScreen->m_iHighlightDensity = 9;


    if( hkGUID = CreateSubKey( hkMain, GUIDToString( &pScreen->m_GUID ) ) )
    {
      if( !QueryRegVal( hkGUID, szWidthKey, &iWidth ) )
      {
        if( !SetRegVal( hkGUID, szWidthKey, iWidth ) )
        {
          RegCloseKey( hkGUID );
          RegCloseKey( hkMain );
          
          Log( "[Settings::Read] Unable to create width value for GUID %s", GUIDToString( &(*pNode)->m_GUID ) );

          return false;
        }
      }

      if( !QueryRegVal( hkGUID, szHeightKey, &iHeight ) )
      {
        if( !SetRegVal( hkGUID, szHeightKey, iHeight ) )
        {
          RegCloseKey( hkGUID );
          RegCloseKey( hkMain );
          
          Log( "[Settings::Read] Unable to create height value for GUID %s", GUIDToString( &(*pNode)->m_GUID ) );

          return false;
        }
      }

      if( !QueryRegVal( hkGUID, szBPPKey, &iBPP ) )
      {
        if( !SetRegVal( hkGUID, szBPPKey, iBPP ) )
        {
          RegCloseKey( hkGUID );
          RegCloseKey( hkMain );
          
          Log( "[Settings::Read] Unable to create bpp value for GUID %s", GUIDToString( &(*pNode)->m_GUID ) );

          return false;
        }
      }

      //Set mode
			pScreen->SetMode( iWidth, iHeight, iBPP );

      if( !pScreen->GetCurMode() )
      {
        DisplayMode *pMode = *(pScreen->GetModes()->begin());

        pScreen->SetMode( pMode->m_iWidth, pMode->m_iHeight, pMode->m_iBPP );
      }

      if( !QueryRegVal( hkGUID, szDensityKey, &pScreen->m_iDensity ) )
      {
        if( !SetRegVal( hkGUID, szDensityKey, pScreen->m_iDensity ) )
        {
          RegCloseKey( hkGUID );
          RegCloseKey( hkMain );
          
          Log( "[Settings::Read] Unable to create density value for GUID %s", GUIDToString( &(*pNode)->m_GUID ) );

          return false;
        }
      }

      if( !QueryRegVal( hkGUID, szHighlightDensityKey, &pScreen->m_iHighlightDensity ) )
      {
        if( !SetRegVal( hkGUID, szHighlightDensityKey, pScreen->m_iHighlightDensity ) )
        {
          RegCloseKey( hkGUID );
          RegCloseKey( hkMain );
          
          Log( "[Settings::Read] Unable to create highlight density value for GUID %s", GUIDToString( &(*pNode)->m_GUID ) );

          return false;
        }
      }

      //Close Key
      RegCloseKey( hkGUID );
    }
  }

  //Close Key
  RegCloseKey( hkMain );

  return true;
}

/////////////////////////////
// Settings::Write
// ***************
//
// PURPOSE: Write settings to registry
// RETURNS: true if successful, false otherwise
///////////////////////////////////////////////////////////////
bool Settings::Write()
{
  //Write 'global' settings affecting all screens
  HKEY hkMain;
  HKEY hkGUID;
  DWORD dwDisp;

  //Open HKEY_CURRENT_USER\Software
  if(ERROR_SUCCESS != RegCreateKeyEx(	HKEY_CURRENT_USER,
                                      szMainKey,
                                      0,
                                      "",
                                      REG_OPTION_NON_VOLATILE,
                                      KEY_ALL_ACCESS,
                                      NULL,
                                      &hkMain,
                                      &dwDisp))
  {
    Log( "[Settings::Write] Unable to open/create main software registry key" );
    return false;
  }


  if( !SetRegVal( hkMain, szSpeedKey, m_iDelay ) )
  {
    RegCloseKey( hkMain );
      
    Log( "[Settings::Write] Unable to set/create speed value" );

    return false;
  }

  if( !SetRegVal( hkMain, szFlipHorzKey, m_iFlipHorz ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create horizontal flipping value" );

    return false;
  }
  
  if( !SetRegVal( hkMain, szFlipVertKey, m_iFlipVert ) )
  {
    RegCloseKey( hkMain );
   
    Log( "[Settings::Write] Unable to set/create vertical flipping value" );

    return false;
  }
  
  if( !SetRegVal( hkMain, szLogKey, m_iLogFile ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create log flag value" );

    return false;
  }

  if( !SetRegVal( hkMain, szTintKey, m_iColorTint ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create tint value" );

    return false;
  }
  
  if( !SetRegVal( hkMain, szColorCycleKey, m_iCycleColors ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create color cycle value" );

    return false;
  }

  if( !SetRegVal( hkMain, szColorCycleTimeKey, m_iCycleTime ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create color cycle time value" );

    return false;
  }

  if( !SetRegVal( hkMain, szDisplaceXKey, m_iDisplaceX ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create x displace value" );

    return false;
  }
  
  if( !SetRegVal( hkMain, szDisplaceYKey, m_iDisplaceY ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create y displace value" );

    return false;
  }
  
  if( !SetRegVal( hkMain, szKeepResKey, m_iKeepRes ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create keep resolution flag value" );

    return false;
  }

  if( !SetRegVal( hkMain, szWinNTFixKey, m_iWinNTFix ) )
  {
    RegCloseKey( hkMain );
      
    Log( "[Settings::Write] Unable to set/create WinNT fix flag value" );

    return false;
  }

  if( !SetRegVal( hkMain, szUseMessagesKey, m_iUseMessages ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create use message flag value" );

    return false;
  }

  if( !SetRegStringVal( hkMain, szMessageFileKey, m_strMessageFile ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create message filename value" );

    return false;
  }

  if( !SetRegVal( hkMain, szMessageDisplayKey, m_iMessageDisplay ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create message display value" );

    return false;
  }

  if( !SetRegVal( hkMain, szMessageDensityKey, m_iMessageDensity ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create message density value" );

    return false;
  }

  if( !SetRegVal( hkMain, szMessageRandomKey, m_iMessageRandom ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create message random value" );

    return false;
  }

  if( !SetRegVal( hkMain, szIgnoreMouseKey, m_iIgnoreMouse ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create ignore mouse flag value" );

    return false;
  }
/*
  if( !SetRegVal( hkMain, szIgnoreKeyboardKey, m_iIgnoreKeyboard ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create ignore mouse flag value" );

    return false;
  }
*/
  if( !SetRegVal( hkMain, szCodeTraceKey, m_iCodeTrace ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create code trace value" );

    return false;
  }

  if( !SetRegVal( hkMain, szCodeTraceDensityKey, m_iCodeTraceDensity ) )
  {
    RegCloseKey( hkMain );
    
    Log( "[Settings::Write] Unable to set/create code trace density value" );

    return false;
  }
  
  for( vector<Screen*>::iterator pNode = Screen::s_pScreens->begin(); pNode != Screen::s_pScreens->end(); ++pNode )
  {
    //Set default values
    Screen *pScreen             = *pNode;

    if( hkGUID = CreateSubKey( hkMain, GUIDToString( &pScreen->m_GUID ) ) )
    {
      if( !SetRegVal( hkGUID, szWidthKey, pScreen->GetCurMode()->m_iWidth ) )
      {
        RegCloseKey( hkGUID );
        RegCloseKey( hkMain );
        
        Log( "[Settings::Write] Unable to set/create width value for GUID %s", GUIDToString( &(*pNode)->m_GUID ) );

        return false;
      }

      if( !SetRegVal( hkGUID, szHeightKey, pScreen->GetCurMode()->m_iHeight ) )
      {
        RegCloseKey( hkGUID );
        RegCloseKey( hkMain );
        
        Log( "[Settings::Write] Unable to set/create height value for GUID %s", GUIDToString( &(*pNode)->m_GUID ) );

        return false;
      }

      if( !SetRegVal( hkGUID, szBPPKey, pScreen->GetCurMode()->m_iBPP ) )
      {
        RegCloseKey( hkGUID );
        RegCloseKey( hkMain );
        
        Log( "[Settings::Write] Unable to set/create bpp value for GUID %s", GUIDToString( &(*pNode)->m_GUID ) );

        return false;
      }

      if( !SetRegVal( hkGUID, szDensityKey, pScreen->m_iDensity ) )
      {
        RegCloseKey( hkGUID );
        RegCloseKey( hkMain );
        
        Log( "[Settings::Write] Unable to set/create density value for GUID %s", GUIDToString( &(*pNode)->m_GUID ) );

        return false;
      }

      if( !SetRegVal( hkGUID, szHighlightDensityKey, pScreen->m_iHighlightDensity ) )
      {
        RegCloseKey( hkGUID );
        RegCloseKey( hkMain );
        
        Log( "[Settings::Write] Unable to set/create highlight density value for GUID %s", GUIDToString( &(*pNode)->m_GUID ) );

        return false;
      }

      //Close Key
      RegCloseKey( hkGUID );
    }
  }

  //Close Key
  RegCloseKey( hkMain );

  return true;
}


HKEY CreateSubKey( HKEY hkMain, char *pszName )
{
  HKEY  hkSubKey;
  DWORD dwDisp;

  if( ERROR_SUCCESS != RegCreateKeyEx(	hkMain,
                                        pszName,
                                        0,
                                        "",
                                        REG_OPTION_NON_VOLATILE,
                                        KEY_ALL_ACCESS,
                                        NULL,
                                        &hkSubKey,
                                        &dwDisp))
    return 0;

  return hkSubKey;
}

bool SetRegVal( HKEY hkKey, char *pszValueName, DWORD dwValue )
{
  if( ERROR_SUCCESS != RegSetValueEx(	hkKey,
                                      pszValueName,
                                      0,
                                      REG_DWORD,
                                      (unsigned char*)&dwValue,
                                      sizeof(DWORD)))
    return false;

  return true;
}

bool QueryRegVal( HKEY hkKey, char *pszValueName, DWORD *pdwValue )
{
  DWORD dwKeySize = sizeof( DWORD );

  if(ERROR_SUCCESS != RegQueryValueEx(  hkKey,
                                        pszValueName,
                                        NULL,
                                        NULL,
                                        (unsigned char*)pdwValue,
                                        &dwKeySize))
    return false;

  return true;
}

bool SetRegStringVal( HKEY hkKey, char *pszValueName, string strValue )
{
  DWORD dwKeySize = strValue.length() + 1;

  if( ERROR_SUCCESS != RegSetValueEx(	hkKey,
                                      pszValueName,
                                      0,
                                      REG_SZ,
                                      (const unsigned char*)strValue.c_str(),
                                      dwKeySize))
    return false;

  return true;
}

bool QueryRegStringVal( HKEY hkKey, char *pszValueName, string *pstrValue )
{
  static char szVal[4096];

  DWORD dwKeySize = 4096;

  memset( szVal, 0, 4096 );

  if(ERROR_SUCCESS != RegQueryValueEx(  hkKey,
                                        pszValueName,
                                        NULL,
                                        NULL,
                                        (unsigned char*)szVal,
                                        &dwKeySize))
    return false;

  (*pstrValue) = szVal;

  return true;
}

char *GUIDToString( GUID *guid )
{
  static char str[1024];

  memset(str, 0, 1024 );

  int i = 0;

  if( guid->Data1 == 0 )
    sprintf( &str[i], "00000000" );
  else
    sprintf( &str[i], "%8X", guid->Data1 );
//  _ultoa(guid->Data1, &str[i], 16 );

  i += strlen( &str[i] );
  
  str[i++] = '-';

  if( guid->Data2 == 0 )
    sprintf( &str[i], "0000" );
  else
    sprintf( &str[i], "%4X", guid->Data2 );
//  itoa(guid->Data2, &str[i], 16 );

  i += strlen( &str[i] );
  
  str[i++] = '-';

  if( guid->Data3 == 0 )
    sprintf( &str[i], "0000" );
  else
    sprintf( &str[i], "%4X", guid->Data3 );
//  itoa(guid->Data3, &str[i], 16 );

  i += strlen( &str[i] );
  
  str[i++] = '-';

  if( guid->Data4[0] == 0 )
    sprintf( &str[i], "00" );
  else
    sprintf( &str[i], "%2X", guid->Data4[0] );
//  itoa(guid->Data4[0], &str[i], 16 );
  i += strlen( &str[i] );
  
  if( guid->Data4[1] == 0 )
    sprintf( &str[i], "00" );
  else
    sprintf( &str[i], "%2X", guid->Data4[1] );
//  itoa(guid->Data4[1], &str[i], 16 );
  i += strlen( &str[i] );

  str[i++] = '-';

  if( guid->Data4[2] == 0 )
    sprintf( &str[i], "00" );
  else
    sprintf( &str[i], "%2X", guid->Data4[2] );
//  itoa(guid->Data4[2], &str[i], 16 );
  i += strlen( &str[i] );

  if( guid->Data4[3] == 0 )
    sprintf( &str[i], "00" );
  else
  sprintf( &str[i], "%2X", guid->Data4[3] );
//  itoa(guid->Data4[3], &str[i], 16 );
  i += strlen( &str[i] );

  if( guid->Data4[4] == 0 )
    sprintf( &str[i], "00" );
  else
  sprintf( &str[i], "%2X", guid->Data4[4] );
//  itoa(guid->Data4[4], &str[i], 16 );
  i += strlen( &str[i] );

  if( guid->Data4[5] == 0 )
    sprintf( &str[i], "00" );
  else
  sprintf( &str[i], "%2X", guid->Data4[5] );
//  itoa(guid->Data4[5], &str[i], 16 );
  i += strlen( &str[i] );

  if( guid->Data4[6] == 0 )
    sprintf( &str[i], "00" );
  else
  sprintf( &str[i], "%2X", guid->Data4[6] );
//  itoa(guid->Data4[6], &str[i], 16 );
  i += strlen( &str[i] );

  if( guid->Data4[7] == 0 )
    sprintf( &str[i], "00" );
  else
  sprintf( &str[i], "%2X", guid->Data4[7] );
//  itoa(guid->Data4[7], &str[i], 16 );
  i += strlen( &str[i] );

  return str;
}


void Settings::ToLog()
{
  Log( "[Settings::ToLog] INFO: Settings" );

  Log( "[Settings::ToLog] INFO:  delay        %d", m_iDelay );
  Log( "[Settings::ToLog]        flip vert    %d", m_iFlipVert );
  Log( "[Settings::ToLog]        flip horz    %d", m_iFlipHorz );
  Log( "[Settings::ToLog]        log          %d", m_iLogFile );
  Log( "[Settings::ToLog]        color tint   %d", m_iColorTint );
  Log( "[Settings::ToLog]        color cycle  %d", m_iCycleColors );
  Log( "[Settings::ToLog]        cycle time   %d", m_iCycleTime );
  Log( "[Settings::ToLog]        displace x   %d", m_iDisplaceX );
  Log( "[Settings::ToLog]        displace y   %d", m_iDisplaceY );
  Log( "[Settings::ToLog]        keep res     %d", m_iKeepRes );
  Log( "[Settings::ToLog]        NT fix       %d", m_iWinNTFix );
  Log( "[Settings::ToLog]        use msg      %d", m_iUseMessages );
  Log( "[Settings::ToLog]        msg file     %s", m_strMessageFile.c_str() );
  Log( "[Settings::ToLog]        msg display  %d", m_iMessageDisplay );
  Log( "[Settings::ToLog]        msg density  %d", m_iMessageDensity );
  Log( "[Settings::ToLog]        msg random   %d", m_iMessageRandom );
  Log( "[Settings::ToLog]        ignore mouse %d", m_iIgnoreMouse );
  Log( "[Settings::ToLog]        ignore keyb  %d", m_iIgnoreKeyboard );
  Log( "[Settings::ToLog]        pass         %d", m_iUsePasswd );
  Log( "[Settings::ToLog]        trace        %d", m_iCodeTrace );
  Log( "[Settings::ToLog]        trace dens   %d", m_iCodeTraceDensity );
}
