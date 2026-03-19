
/////////////////////////////
// INCLUDES
///////////////////////////////////////
#include <stdio.h>
#include <stdarg.h>
#include <windows.h>

#include "log.h"


FILE *g_pFile = 0;



/////////////////////////////
// ::InitLog
// *********
//
// PURPOSE: Redirect stdout to file if flag is set
// RETURNS: N/A
///////////////////////////////////////////////////////////////
void InitLog( bool bRedirect, bool bFullscreen )
{
  if( g_pFile && !bRedirect )
  {
    fclose( g_pFile );
    g_pFile = 0;
  }

  if( bRedirect )
  {
    char szFile[256];

    GetWindowsDirectory( szFile, 200 );

    strcat( szFile, "\\" );
    strcat( szFile, ( bFullscreen ) ?  "matrixcode_fs.log" : "matrixcode.log" );

    //Open file
    g_pFile = fopen( szFile, "wbc" );
  }
}

/////////////////////////////
// ::CloseLog
// **********
//
// PURPOSE: Close file used for logging
// RETURNS: N/A
///////////////////////////////////////////////////////////////
void CloseLog()
{
  Log( "[CloseLog] Terminating log session" );

  if( g_pFile )
    fclose( g_pFile );

  g_pFile = 0;
}

/////////////////////////////
// ::Log
// *****
//
// PURPOSE: Log string to stdout
// RETURNS: false
///////////////////////////////////////////////////////////////
bool Log( char *pszString, ... )
{
  if( !g_pFile )
    return false;

	//Write timestamp
	static SYSTEMTIME sysTime;
	
	GetLocalTime( &sysTime );

	fprintf( g_pFile, "[%02d:%02d:%02d] ", sysTime.wHour, sysTime.wMinute, sysTime.wSecond );

  va_list arg;

  va_start( arg, pszString );

  vfprintf( g_pFile, pszString, arg );
  fprintf( g_pFile, "\r\n" );

  fflush( g_pFile );

  va_end( arg );

  return false;
}


