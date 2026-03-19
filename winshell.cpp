

/////////////////////////////
// INCLUDES
///////////////////////////////////////

#define COMPILE_MULTIMON_STUBS
#include <windows.h>

//#include <windowsx.h>
#define GET_X_LPARAM(lp)                        ((int)(short)LOWORD(lp))
#define GET_Y_LPARAM(lp)                        ((int)(short)HIWORD(lp))

#include <scrnsave.h>
#include <commctrl.h>
#include <process.h>


#include "ddwrap.h"
#include "resource.h"
#include "settings.h"
#include "flag.h"
#include "log.h"





/////////////////////////////
// GLOBAL DATA
///////////////////////////////////////

Settings  g_Settings;
Flag      g_flagTrapWMCLOSE;


Flag      g_flagIsStarted;
Flag      g_flagSuspend;
Flag      g_flagIsSuspended;
Flag      g_flagTerminate;
Flag      g_flagIsTerminated;


HWND      g_hWnd    = 0;

bool      g_bFullscreen = false;
bool      g_bIs9x       = false;
bool      g_bTerminate  = false;
bool      g_bInInit     = false;

int iStartTick  = 0;
bool bHeedNTFix = true;
bool bInPasswd  = false;
bool bFullscreen = false;



/////////////////////////////
// LOCAL FUNCTIONS
///////////////////////////////////////

void Cleanup();
bool Close( HWND hWnd );



