
#ifndef __DDWRAP_H_
#define __DDWRAP_H_


/////////////////////////////
// INCLUDES
///////////////////////////////////////
#include <ddraw.h>
#include <vector>

using namespace std;

#include "matrixclass.h"
#include "flag.h"


#include <multimon.h>



/////////////////////////////
// CLASS DEFINITIONS
///////////////////////////////////////
class DisplayMode
{
  public:

    static char     s_szString[1024];

    //Device
    DWORD           m_iWidth,
                    m_iHeight,
                    m_iBPP;


    char           *ToString();
};

struct PixelFormat
{
  public:

    int           m_iBPP;

    int           m_iRedBits;
    int           m_iGreenBits;
    int           m_iBlueBits;

    int           m_iRedShift;
    int           m_iGreenShift;
    int           m_iBlueShift;
};

class Screen
{
  friend class Settings;

  protected:

    //****** protected data

    //Device information
    GUID                      m_GUID;
    TCHAR                     m_szDesc[200];
    HMONITOR                  m_hMonitor;
    int                       m_iColorType;

    //Dimensions
    int                       m_iOrgHorz,
                              m_iOrgVert,
                              m_iOrgDepth;
    int                       m_iWindowX,
                              m_iWindowY;
    bool                      m_bFullscreen;

    //Watermark logo dimensions
    int                       m_iWmWidth;
    int                       m_iWmHeight;

    //Display modes
    vector<DisplayMode*>     *m_pModes;
    DisplayMode              *m_pCurMode;

    //Matrix
    DWORD                     m_iDensity;
    DWORD                     m_iHighlightDensity;


    //DirectDraw objects
	  LPDIRECTDRAW              m_pDD;
    LPDIRECTDRAWCLIPPER       m_pClipper;
	  LPDIRECTDRAWSURFACE       m_pPrimary;
	  LPDIRECTDRAWSURFACE       m_pBackBuffer;
	  LPDIRECTDRAWSURFACE       m_pOffscreen;
    LPDIRECTDRAWSURFACE       m_pCharOffscreen;
	  DDSURFACEDESC             m_Description;
	  DDSCAPS                   m_DDSCaps;
    DDPIXELFORMAT             m_PixelFormat;
    PixelFormat               m_PixelFormatInfo;

    HWND                      m_hDrawWnd;

    //Matrix
    MatrixClass              *m_pMatrix;

    //Code trace burst
    CodeBurst                 m_CodeBurst;

	//Surface lost flag
	bool                      m_bSurfLost;


    //****** protected methods

    //Pixelformat
    void                      ParsePixelFormat();
    void                      ConvertPixel( unsigned char r, unsigned char g, unsigned char b, unsigned char *pDest );

  public:

    //****** public data

    //Vector holding all screens
    static vector<Screen*>   *s_pScreens;




    //****** public methods

    //Constructors and destructors
                              Screen();
                              ~Screen();

    //Mode selection/enumeration
    bool                      SetMode( int iWidth, int iHeight, int iBPP );
    DisplayMode              *GetCurMode() { return m_pCurMode; }

    
    //Draw frame
    void                      Draw();
    void                      Flip();

    //Open and close
    bool                      Open( HWND hWnd, bool bFullscreen, bool bUseGDI = false );
    void                      Close();

    //Load data
    bool                      Load( void *pData, void *pCharData, void *pMsgData );

    //Access
    char                     *GetName() { return m_szDesc; }
    vector<DisplayMode*>     *GetModes() { return m_pModes; }

    int                       GetDensity() { return m_iDensity; }
    int                       GetHighlightDensity() { return m_iHighlightDensity; }
    void                      SetDensity( int iDensity ) { m_iDensity = ( iDensity < MAX_MATRIX_STRINGS ) ? ( ( iDensity > 0 ) ? iDensity : 0 ) : MAX_MATRIX_STRINGS - 1; }
    void                      SetHighlightDensity( int iHighlightDensity ) { m_iHighlightDensity = ( iHighlightDensity < 100 ) ? ( ( iHighlightDensity > 0 ) ? iHighlightDensity : 0 ) : 100; }


    //Global function for screen enumeration
    friend vector<Screen*>   *EnumScreens();
    friend BOOL WINAPI        DDEnumCallbackEx( GUID* pGuid, LPTSTR pszDesc, LPTSTR pszDriverName, VOID* pContext, HMONITOR hmon );
    friend BOOL WINAPI        DDEnumCallback( GUID *pGuid, LPTSTR pszDesc, LPTSTR pszDriverName, VOID *pContext );
    friend HRESULT WINAPI     DDEnumModesCallback( LPDDSURFACEDESC pDDSurfaceDesc, LPVOID pContext );

	//Flip to GDI surface
	void                      FlipToGDI() { if( m_pDD ) m_pDD->FlipToGDISurface(); }

    //Thread
    friend void               DrawThread( void *pData );
};



#endif