const char *GetWMAsString( int iMsg )
{
  switch( iMsg )
  {
    case WM_NULL: return "WM_NULL";
    case WM_CREATE: return "WM_CREATE";
    case WM_DESTROY: return "WM_DESTROY";
    case WM_MOVE: return "WM_MOVE";
    case WM_SIZE: return "VM_SIZE";
    case WM_ACTIVATE: return "WM_ACTIVATE";
    case WM_SETFOCUS: return "WM_SETFOCUS";
    case WM_KILLFOCUS: return "WM_KILLFOCUS";
    case WM_ENABLE: return "WM_ENABLE";
    case WM_SETREDRAW: return "WM_SETREDRAW";
    case WM_SETTEXT: return "WM_SETTEXT";
    case WM_GETTEXT: return "WM_GETTEXT";
    case WM_GETTEXTLENGTH: return "WM_GETTEXTLENGTH";
    case WM_PAINT: return "WM_PAINT";
    case WM_CLOSE: return "WM_CLOSE";
    case WM_QUERYENDSESSION: return "WM_QUERYENDSESSION";
    case WM_QUIT: return "WM_QUIT";
    case WM_QUERYOPEN: return "WM_QUERYOPEN";
    case WM_ERASEBKGND: return "WM_ERASEBKGND";
    case WM_SYSCOLORCHANGE: return "WM_SYSCOLORCHANGE";
    case WM_ENDSESSION: return "WM_ENDSESSION";
    case WM_SHOWWINDOW: return "WM_SHOWWINDOW";
    case WM_WININICHANGE: return "WM_WININICHANGE";
    case WM_DEVMODECHANGE: return "WM_DEVMODECHANGE";
    case WM_ACTIVATEAPP: return "WM_ACTIVATEAPP";
    case WM_FONTCHANGE: return "WM_FONTCHANGE";
    case WM_TIMECHANGE: return "WM_TIMECHANGE";
    case WM_CANCELMODE: return "WM_CANCELMODE";
    case WM_SETCURSOR: return "WM_SETCURSOR";
    case WM_MOUSEACTIVATE: return "WM_MOUSEACTIVATE";
    case WM_CHILDACTIVATE: return "WM_CHILDACTIVATE";
    case WM_QUEUESYNC: return "WM_QUEUESYNC";
    case WM_GETMINMAXINFO: return "WM_GETMINMAXINFO";
    case WM_PAINTICON: return "WM_PAINTICON";
    case WM_ICONERASEBKGND: return "WM_ICONERASEBKGND";
    case WM_NEXTDLGCTL: return "WM_NEXTDLGCTL";
    case WM_SPOOLERSTATUS: return "WM_SPOOLERSTATUS";
    case WM_DRAWITEM: return "WM_DRAWITEM";
    case WM_MEASUREITEM: return "WM_MEASUREITEM";
    case WM_DELETEITEM: return "WM_DELETEITEM";
    case WM_VKEYTOITEM: return "WM_VKEYTOITEM";
    case WM_CHARTOITEM: return "WM_CHARTOITEM";
    case WM_SETFONT: return "WM_SETFONT";
    case WM_GETFONT: return "WM_GETFONT";
    case WM_SETHOTKEY: return "WM_SETHOTKEY";
    case WM_GETHOTKEY: return "WM_GETHOTKEY";
    case WM_QUERYDRAGICON: return "WM_QUERYDRAGICON";
    case WM_COMPAREITEM: return "WM_COMPAREITEM";
    case 0x003D: return "WM_GETOBJECT";
    case WM_COMPACTING: return "WM_COMPACTING";
    case WM_COMMNOTIFY: return "WM_COMMNOTIFY";
    case WM_WINDOWPOSCHANGING: return "WM_WINDOWPOSCHANGING";
    case WM_WINDOWPOSCHANGED: return "WM_WINDOWPOSCHANGED";
    case WM_POWER: return "WM_POWER";
    case WM_COPYDATA: return "WM_COPYDATA";
    case WM_CANCELJOURNAL: return "WM_CANCELJOURNAL";
    case WM_NOTIFY: return "WM_NOTIFY";
    case WM_INPUTLANGCHANGEREQUEST: return "WM_INPUTLANGCHANGEREQUEST";
    case WM_INPUTLANGCHANGE: return "WM_INPUTLANGCHANGE";
    case WM_TCARD: return "WM_TCARD";
    case WM_HELP: return "WM_HELP";
    case WM_USERCHANGED: return "WM_HELP";
    case WM_NOTIFYFORMAT: return "WM_NOTIFYFORMAT";
    case WM_CONTEXTMENU: return "WM_CONTEXTMENU";
    case WM_STYLECHANGING: return "WM_STYLECHANGING";
    case WM_STYLECHANGED: return "WM_STYLECHANGED";
    case WM_DISPLAYCHANGE: return "WM_DISPLAYCHANGE";
    case WM_GETICON: return "WM_GETICON";
    case WM_SETICON: return "WM_SETICON";
    case WM_NCCREATE: return "WM_NCCREATE";
    case WM_NCDESTROY: return "WM_NCDESTROY";
    case WM_NCCALCSIZE: return "WM_NCCALCSIZE";
    case WM_NCHITTEST: return "WM_NCHITTEST";
    case WM_NCPAINT: return "WM_NCPAINT";
    case WM_NCACTIVATE: return "WM_NCACTIVATE";
    case WM_GETDLGCODE: return "WM_GETDLGCODE";
    case WM_SYNCPAINT: return "WM_SYNCPAINT";
    case WM_NCMOUSEMOVE: return "WM_NCMOUSEMOVE";
    case WM_NCLBUTTONDOWN: return "WM_NCLBUTTONDOWN";
    case WM_NCLBUTTONUP: return "WM_NCLBUTTONUP";
    case WM_NCLBUTTONDBLCLK: return "WM_NCLBUTTONDBLCLK";
    case WM_NCRBUTTONDOWN: return "WM_NCLBUTTONDOWN";
    case WM_NCRBUTTONUP: return "WM_NCLBUTTONUP";
    case WM_NCRBUTTONDBLCLK: return "WM_NCLBUTTONDBLCLK";
    case WM_NCMBUTTONDOWN: return "WM_NCLBUTTONDOWN";
    case WM_NCMBUTTONUP: return "WM_NCLBUTTONUP";
    case WM_NCMBUTTONDBLCLK: return "WM_NCLBUTTONDBLCLK";
    case WM_KEYDOWN: return "WM_KEYDOWN";
    case WM_KEYUP: return "WM_KEYUP";
    case WM_CHAR: return "WM_CHAR";
    case WM_DEADCHAR: return "WM_DEADCHAR";
    case WM_SYSKEYDOWN: return "WM_SYSKEYDOWN";
    case WM_SYSKEYUP: return "WM_SYSKEYUP";
    case WM_SYSCHAR: return "WM_SYSCHAR";
    case WM_SYSDEADCHAR: return "WM_SYSDEADCHAR";
    case WM_IME_STARTCOMPOSITION: return "WM_IME_STARTCOMPOSITION";
    case WM_IME_ENDCOMPOSITION: return "WM_IME_ENDCOMPOSITION";
    case WM_IME_COMPOSITION: return "WM_IME_COMPOSITION";
    case WM_INITDIALOG: return "WM_INITDIALOG";
    case WM_COMMAND: return "WM_COMMAND";
    case WM_SYSCOMMAND: return "WM_SYSCOMMAND";
    case WM_TIMER: return "WM_TIMER";
    case WM_HSCROLL: return "WM_HSCROLL";
    case WM_VSCROLL: return "WM_VSCROLL";
    case WM_INITMENU: return "WM_INITMENU";
    case WM_INITMENUPOPUP: return "WM_INITMENUPOPUP";
    case WM_MENUSELECT: return "WM_MENUSELECT";
    case WM_MENUCHAR: return "WM_MENUCHAR";
    case WM_ENTERIDLE: return "WM_ENTERIDLE";
    case 0x0122: return "WM_MENURBUTTONUP";
    case 0x0123: return "WM_MENUDRAG";
    case 0x0124: return "WM_MENUGETOBJECT";
    case 0x0125: return "WM_UNINITMENUPOPUP";
    case 0x0126: return "WM_MENUCOMMAND";

    default: break;
  }
  
  return "UNKNOWN";
}