/////////////////////////////
// ::ScreenSaverConfigureDialog
// ****************************
//
// PURPOSE: Dialog proc for settingsmatrix
// RETURNS: TRUE on WM_INITDIALOG, FALSE otherwise
///////////////////////////////////////////////////////////////
BOOL WINAPI ScreenSaverConfigureDialog( HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam )
{
  static int iDeviceSel = CB_ERR;

  switch( iMsg )
  {
    case WM_INITDIALOG:
    {
      InitLog( false, false );

      char szTitle[512];
      sprintf( szTitle, "Matrix Code Emulator v%d.%d", MAJOR_VERSION, MINOR_VERSION );
      SetWindowText( hDlg, szTitle );

      SetDlgItemText( hDlg, IDC_VERSIONSTRING, szTitle );

      vector<Screen*> *pScreens = EnumScreens();

      if( !pScreens )
      {
        EndDialog( hDlg, 0 );
        return TRUE;
      }

      if( !g_Settings.m_iLogFile )
        CloseLog();

      g_Settings.Read();

      //Set dialog data
      SendDlgItemMessage( hDlg, IDC_SPEED, TBM_SETRANGE, TRUE, (LPARAM)MAKELONG( 0, 100 ) );
      SendDlgItemMessage( hDlg, IDC_SPEED, TBM_SETPOS, TRUE, 100 - g_Settings.m_iDelay );
      SendDlgItemMessage( hDlg, IDC_FLIPGLYPHSHORZ, BM_SETCHECK, ( g_Settings.m_iFlipHorz ) ? 1 : 0, 0 );
      SendDlgItemMessage( hDlg, IDC_FLIPGLYPHSVERT, BM_SETCHECK, ( g_Settings.m_iFlipVert ) ? 1 : 0, 0 );
      SendDlgItemMessage( hDlg, IDC_LOGGING, BM_SETCHECK, ( g_Settings.m_iLogFile ) ? 1 : 0, 0 );

      SendDlgItemMessage( hDlg, IDC_KEEPRES, BM_SETCHECK, ( g_Settings.m_iKeepRes ) ? 1 : 0, 0 );
      
      SendDlgItemMessage( hDlg, IDC_TINTRED,   BM_SETCHECK, ( g_Settings.m_iColorTint == COLOR_TINT_RED   ) ? 1 : 0, 0 );
      SendDlgItemMessage( hDlg, IDC_TINTGREEN, BM_SETCHECK, ( g_Settings.m_iColorTint == COLOR_TINT_GREEN ) ? 1 : 0, 0 );
      SendDlgItemMessage( hDlg, IDC_TINTBLUE,  BM_SETCHECK, ( g_Settings.m_iColorTint == COLOR_TINT_BLUE  ) ? 1 : 0, 0 );

      SendDlgItemMessage( hDlg, IDC_CYCLECOLORS, BM_SETCHECK, ( g_Settings.m_iCycleColors ) ? 1 : 0, 0 );
      SetDlgItemInt( hDlg, IDC_CYCLETIME, g_Settings.m_iCycleTime, FALSE );

      SendDlgItemMessage( hDlg, IDC_DISPLACEX, TBM_SETRANGE, TRUE, (LPARAM)MAKELONG( 0, 100 ) );
      SendDlgItemMessage( hDlg, IDC_DISPLACEX, TBM_SETPOS, TRUE, 100 - g_Settings.m_iDisplaceX );
      SendDlgItemMessage( hDlg, IDC_DISPLACEY, TBM_SETRANGE, TRUE, (LPARAM)MAKELONG( 0, 100 ) );
      SendDlgItemMessage( hDlg, IDC_DISPLACEY, TBM_SETPOS, TRUE, 100 - g_Settings.m_iDisplaceY );

      SendDlgItemMessage( hDlg, IDC_WINNTFIX,  BM_SETCHECK, ( g_Settings.m_iWinNTFix ) ? 1 : 0, 0 );

      SendDlgItemMessage( hDlg, IDC_IGNORE_MOUSE,     BM_SETCHECK, ( g_Settings.m_iIgnoreMouse ) ? 1 : 0, 0 );
      //SendDlgItemMessage( hDlg, IDC_IGNORE_KEYBOARD,  BM_SETCHECK, ( g_Settings.m_iIgnoreKeyboard ) ? 1 : 0, 0 );
      
      SendDlgItemMessage( hDlg, IDC_MSG_NONE,       BM_SETCHECK, ( g_Settings.m_iUseMessages == 0 ) ? 1 : 0, 0 );
      SendDlgItemMessage( hDlg, IDC_MSG_USEDEFAULT, BM_SETCHECK, ( g_Settings.m_iUseMessages == 1 ) ? 1 : 0, 0 );
      SendDlgItemMessage( hDlg, IDC_MSG_USEFILE,    BM_SETCHECK, ( g_Settings.m_iUseMessages == 2 ) ? 1 : 0, 0 );

      SendDlgItemMessage( hDlg, IDC_MSG_RANDOMIZE,  BM_SETCHECK, ( g_Settings.m_iMessageRandom ) ? 1 : 0, 0 );

      SetDlgItemText( hDlg, IDC_MSG_FILE, g_Settings.m_strMessageFile.c_str() );
      SetDlgItemInt( hDlg, IDC_MSG_DISPLAYTIME, g_Settings.m_iMessageDisplay, FALSE );

      SendDlgItemMessage( hDlg, IDC_MSG_DENSITY, TBM_SETRANGE, TRUE, (LPARAM)MAKELONG( 0, 100 ) );
      SendDlgItemMessage( hDlg, IDC_MSG_DENSITY, TBM_SETPOS, TRUE, 100 - g_Settings.m_iMessageDensity );

      SendDlgItemMessage( hDlg, IDC_CODETRACE, BM_SETCHECK, ( g_Settings.m_iCodeTrace ) ? 1 : 0, 0 );
      SetDlgItemInt( hDlg, IDC_CODETRACEDENSITY, g_Settings.m_iCodeTraceDensity, FALSE );

      //Add all monitors to list
      for( vector<Screen*>::iterator pNode = pScreens->begin(); pNode != pScreens->end(); ++pNode )
      {
        int iIndex = SendDlgItemMessage( hDlg, IDC_DEVICE, CB_ADDSTRING, 0, (LPARAM)(LPCTSTR)((*pNode)->GetName()) );
        
        SendDlgItemMessage( hDlg, IDC_DEVICE, CB_SETITEMDATA, iIndex, (LPARAM)(DWORD)(*pNode) );
      }


      //Set default monitor and add modes to list
      Screen *pScreen = *(pScreens->begin());

      iDeviceSel = SendDlgItemMessage( hDlg, IDC_DEVICE, CB_SELECTSTRING, -1, (LPARAM)(LPCTSTR)(pScreen->GetName()) );

      vector<DisplayMode*> *pDisplayModes = pScreen->GetModes();

      for( vector<DisplayMode*>::iterator pMode = pDisplayModes->begin(); pMode != pDisplayModes->end(); ++pMode )
      {
        int iIndex = SendDlgItemMessage( hDlg, IDC_RESOLUTION, CB_ADDSTRING, 0, (LPARAM)(LPCTSTR)((*pMode)->ToString()) );

        SendDlgItemMessage( hDlg, IDC_RESOLUTION, CB_SETITEMDATA, iIndex, (LPARAM)(DWORD)(*pMode) );
      }
      
      SendDlgItemMessage( hDlg, IDC_RESOLUTION, CB_SELECTSTRING, -1, (LPARAM)(LPCTSTR)(pScreen->GetCurMode()->ToString()) );

      SetDlgItemInt( hDlg, IDC_DENSITY, pScreen->GetDensity(), FALSE);
      SetDlgItemInt( hDlg, IDC_HIGHLIGHTDENSITY, pScreen->GetHighlightDensity(), FALSE);

      return TRUE;
    }

	  case WM_COMMAND:
    {
      switch( LOWORD( wParam ) )
      {
        case IDC_MSG_FILEBROWSE:
        {
          OPENFILENAME ofn;

          char szFileName[4096]; memset( szFileName, 0, 4096 );

          ofn.lStructSize = sizeof( ofn );
          ofn.hwndOwner   = hDlg; 
          ofn.hInstance   = 0; 
          ofn.lpstrFilter = 0; 
          ofn.lpstrCustomFilter = 0;
          ofn.nMaxCustFilter    = 0; 
          ofn.nFilterIndex      = 0; 
          ofn.lpstrFile         = szFileName; 
          ofn.nMaxFile          = 4096;
          ofn.lpstrFileTitle    = 0;
          ofn.nMaxFileTitle     = 0;
          ofn.lpstrInitialDir   = 0;
          ofn.lpstrTitle        = "Select message data file";
          ofn.Flags             = OFN_EXPLORER | OFN_FILEMUSTEXIST;
          ofn.nFileOffset       = 0; 
          ofn.nFileExtension    = 0;
          ofn.lpstrDefExt       = 0;
          ofn.lCustData         = 0;
          ofn.lpfnHook          = 0;
          ofn.lpTemplateName    = 0;

          GetOpenFileName( &ofn );

          g_Settings.m_strMessageFile = szFileName;

          SetDlgItemText( hDlg, IDC_MSG_FILE, g_Settings.m_strMessageFile.c_str() );

          break;
        }

        case IDC_DEVICE:
        {
          //Is the selection being changed?
          if( HIWORD( wParam ) != CBN_SELCHANGE )
            break;  //Nope

          //Store values for former selected device
          if( iDeviceSel != CB_ERR )
          {
            Screen *pScreen = (Screen*)SendDlgItemMessage( hDlg, IDC_DEVICE, CB_GETITEMDATA, iDeviceSel, 0 );

            if( pScreen )
            {
              pScreen->SetDensity( GetDlgItemInt( hDlg, IDC_DENSITY, NULL, FALSE ) );
              pScreen->SetHighlightDensity( GetDlgItemInt( hDlg, IDC_HIGHLIGHTDENSITY, NULL, FALSE ) );

              int iCurSel = SendDlgItemMessage( hDlg, IDC_RESOLUTION, CB_GETCURSEL, 0, 0 );
              DisplayMode *pMode = (DisplayMode*)SendDlgItemMessage( hDlg, IDC_RESOLUTION, CB_GETITEMDATA, iCurSel, 0 );

              pScreen->SetMode( pMode->m_iWidth, pMode->m_iHeight, pMode->m_iBPP );
            }            
          }

          //Set values for new device
          iDeviceSel = SendDlgItemMessage( hDlg, IDC_DEVICE, CB_GETCURSEL, 0, 0 );
          if( iDeviceSel != CB_ERR )
          {
            Screen *pScreen = (Screen*)SendDlgItemMessage( hDlg, IDC_DEVICE, CB_GETITEMDATA, iDeviceSel, 0 );

            if( Screen )
            {
              SetDlgItemInt( hDlg, IDC_DENSITY, pScreen->GetDensity(), FALSE );
              SetDlgItemInt( hDlg, IDC_HIGHLIGHTDENSITY, pScreen->GetHighlightDensity(), FALSE );

              SendDlgItemMessage( hDlg, IDC_RESOLUTION, CB_RESETCONTENT , 0, 0 );

              vector<DisplayMode*> *pModes = pScreen->GetModes();

              for( vector<DisplayMode*>::iterator pNode = pModes->begin(); pNode != pModes->end(); ++pNode )
              {
                int iIndex = SendDlgItemMessage( hDlg, IDC_RESOLUTION, CB_ADDSTRING, 0, (LPARAM)(LPCTSTR)((*pNode)->ToString()) );
                SendDlgItemMessage( hDlg, IDC_RESOLUTION, CB_SETITEMDATA, iIndex, (LPARAM)(DWORD)(*pNode) );

                if( *pNode == pScreen->GetCurMode() )
                  SendDlgItemMessage( hDlg, IDC_RESOLUTION, CB_SELECTSTRING, -1, (LPARAM)(LPCTSTR)((*pNode)->ToString()) );
              }
            }
          }

          break;
        }

        case ID_OK:
        {
          //Get values
          //Set for current device
          int iCurSel = SendDlgItemMessage( hDlg, IDC_DEVICE, CB_GETCURSEL, 0, 0 );
          Screen *pScreen = (Screen*)SendDlgItemMessage( hDlg, IDC_DEVICE, CB_GETITEMDATA, iCurSel, 0 );

          if( pScreen )
          {
            pScreen->SetDensity( GetDlgItemInt( hDlg, IDC_DENSITY, NULL, FALSE ) );
            pScreen->SetHighlightDensity( GetDlgItemInt( hDlg, IDC_HIGHLIGHTDENSITY, NULL, FALSE ) );

            int iCurSel = SendDlgItemMessage( hDlg, IDC_RESOLUTION, CB_GETCURSEL, 0, 0 );
            DisplayMode *pMode = (DisplayMode*)SendDlgItemMessage( hDlg, IDC_RESOLUTION, CB_GETITEMDATA, iCurSel, 0 );

            pScreen->SetMode( pMode->m_iWidth, pMode->m_iHeight, pMode->m_iBPP );
          }

          g_Settings.m_iDelay       = 100 - SendDlgItemMessage( hDlg, IDC_SPEED, TBM_GETPOS, 0, 0 );
          g_Settings.m_iFlipHorz    = SendDlgItemMessage( hDlg, IDC_FLIPGLYPHSHORZ, BM_GETCHECK, 0, 0 );
          g_Settings.m_iFlipVert    = SendDlgItemMessage( hDlg, IDC_FLIPGLYPHSVERT, BM_GETCHECK, 0, 0 );
          g_Settings.m_iLogFile     = SendDlgItemMessage( hDlg, IDC_LOGGING, BM_GETCHECK, 0, 0 );
          g_Settings.m_iColorTint   = SendDlgItemMessage( hDlg, IDC_TINTRED, BM_GETCHECK, 0, 0 ) ? COLOR_TINT_RED : ( SendDlgItemMessage( hDlg, IDC_TINTGREEN, BM_GETCHECK, 0, 0 ) ? COLOR_TINT_GREEN : COLOR_TINT_BLUE );
          g_Settings.m_iCycleColors = SendDlgItemMessage( hDlg, IDC_CYCLECOLORS, BM_GETCHECK, 0, 0 );
          g_Settings.m_iCycleTime   = GetDlgItemInt( hDlg, IDC_CYCLETIME, NULL, FALSE );
          g_Settings.m_iDisplaceX   = 100 - SendDlgItemMessage( hDlg, IDC_DISPLACEX, TBM_GETPOS, 0, 0 );
          g_Settings.m_iDisplaceY   = 100 - SendDlgItemMessage( hDlg, IDC_DISPLACEY, TBM_GETPOS, 0, 0 );
          g_Settings.m_iKeepRes     = SendDlgItemMessage( hDlg, IDC_KEEPRES, BM_GETCHECK, 0, 0 );
          g_Settings.m_iWinNTFix    = SendDlgItemMessage( hDlg, IDC_WINNTFIX, BM_GETCHECK, 0, 0 );
          g_Settings.m_iUseMessages = SendDlgItemMessage( hDlg, IDC_MSG_NONE, BM_GETCHECK, 0, 0 ) ? 0 : ( SendDlgItemMessage( hDlg, IDC_MSG_USEDEFAULT, BM_GETCHECK, 0, 0 ) ? 1 : 2 );
          
          char szMsgFile[512]; memset( szMsgFile, 0, 512 ); GetDlgItemText( hDlg, IDC_MSG_FILE, szMsgFile, 512 ); g_Settings.m_strMessageFile = szMsgFile;
          g_Settings.m_iMessageDisplay   = GetDlgItemInt( hDlg, IDC_MSG_DISPLAYTIME, NULL, FALSE );;
          g_Settings.m_iMessageDensity   = 100 - SendDlgItemMessage( hDlg, IDC_MSG_DENSITY, TBM_GETPOS, 0, 0 );;
          g_Settings.m_iMessageRandom    = SendDlgItemMessage( hDlg, IDC_MSG_RANDOMIZE, BM_GETCHECK, 0, 0 );;
          g_Settings.m_iIgnoreMouse      = SendDlgItemMessage( hDlg, IDC_IGNORE_MOUSE, BM_GETCHECK, 0, 0 );;
          //g_Settings.m_iIgnoreKeyboard   = SendDlgItemMessage( hDlg, IDC_IGNORE_KEYBOARD, BM_GETCHECK, 0, 0 );;
          g_Settings.m_iCodeTrace        = SendDlgItemMessage( hDlg, IDC_CODETRACE, BM_GETCHECK, 0, 0 );
          g_Settings.m_iCodeTraceDensity = GetDlgItemInt( hDlg, IDC_CODETRACEDENSITY, NULL, FALSE );

		  if( g_Settings.m_iCodeTraceDensity < 0 )
			  g_Settings.m_iCodeTraceDensity = 0;
		  if( g_Settings.m_iCodeTraceDensity > 100 )
			  g_Settings.m_iCodeTraceDensity = 100;

          g_Settings.Write();

          EndDialog( hDlg, 0 );
          return TRUE;
        }

        case ID_CANCEL:
        {
          EndDialog( hDlg, 0 );	//No changes to settings
          return TRUE;
        }
      }

      break;
    }
  }

  return FALSE;
}