#if 0

case WM_CTLCOLORMSGBOX               0x0132
case WM_CTLCOLOREDIT                 0x0133
case WM_CTLCOLORLISTBOX              0x0134
case WM_CTLCOLORBTN                  0x0135
case WM_CTLCOLORDLG                  0x0136
case WM_CTLCOLORSCROLLBAR            0x0137
case WM_CTLCOLORSTATIC               0x0138


case WM_MOUSEFIRST                   0x0200
case WM_MOUSEMOVE                    0x0200
case WM_LBUTTONDOWN                  0x0201
case WM_LBUTTONUP                    0x0202
case WM_LBUTTONDBLCLK                0x0203
case WM_RBUTTONDOWN                  0x0204
case WM_RBUTTONUP                    0x0205
case WM_RBUTTONDBLCLK                0x0206
case WM_MBUTTONDOWN                  0x0207
case WM_MBUTTONUP                    0x0208
case WM_MBUTTONDBLCLK                0x0209

#if (_WIN32_WINNT >= 0x0400) || (_WIN32_WINDOWS > 0x0400)
case WM_MOUSEWHEEL                   0x020A
case WM_MOUSELAST                    0x020A
#else
case WM_MOUSELAST                    0x0209
#endif /* if (_WIN32_WINNT < 0x0400) */

#if(_WIN32_WINNT >= 0x0400)
case WHEEL_DELTA                     120     /* Value for rolling one detent */
#endif /* _WIN32_WINNT >= 0x0400 */
#if(_WIN32_WINNT >= 0x0400)
case WHEEL_PAGESCROLL                (UINT_MAX) /* Scroll one page */
#endif /* _WIN32_WINNT >= 0x0400 */

case WM_PARENTNOTIFY                 0x0210
case WM_ENTERMENULOOP                0x0211
case WM_EXITMENULOOP                 0x0212

#if(WINVER >= 0x0400)
case WM_NEXTMENU                     0x0213
// end_r_winuser

typedef struct tagMDINEXTMENU
{
    HMENU   hmenuIn;
    HMENU   hmenuNext;
    HWND    hwndNext;
} MDINEXTMENU, * PMDINEXTMENU, FAR * LPMDINEXTMENU;

// begin_r_winuser
case WM_SIZING                       0x0214
case WM_CAPTURECHANGED               0x0215
case WM_MOVING                       0x0216
// end_r_winuser
case WM_POWERBROADCAST               0x0218      // r_winuser pbt
// begin_pbt

case PBT_APMQUERYSUSPEND             0x0000
case PBT_APMQUERYSTANDBY             0x0001

case PBT_APMQUERYSUSPENDFAILED       0x0002
case PBT_APMQUERYSTANDBYFAILED       0x0003

case PBT_APMSUSPEND                  0x0004
case PBT_APMSTANDBY                  0x0005

case PBT_APMRESUMECRITICAL           0x0006
case PBT_APMRESUMESUSPEND            0x0007
case PBT_APMRESUMESTANDBY            0x0008

case PBTF_APMRESUMEFROMFAILURE       0x00000001

case PBT_APMBATTERYLOW               0x0009
case PBT_APMPOWERSTATUSCHANGE        0x000A

case PBT_APMOEMEVENT                 0x000B
case PBT_APMRESUMEAUTOMATIC          0x0012
// end_pbt

// begin_r_winuser
case WM_DEVICECHANGE                 0x0219

#endif /* WINVER >= 0x0400 */

case WM_MDICREATE                    0x0220
case WM_MDIDESTROY                   0x0221
case WM_MDIACTIVATE                  0x0222
case WM_MDIRESTORE                   0x0223
case WM_MDINEXT                      0x0224
case WM_MDIMAXIMIZE                  0x0225
case WM_MDITILE                      0x0226
case WM_MDICASCADE                   0x0227
case WM_MDIICONARRANGE               0x0228
case WM_MDIGETACTIVE                 0x0229


case WM_MDISETMENU                   0x0230
case WM_ENTERSIZEMOVE                0x0231
case WM_EXITSIZEMOVE                 0x0232
case WM_DROPFILES                    0x0233
case WM_MDIREFRESHMENU               0x0234


#if(WINVER >= 0x0400)
case WM_IME_SETCONTEXT               0x0281
case WM_IME_NOTIFY                   0x0282
case WM_IME_CONTROL                  0x0283
case WM_IME_COMPOSITIONFULL          0x0284
case WM_IME_SELECT                   0x0285
case WM_IME_CHAR                     0x0286
#endif /* WINVER >= 0x0400 */
#if(WINVER >= 0x0500)
case WM_IME_REQUEST                  0x0288
#endif /* WINVER >= 0x0500 */
#if(WINVER >= 0x0400)
case WM_IME_KEYDOWN                  0x0290
case WM_IME_KEYUP                    0x0291
#endif /* WINVER >= 0x0400 */


#if(_WIN32_WINNT >= 0x0400)
case WM_MOUSEHOVER                   0x02A1
case WM_MOUSELEAVE                   0x02A3
#endif /* _WIN32_WINNT >= 0x0400 */

case WM_CUT                          0x0300
case WM_COPY                         0x0301
case WM_PASTE                        0x0302
case WM_CLEAR                        0x0303
case WM_UNDO                         0x0304
case WM_RENDERFORMAT                 0x0305
case WM_RENDERALLFORMATS             0x0306
case WM_DESTROYCLIPBOARD             0x0307
case WM_DRAWCLIPBOARD                0x0308
case WM_PAINTCLIPBOARD               0x0309
case WM_VSCROLLCLIPBOARD             0x030A
case WM_SIZECLIPBOARD                0x030B
case WM_ASKCBFORMATNAME              0x030C
case WM_CHANGECBCHAIN                0x030D
case WM_HSCROLLCLIPBOARD             0x030E
case WM_QUERYNEWPALETTE              0x030F
case WM_PALETTEISCHANGING            0x0310
case WM_PALETTECHANGED               0x0311
case WM_HOTKEY                       0x0312

#if(WINVER >= 0x0400)
case WM_PRINT                        0x0317
case WM_PRINTCLIENT                  0x0318

case WM_HANDHELDFIRST                0x0358
case WM_HANDHELDLAST                 0x035F

case WM_AFXFIRST                     0x0360
case WM_AFXLAST                      0x037F
#endif /* WINVER >= 0x0400 */

case WM_PENWINFIRST                  0x0380
case WM_PENWINLAST                   0x038F

#endif