/////////////////////////////
// ::ScreenSaverProc
// *****************
//
// PURPOSE: Main screensaver message handler
// RETURNS: 0 on WM_CREATE, DefScreenSaverProc otherwise
///////////////////////////////////////////////////////////////
LRESULT WINAPI ScreenSaverProc( HWND hWnd, UINT iMsg, WPARAM wParam, LPARAM lParam )
{
  Log( "[ScreenSaverProc] Got message [%s] [0x%x] params [%d] [%d]", GetWMAsString( iMsg ), iMsg, wParam, lParam );

  switch( iMsg )
  {
    case WM_CREATE:
    {
      //Initalize and startup screensaver
      g_bInInit = true;

      //Seed random generator
      iStartTick = GetTickCount();

      srand( iStartTick );

      //Check if fullscreen or windowed mode
      g_hWnd = hWnd;

      HWND hParentWnd = GetParent( hWnd );
      if( !hParentWnd )
        InitLog( g_Settings.IsLogEnabled(), true );
      else
        InitLog( g_Settings.IsLogEnabled(), false );

      Log( "[ScreenSaverProc] INFO: <WM_CREATE> Starting Matrix Code Emulator v%d.%d [%s %s]", MAJOR_VERSION, MINOR_VERSION, __DATE__, __TIME__ );

	  {
        OSVERSIONINFO OSVer;

        memset( &OSVer, 0, sizeof( OSVERSIONINFO ) );
        OSVer.dwOSVersionInfoSize = sizeof( OSVERSIONINFO );

        GetVersionEx( (OSVERSIONINFO*)&OSVer );

	    g_bIs9x = ( OSVer.dwPlatformId == VER_PLATFORM_WIN32_WINDOWS );
		
        Log( "[EnumScreens] INFO: OS version %d.%d.%d, platform %d [9x %s]", OSVer.dwMajorVersion, OSVer.dwMinorVersion, OSVer.dwBuildNumber, OSVer.dwPlatformId, g_bIs9x ? "true" : "false" );
	  }

      vector<Screen*> *pScreens = EnumScreens();

      if( !pScreens )
      {
        CloseLog();
        return -1;
      }

      g_Settings.Read();

	  g_Settings.ToLog();

  	  if( !g_Settings.m_iLogFile )
		    CloseLog();

      Log( "[ScreenSaverProc] GOSSIP: <WM_CREATE> All screens and modes enumerated" );

      HRSRC   hRsrc   = FindResource( NULL, MAKEINTRESOURCE( IDR_DATAFILE_GLYPH ), "DATAFILE" );
      HGLOBAL hGlobal = LoadResource( NULL, hRsrc );

      void *pData = LockResource( hGlobal );

      if( !pData )
      {
        Log( "[ScreenSaverProc] ERROR: <WM_CREATE> Unable to load glyph data from resource" );
        Cleanup();
        return -1;
      }

      HRSRC   hChRsrc   = FindResource( NULL, MAKEINTRESOURCE( IDR_DATAFILE_CHAR ), "DATAFILE" );
      HGLOBAL hChGlobal = LoadResource( NULL, hChRsrc );

      void *pChData = LockResource( hChGlobal );

      if( !pChData )
      {
        Log( "[ScreenSaverProc] ERROR: <WM_CREATE> Unable to load char data from resource" );
        Cleanup();
        return -1;
      }


      void *pMsgData = 0;

	  if( !hParentWnd )
	  {
		  //Messages only in fullscreen
		  if( g_Settings.m_iUseMessages == 1 )
		  {
			HRSRC   hMsgRsrc   = FindResource( NULL, MAKEINTRESOURCE( IDR_DATAFILE_MESSAGES ), "DATAFILE" );
			HGLOBAL hMsgGlobal = LoadResource( NULL, hMsgRsrc );

			pMsgData = LockResource( hMsgGlobal );

			if( !pMsgData )
			{
			  Log( "[ScreenSaverProc] ERROR: <WM_CREATE> Unable to load message data from resource" );
			  Cleanup();
			  return -1;
			}
		  }
		  else if( g_Settings.m_iUseMessages == 2 )
		  {
			//Open file
			FILE *pFile = fopen( g_Settings.m_strMessageFile.c_str(), "rb" );

			if( pFile )
			{
			  fseek( pFile, 0, SEEK_END );
			  int iSize = ftell( pFile );
			  fseek( pFile, 0, SEEK_SET );

			  if( iSize > 0 )
			  {
				pMsgData = new unsigned char[ iSize ];

				fread( pMsgData, 1, iSize, pFile );
			  }

			  fclose( pFile );
			}
		  }
	  }
      
      if( !hParentWnd )
      {
        Log( "[ScreenSaverProc] GOSSIP: <WM_CREATE> Fullscreen mode" );

        //Set flags
		g_bFullscreen = true;
        g_flagTrapWMCLOSE.Set();

        vector<Screen*>::iterator pNode;

        //Create DD object for each monitor
        for( pNode = pScreens->begin(); pNode != pScreens->end(); ++pNode )
        {
          if( !(*pNode)->Open( hWnd, true ) )
          {
            Cleanup();
            return -1;
          }
        }
          
        for( pNode = pScreens->begin(); pNode != pScreens->end(); ++pNode )
        {
          if( !(*pNode)->Load( pData, pChData, pMsgData ) )
          {
            Cleanup();
            return -1;
          }
        }

        bFullscreen = true;

        Log( "[ScreenSaverProc] INFO: <WM_CREATE> DirectDraw initalized on all screens, starting threads" );
      }
      else
      {
        //No NT fix in miniview or settings!
        bHeedNTFix = false;
		g_bFullscreen = false;

        RECT rc;
        GetWindowRect( hWnd, &rc );

        Log( "[ScreenSaverProc] GOSSIP: <WM_CREATE> Windowed mode, dimensions <%dx%d>", rc.right - rc.left, rc.bottom - rc.top );

        //remove all other screens
        if( pScreens->size() > 1 )
        {
          Log( "[ScreenSaverProc] GOSSIP: <WM_CREATE> Found non-primary screen, deleting" );

          vector<Screen*>::iterator pNode = pScreens->begin();

          ++pNode;

          for( ; pNode != pScreens->end(); ++pNode )
          {
            if( *pNode )
            {
              Log( "[ScreenSaverProc] GOSSIP: <WM_CREATE> Deleting screen %s", (*pNode)->GetName() );
              delete (*pNode);
              *pNode = 0;
            }
          }

          Log( "[ScreenSaverProc] GOSSIP: <WM_CREATE> Clearing vector" );

          pNode = pScreens->begin();

          ++pNode;

          pScreens->erase( pNode, pScreens->end() );
        }

        Log( "[ScreenSaverProc] GOSSIP: <WM_CREATE> Overriding size" );

        Screen *pScreen = *(pScreens->begin());

        if( !pScreen->GetCurMode() )
        {
          vector<DisplayMode*> *pModes = pScreen->GetModes();

          if( !pModes )
          {
            Log( "[ScreenSaverProc] ERROR: <WM_CREATE> No modes found" );
            Cleanup();
            return -1;
          }

          if( !(*(pModes->begin())) )
          {
            Log( "[ScreenSaverProc] ERROR: <WM_CREATE> Empty mode vector" );
            Cleanup();
            return -1;
          }

          if( !pScreen->SetMode( (*(pModes->begin()))->m_iWidth, (*(pModes->begin()))->m_iHeight, (*(pModes->begin()))->m_iBPP ) )
          {
            Log( "[ScreenSaverProc] ERROR: <WM_CREATE> Unable to set default mode" );
            Cleanup();
            return -1;
          }

          Log( "[ScreenSaverProc] INFO: <WM_CREATE> Default mode set" );
        }

        pScreen->GetCurMode()->m_iWidth  = rc.right - rc.left;
        pScreen->GetCurMode()->m_iHeight = rc.bottom - rc.top;

        Log( "[ScreenSaverProc] GOSSIP: <WM_CREATE> Open and load screen" );

        if( !pScreen->Open( hWnd, false ) )
        {
          Cleanup();
          return -1;
        }

        if( !pScreen->Load( pData, pChData, pMsgData ) )
        {
          Cleanup();
          return -1;
        }

        Log( "[ScreenSaverProc] INFO: <WM_CREATE> DirectDraw initalized in preview window, starting thread" );
      }

      _beginthread( DrawThread, 0, pScreens );

      Log( "[ScreenSaverProc] INFO: <WM_CREATE> Thread started" );

      if( ( g_Settings.m_iUseMessages == 2 ) && pMsgData )
        delete [] pMsgData;

	  if( bFullscreen )
	  {
		BOOL bUnused = TRUE;
		SystemParametersInfo( SPI_SCREENSAVERRUNNING, TRUE, &bUnused, 0 );
	  }

	  SetThreadPriority( GetCurrentThread(), THREAD_PRIORITY_IDLE );

      g_bInInit = false;

      return 0;
    }

    case WM_ACTIVATE:
    {
      if( LOWORD( wParam ) == WA_INACTIVE )
      {
        if( !bInPasswd && !g_bTerminate && !g_bInInit )
        {
          //Log( "[ScreenSaverProc] INFO: Deactivated, ignore" );
          Log( "[ScreenSaverProc] INFO: Deactivated, terminate" );

          bHeedNTFix = false;

		  Close( hWnd );

		  SendMessage( hWnd, WM_CLOSE, 0, 0 );
        }
        else if( bInPasswd )
          Log( "[ScreenSaverProc] INFO: Deactivated in password check" );
		else if( g_bInInit )
			Log( "[ScreenSaverProc] INFO: Deactivated in init loop" );
		else
		  Log( "[ScreenSaverProc] INFO: Deactivated, in terminate loop" );
      }
      else
      {
        Log( "[ScreenSaverProc] INFO: Activated" );

        if( bInPasswd )
        {
          Log( "[ScreenSaverProc] INFO: in passwd check, unsuspend drawing" );
          
          g_flagTrapWMCLOSE.Set();
          g_flagSuspend.Reset();
        }

        bInPasswd = false;
      }

      return 0;
    }

    case WM_DISPLAYCHANGE:
      return 0;

    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
    case WM_HOTKEY:
    case WM_SYSDEADCHAR:
      return 0;

    case WM_KEYDOWN:
    case WM_KEYUP:
    {
		/*
		if( !g_bIs9x && ( wParam == 91 ) )
			Close( hWnd ); //2000, NT and XP fix to prevent start menu f*ckup

      //if( g_Settings.m_iIgnoreKeyboard )
        //return 0;

  */

      break;
    }

    case WM_MOVE:
    case WM_SIZE:
    case WM_KILLFOCUS:
    case WM_WINDOWPOSCHANGING:
    case WM_WINDOWPOSCHANGED:
    case WM_ACTIVATEAPP:
    case WM_SYNCPAINT:
    case WM_NCPAINT:
    case WM_NCCALCSIZE:
	case WM_NCACTIVATE:
      return 0;

    case WM_MOUSEMOVE:
	{
	  static int iMoveCount = 0;
      static int xPrev = -1;
      static int yPrev = -1;
      int xCur = GET_X_LPARAM(lParam);
      int yCur = GET_Y_LPARAM(lParam);

      if( g_Settings.m_iIgnoreMouse )
        return 0;

	  if( bInPasswd )
		return 0;
	  
	  if( xCur != xPrev || yCur != yPrev )
      {
        xPrev = xCur;
        yPrev = yCur;
        iMoveCount++;
        
		if( iMoveCount > 5 )
		  break;
	  }

	  return 0;
	}

    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK:
    //case WM_XBUTTONDOWN:
    //case WM_XBUTTONUP:
    //case WM_XBUTTONDBLCLK:
    //case WM_MOUSEWHEEL:
    {
      if( g_Settings.m_iIgnoreMouse )
        return 0;

      break;
    }

    case WM_CLOSE:
    {
		if( Close( hWnd ) )
          break;

		return 0;
    }

	case SCRM_VERIFYPW:
    {
      Log( "[ScreenSaverProc] GOSSIP: <SCRM_VERIFYPW> Detected" );

      bInPasswd = true;

      break;
    }

    case WM_SYSCOMMAND:
    {
      switch ( wParam & 0xFFF0 )
      {
		case SC_NEXTWINDOW:
		case SC_PREVWINDOW:
		case SC_SCREENSAVE:
		case SC_CLOSE:
		{
			if( g_bFullscreen )
				return FALSE;
			else
				break;
		}

		case SC_MONITORPOWER:
		{
			Log( "[ScreenSaverProc] INFO: WM_SYSCOMMAND - SC_MONITORPOWER: Monitor shutdown detected, suspending threads" );

			g_flagSuspend.Set();
			g_flagTrapWMCLOSE.Reset();

			while( !g_flagIsSuspended.IsSet() ) 
				SleepEx( 10, TRUE );

			for( vector<Screen*>::iterator pNode = Screen::s_pScreens->begin(); pNode != Screen::s_pScreens->end(); ++pNode )
			{
				(*pNode)->FlipToGDI();
				delete (*pNode);
			}

			Screen::s_pScreens->clear();
 
			Log( "[ScreenSaverProc] INFO: WM_SYSCOMMAND - SC_MONITORPOWER: All screens suspended" );

			//Is this correct, or should we return TRUE, or even FALSE?
			break;
		}

		default:
			break;
      }

      break;
    }

		//SHOULD WE HALT ON PBT_APMSUSPEND?
    case WM_POWERBROADCAST:
    {
      if( wParam == PBT_APMSUSPEND /* && m_VerifySaverPassword == NULL */ )
	  {
	      Log( "[ScreenSaverProc] INFO: WM_POWERBROADCAST: Suspending thread" );

		  g_flagSuspend.Set();
          g_flagTrapWMCLOSE.Reset();

          while( !g_flagIsSuspended.IsSet() ) 
            SleepEx( 10, TRUE );

		  for( vector<Screen*>::iterator pNode = Screen::s_pScreens->begin(); pNode != Screen::s_pScreens->end(); ++pNode )
		  {
			(*pNode)->FlipToGDI();
            delete (*pNode);
		  }

          Screen::s_pScreens->clear();
		  
          Log( "[ScreenSaverProc] INFO: WM_POWERBROADCAST: All screens suspended" );

		  break;
      }

      break;
    }

    case WM_DESTROY:
    {
      Log( "[ScreenSaverProc] INFO: <WM_DESTROY> Detected" );

	  g_bTerminate = true;

	  Cleanup();

	  Log( "[ScreenSaverProc] INFO: Restoring mouse pointer" );

      while( ShowCursor( TRUE ) < 0 );

	  BOOL bUnused = TRUE;
	  SystemParametersInfo( SPI_SCREENSAVERRUNNING, FALSE, &bUnused, 0 );

      PostQuitMessage( 0 );

	  Log( "[ScreenSaverProc] PostQuitMessage" );

      return 0;
	}
  }

  LRESULT lRes = DefScreenSaverProc( hWnd, iMsg, wParam, lParam );

	if( iMsg == SCRM_VERIFYPW )
	{
		if( lRes )
		{
			Log( "[ScreenSaverProc] successful password validation, terminate" );

			g_bTerminate = true;

			Close( hWnd );
		}
		else
		{
			Log( "[ScreenSaverProc] unsuccessful password validation" );

			ShowCursor( FALSE );

			g_flagTrapWMCLOSE.Set();
			iStartTick = GetTickCount();
		}
	}

  return lRes;
}


/////////////////////////////
// ::RegisterDialogClasses
// ***********************
//
// PURPOSE: Initialize classes (load common controls)
// RETURNS: TRUE
///////////////////////////////////////////////////////////////
BOOL WINAPI RegisterDialogClasses( HANDLE hInst )
{
  InitCommonControls();

  return TRUE;
}



bool Close( HWND hWnd )
{
	if( g_bInInit )
		return false;

      if( g_bTerminate )
	  {
        Log( "[Close] INFO: in terminate loop, destroying window" );

		DestroyWindow( hWnd );

		return false;
	  }

      if( g_flagTrapWMCLOSE.IsSet() && ( GetTickCount() - iStartTick < 1000 ) )
      {
        Log( "[Close] INFO: Trapped" );

        g_flagTrapWMCLOSE.Reset();

        return false;
      }

      if( g_Settings.m_iWinNTFix && bHeedNTFix )
      {
        if( GetTickCount() - iStartTick < 5000 )
        {
          Log( "[Close] INFO: Trapped (WinNT fix)" );
          return false;
        }
      }

      if( bFullscreen && g_bIs9x && g_Settings.IsPasswdEnabled() )
      {
        Log( "[Close] INFO: ignored, password enabled, send SCRM_VERIFYPW" );

        g_flagSuspend.Set();
        g_flagTrapWMCLOSE.Reset();

        while( !g_flagIsSuspended.IsSet() ) 
          SleepEx( 10, TRUE );

		for( vector<Screen*>::iterator pNode = Screen::s_pScreens->begin(); pNode != Screen::s_pScreens->end(); ++pNode )
			(*pNode)->FlipToGDI();

		//while( ShowCursor( TRUE ) < 0 );

        SendMessage( hWnd, SCRM_VERIFYPW, 0, 0 );

        return false;
      }

      if( bInPasswd )
      {
        Log( "[Close] INFO: ignored, in password check" );
        return false;
      }

	  g_bTerminate = true;

      Log( "[Close] INFO: Terminating Matrix Code Emulator" );

      Cleanup();

	  return true;
}


/////////////////////////////
// ::Cleanup
// *********
//
// PURPOSE: Restore and deallocate objects
// RETURNS: N/A
///////////////////////////////////////////////////////////////
void Cleanup()
{
  g_bInInit = false;

  g_flagTrapWMCLOSE.Reset();

  int iCounter = 0;

  if( g_flagIsStarted.IsSet() )
  {
    Log( "[Cleanup] INFO: Terminating draw thread" );

    g_flagTerminate.Set();

    while( !g_flagIsTerminated.IsSet() && ( iCounter < 13 ) )
    {
      SleepEx( 40, TRUE );
      iCounter++;
    }
  }

  if( Screen::s_pScreens )
  {
    for( vector<Screen*>::iterator pNode = Screen::s_pScreens->begin(); pNode != Screen::s_pScreens->end(); ++pNode )
      if( *pNode )
        delete (*pNode);

    delete Screen::s_pScreens;
  }  
  
  Screen::s_pScreens = 0;
}
