
/////////////////////////////
// INCLUDES
///////////////////////////////////////
#include <windows.h>
#include <multimon.h>

#include "ddwrap.h"
#include "matrixclass.h"
#include "settings.h"
#include "log.h"

#include <vector>

using namespace std;




/////////////////////////////
// EXTERN GLOBAL DATA
///////////////////////////////////////
extern Settings g_Settings;

//Flags for thread
extern Flag g_flagIsStarted;
extern Flag g_flagSuspend;
extern Flag g_flagIsSuspended;
extern Flag g_flagTerminate;
extern Flag g_flagIsTerminated;

extern bool g_bTerminate;


struct AnimationHeader
{
	public:
		
		unsigned char   id[4];
		unsigned char   version;
		unsigned char   numframes;
		unsigned short  width;
		unsigned short  height;
		unsigned char   blended;
		unsigned char   crap;
};


// MESSAGES
struct MessageLine
{
	public:
    
		char                *m_pszMsg;
		int                  m_iLine;
		int                  m_iLen;
		int                  m_iPrevLen;
};

struct Message
{
	public:
   
		vector<MessageLine*>  m_vpkLines;
		int                   m_iTotalLen;
};


vector<Message*> g_vpkMessages;

int  g_iCurMessage         = 0;
int  g_iNumMessages        = 3;
bool g_bMessageReset       = true;
int *g_piMessageVis        = 0;
int *g_piMessagePos        = 0;
int *g_piMessageWait       = 0;
int  g_iMessageShow        = -1;
int  g_aiCharAbove[1024];
int  g_aiCharAboveNew[1024];
int  g_iMessageDisplay     = -1;
bool g_bMessageForceNum    = false;


/////////////////////////////
// GLOBAL DATA
///////////////////////////////////////
GUID guidNULL = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };




/////////////////////////////
// DisplayMode
///////////////////////////////////////
char DisplayMode::s_szString[1024];

/////////////////////////////
// DisplayMode::ToString
// *********************
//
// PURPOSE: Returns string representation of displaymode data (uses static buffer)
// RETURNS: N/A
///////////////////////////////////////////////////////////////
char *DisplayMode::ToString()
{
	sprintf( s_szString, "%ux%u, %ubit\0", (int)m_iWidth, (int)m_iHeight, (int)m_iBPP );

	return s_szString;
}



/////////////////////////////
// Screen
///////////////////////////////////////
vector<Screen*> *Screen::s_pScreens = 0;

/////////////////////////////
// Screen Constructors
// *******************
//
// PURPOSE: Allocates memory, initalize variables
// RETURNS: N/A
///////////////////////////////////////////////////////////////
Screen::Screen()
{
	//Allocate memory
	m_pModes      = new vector<DisplayMode*>;
	m_pCurMode    = 0;
	m_pMatrix     = 0;

	//Reset variables
	m_pDD            = 0;
	m_pClipper       = 0;
	m_pPrimary       = 0;
	m_pBackBuffer    = 0;
	m_pOffscreen     = 0;
	m_pCharOffscreen = 0;

	m_hDrawWnd       = 0;
	m_bSurfLost      = false;

	m_CodeBurst.m_bActive = false;
}

/////////////////////////////
// Screen Destructors
// ******************
//
// PURPOSE: Deallocates memory
// RETURNS: N/A
///////////////////////////////////////////////////////////////
Screen::~Screen()
{
	//Shutdown any DirectDraw objects
	Close();

	//Deallocate memory
	if( m_pModes )
	{
		for( vector<DisplayMode*>::iterator pNode = m_pModes->begin(); pNode != m_pModes->end(); ++pNode )
		{
			if( *pNode )
				delete *pNode;
		}

		delete m_pModes;
    }

	m_pModes   = 0;
	m_pCurMode = 0;

	if( m_pMatrix )
		delete m_pMatrix, m_pMatrix = 0;
}

/////////////////////////////
// Screen::Open
// ************
//
// PURPOSE: Initalize DirectDraw on this screen
// RETURNS: N/A
///////////////////////////////////////////////////////////////
bool Screen::Open( HWND hWnd, bool bFullscreen, bool bUseGDI )
{
	Log( "[Screen::Open] INFO: Opening screen on device <%s>, %s", GetName(), ( bFullscreen ) ? "fullscreen" : "windowed mode" );

	GUID *pGuid = &m_GUID;

	if( m_GUID == guidNULL )
		pGuid = 0;

	m_bFullscreen = bFullscreen;
	m_hDrawWnd    = hWnd;

	if( !m_pDD )
	{
		if( DD_OK != DirectDrawCreate( pGuid, &m_pDD, 0 ) )
			return Log( "[Screen::Open] ERROR: Unable to initialize DirectDraw on <%s>.\n\nMake sure you have DirectX installed, or go to\nhttp://www.microsoft.com/directx and download the latest version", GetName() );
		Log( "[Screen::Open] INFO: IID_DirectDraw interface createad" );
	}

	if( this == *(s_pScreens->begin()) )
	{
		if( s_pScreens->size() > 1 )
		{
			Log( "[Screen::Open] INFO: Setting cooperative mode, primary device (multimonitor)" );

			HRESULT hres;

			if( DD_OK != ( hres = m_pDD->SetCooperativeLevel( hWnd, DDSCL_SETFOCUSWINDOW ) ) )
			{
				Log( "[Screen::Open] ERROR: SetCooperativeLevel failed, DDSCL_SETFOCUSWINDOW, [0x%x]\n", hres );
				return Log( "[Screen::Open] ERROR: Unable to set Cooperative Mode, focus window (multimonitor %s)", ( bFullscreen ) ? "fullscreen" : "windowed mode" );
			}
  
			if( DD_OK != ( hres = m_pDD->SetCooperativeLevel( hWnd, ( bFullscreen ) ? ( DDSCL_SETDEVICEWINDOW | DDSCL_FULLSCREEN | DDSCL_EXCLUSIVE | DDSCL_ALLOWREBOOT ) : ( DDSCL_NORMAL ) ) ) )
			{
				Log( "[Screen::Open] ERROR: SetCooperativeLevel failed, %s, [0x%x]\n", bFullscreen ? "DDSCL_SETDEVICEWINDOW | DDSCL_FULLSCREEN | DDSCL_EXCLUSIVE | DDSCL_ALLOWREBOOT" : "DDSCL_NORMAL", hres );
				return Log( "[Screen::Open] ERROR: Unable to set Cooperative Mode (single-monitor system)" );
			}
		}
		else
		{
			Log( "[Screen::Open] INFO: Setting cooperative mode, primary device (singlemonitor %s)", ( bFullscreen ) ? "fullscreen" : "windowed mode" );

			HRESULT hres;

			if( DD_OK != ( hres = m_pDD->SetCooperativeLevel( hWnd, ( bFullscreen ) ? ( DDSCL_FULLSCREEN | DDSCL_EXCLUSIVE | DDSCL_ALLOWREBOOT ) : ( DDSCL_NORMAL ) ) ) )
			{
				Log( "[Screen::Open] ERROR: SetCooperativeLevel failed, %s, [0x%x]\n", bFullscreen ? "DDSCL_FULLSCREEN | DDSCL_EXCLUSIVE | DDSCL_ALLOWREBOOT" : "DDSCL_NORMAL", hres );
				return Log("[Screen::Open] ERROR: Unable to set Cooperative Mode (single-monitor system)" );
			}
		}

		Log( "[Screen::Open] INFO: Cooperative mode set" );
	}
	else
	{
		Log( "[Screen::Open] INFO: Setting cooperative mode, secondary device" );

		HRESULT hres;

		if( DD_OK != ( hres = m_pDD->SetCooperativeLevel( hWnd, ( bFullscreen ) ? ( DDSCL_SETFOCUSWINDOW | DDSCL_CREATEDEVICEWINDOW | DDSCL_FULLSCREEN | DDSCL_EXCLUSIVE | DDSCL_ALLOWREBOOT ) : ( DDSCL_SETFOCUSWINDOW | DDSCL_CREATEDEVICEWINDOW | DDSCL_NORMAL ) ) ) )
		{
			Log( "[Screen::Open] ERROR: SetCooperativeLevel failed, %s, [0x%x]\n", bFullscreen ? "DDSCL_SETFOCUSWINDOW | DDSCL_CREATEDEVICEWINDOW | DDSCL_FULLSCREEN | DDSCL_EXCLUSIVE | DDSCL_ALLOWREBOOT" : "DDSCL_SETFOCUSWINDOW | DDSCL_CREATEDEVICEWINDOW | DDSCL_NORMAL", hres );
			return Log( "[Screen::Open] ERROR: Unable to set Cooperative Mode (secondary device, multi-monitor system)" );
		}

		Log( "[Screen::Open] INFO: Cooperative mode set" );
	}

	if( bFullscreen )
	{
		if( !m_pCurMode )
		{
			Log( "[Screen::Open] Null display mode, default fallback invoked" );

			if( !GetModes() )
				return Log( "[Screen::Open] ERROR: No display modes for screen <%s>", GetName() );

			if( !SetMode( 640, 480, 16 ) )
			{
				Log( "[Screen::Open] WARNING: 640x480@16 fallback failed for screen <%s>", GetName() );

				if( !SetMode( 640, 480, 32 ) )
				{
					Log( "[Screen::Open] WARNING: 640x480@32 fallback failed for screen <%s>", GetName() );

					m_pCurMode = *(GetModes()->begin());

					if( !m_pCurMode )
						return Log( "[Screen::Open] ERROR: No display mode in vector for screen <%s>", GetName() );
				}
			}
		}

		if( !g_Settings.m_iKeepRes )
		{
			Log( "[Screen::Open] Setting display mode" );

			if( DD_OK != m_pDD->SetDisplayMode( m_pCurMode->m_iWidth, m_pCurMode->m_iHeight, m_pCurMode->m_iBPP ) )
				return Log( "[Screen::Open] ERROR: Unable to set display mode (fullscreen). Try a diffrent resolution setting" );

			Log( "[Screen::Open] INFO: Display mode set to <%dx%d@%d>", m_pCurMode->m_iWidth, m_pCurMode->m_iHeight, m_pCurMode->m_iBPP );
		}
		else
		{
			Log( "[Screen::Open] Keeping current screen resolution" );

			HDC hdcTemp = GetDC( hWnd );
			int iHorz   = GetDeviceCaps( hdcTemp, HORZRES );
			int iVert   = GetDeviceCaps( hdcTemp, VERTRES );
			int iCurBPP = GetDeviceCaps( hdcTemp, BITSPIXEL );
			ReleaseDC( hWnd, hdcTemp );

			Log( "[Screen::Open] Using current resolution <%dx%d@%d>", iHorz, iVert, iCurBPP );

			if( !SetMode( iHorz, iVert, iCurBPP ) )
			{
				Log( "[Screen::Open] WARNING: unable to use current resolution, fallback invoked" );

				if( !m_pCurMode )
					return Log( "[Screen::Open] ERROR: Unable to set display mode (fullscreen), current resolution unusable, no curmode fallback" );
				
				if( DD_OK != m_pDD->SetDisplayMode( m_pCurMode->m_iWidth, m_pCurMode->m_iHeight, m_pCurMode->m_iBPP ) )
					return Log( "[Screen::Open] ERROR: Unable to set display mode (fullscreen), current resolution unusable, fallback unsuccessful" );
			}

			Log( "[Screen::Open] INFO: Display mode set to <%dx%d@%d>", m_pCurMode->m_iWidth, m_pCurMode->m_iHeight, m_pCurMode->m_iBPP );
		}
	}

	//Create surfaces
	memset( &m_Description, 0, sizeof( DDSURFACEDESC ) );
	memset( &m_Description.ddpfPixelFormat, 0, sizeof( DDPIXELFORMAT ) );

	m_Description.dwSize            = sizeof( DDSURFACEDESC );
	m_Description.dwFlags           = DDSD_CAPS;
	m_Description.ddsCaps.dwCaps    = DDSCAPS_PRIMARYSURFACE;

	if( bFullscreen )
	{
		m_Description.ddsCaps.dwCaps |= DDSCAPS_FLIP | DDSCAPS_COMPLEX;
		m_Description.dwFlags        |= DDSD_BACKBUFFERCOUNT;
		
		m_Description.dwBackBufferCount = 1;
	}


	HRESULT hres;

	if( DD_OK != ( hres = m_pDD->CreateSurface( &m_Description, &m_pPrimary, 0 ) ) )
	{
		Log( "[Screen::Open] ERROR: CreateSurface failed, [0x%x]\n", hres );
		return Log( "[Screen::Open] ERROR: Unable to create primary surface on device <%s>\nMake sure no other application is runnin that uses DirectX, or try a diffrent resolution setting" ,GetName() );
	}

	Log("[Screen::Open] INFO: Primary surface createad" );

	if( !m_bFullscreen )
	{
		if( ( DD_OK != ( hres = m_pDD->CreateClipper( 0, &m_pClipper, 0 ) ) ) || !m_pClipper )
			return Log( "[Screen::Open] ERROR: Unable to create clipper object [0x%x]", hres );
		Log( "[Screen::Open] Clipper object created" );

		if( DD_OK != ( hres = m_pClipper->SetHWnd( 0, hWnd ) ) )
			return Log( "[Screen::Open] ERROR: Unable to assign clipper to window [0x%x]", hres );
		Log( "[Screen::Open] Window set to clipper object" );

		if( DD_OK != ( hres = m_pPrimary->SetClipper( m_pClipper ) ) )
			return Log( "[Screen::Open] ERROR: Unable to assign clipper to primary surface [0x%x]", hres );
		Log( "[Screen::Open] INFO: Clipper assigned to surface" );
	}

	//Get pixel format
	m_Description.dwSize    = sizeof( DDSURFACEDESC );
	m_Description.dwFlags   = DDSD_PIXELFORMAT;
	if( DD_OK != m_pPrimary->GetSurfaceDesc( &m_Description ) )
		return Log("[Screen::Open] ERROR: Unable to get pixel format" );

	memcpy( &m_PixelFormat, &m_Description.ddpfPixelFormat, sizeof( DDPIXELFORMAT ) );

	ParsePixelFormat();


	//Get BackBuffer surface
	if( bFullscreen )
	{
		memset( &m_DDSCaps, 0, sizeof( DDSCAPS ) );

		m_DDSCaps.dwCaps    = DDSCAPS_BACKBUFFER;

		if( DD_OK != ( hres = m_pPrimary->GetAttachedSurface( &m_DDSCaps, &m_pBackBuffer ) ) )
			return Log( "[Screen::Open] ERROR: Unable to create BackBuffer surface (fullscreen) [0x%x]", hres );
		Log( "[Screen::Open] INFO: BackBuffer surface created (fullscreen)" );
	}
	else
	{
		memset( &m_Description, 0, sizeof( DDSURFACEDESC ) );

		m_Description.dwSize          = sizeof( DDSURFACEDESC );
		m_Description.dwFlags         = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
		m_Description.ddsCaps.dwCaps  = DDSCAPS_OFFSCREENPLAIN;
		m_Description.dwWidth         = m_pCurMode->m_iWidth;
		m_Description.dwHeight        = m_pCurMode->m_iHeight;
    
		if( DD_OK != ( hres = m_pDD->CreateSurface( &m_Description, &m_pBackBuffer, 0 ) ) )
			return Log( "[Screen::Open] ERROR: Unable to create BackBuffer surface (not fullscreen), dimensions <%dx%d> [0x%x]", m_pCurMode->m_iWidth, m_pCurMode->m_iHeight, hres );
		Log( "[Screen::Open] INFO: BackBuffer surface created (not fullscreen)" );
	}

	//Now black surface
	DDBLTFX ddbltfx;
	ddbltfx.dwSize        = sizeof( DDBLTFX );
	ddbltfx.dwFillColor   = 0x00000000;

	Log( "[Screen::Open] INFO: Clearing color buffer, first pass" );
	if( DD_OK != ( hres = m_pBackBuffer->Blt( 0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &ddbltfx ) ) )
		Log( "[Screen:Open] WARNING: Unable to clear color buffer, first pass [0x%x]", hres );

	if( bFullscreen )
	{
		Log( "[Screen::Open] INFO: Clearing color buffer, second pass" );

		m_pPrimary->Flip( 0, DDFLIP_WAIT );
		if( DD_OK != ( hres = m_pBackBuffer->Blt( 0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &ddbltfx ) ) )
			Log( "[Screen:Open] WARNING: Unable to clear color buffer, first pass [0x%x]", hres );
	}

	Log( "[Screen::Open] INFO: Screen on device <%s> opened", GetName() );

	return true;
}

/////////////////////////////
// Screen::Close
// *************
//
// PURPOSE: Shutdown any allocated DirectDraw objects
// RETURNS: N/A
///////////////////////////////////////////////////////////////
void Screen::Close()
{
	Log( "[Screen::Close] INFO: Closing screen on device <%s>", GetName() );

	if( m_pDD )
	{
		if( m_pCharOffscreen )
		{
			m_pCharOffscreen->Release();
			Log( "[Screen::Close] INFO: Char offscreen surface released" );
		}
		m_pCharOffscreen = 0;

		if( m_pOffscreen )
		{
			m_pOffscreen->Release();
			Log( "[Screen::Close] INFO: Offscreen surface released" );
		}
		m_pOffscreen = 0;

		if( m_pBackBuffer )
		{
			m_pBackBuffer->Release();
			Log( "[Screen::Close] INFO: BackBuffer surface released" );
		}
		m_pBackBuffer = 0;

		if( m_pPrimary )
		{
			m_pPrimary->Release();
			Log( "[Screen::Close] INFO: Primary surface released" );
		}
		m_pPrimary = 0;

		if( m_pClipper )
		{
			m_pClipper->Release();
			Log( "[Screen::Close] INFO: Clipper released" );
		}
		m_pClipper = 0;

		m_pDD->Release();
		m_pDD = 0;
    
		Log( "[Screen::Close] INFO: IID_DirectDraw interface released" );
	}

	Log( "[Screen::Close] INFO: Screen closed on device <%s>", GetName() );
}

/////////////////////////////
// Screen::Load
// ************
//
// PURPOSE: Loads glyph data to offscreen buffer
// RETURNS: true if successful, false otherwise
///////////////////////////////////////////////////////////////
bool Screen::Load( void *pData, void *pCharData, void *pMsgData )
{
	AnimationHeader header;

	unsigned char *pSrc = (unsigned char*)pData;

	memcpy( &header, pSrc, sizeof( AnimationHeader ) );
	pSrc += sizeof( AnimationHeader );

	if( header.version != 2 )
		return Log( "[Screen::Load] ERROR: Wrong file format version, found <%d>", header.version );

	Log( "[Screen::Load] Glyph dimension [%dx%d]", header.width, header.height );

	MatrixClass::s_iGlyphWidth      = header.width;
	MatrixClass::s_iGlyphHeight     = header.height;
	MatrixClass::s_iNumberOfGlyphs  = ( header.numframes - 1 ) / 2;

	int iSurfWidth  = header.width * ( 1 + MatrixClass::s_iNumberOfGlyphs );
	int iSurfHeight = header.height * 2 * 4 * 3;                    //We need four shades of each glyph, three tints

	if( iSurfWidth <= 0 )
		return Log( "[Screen::Load] ERROR: Invalid width of animation data, got %d", iSurfWidth );

	if( iSurfHeight <= 0 )
		return Log( "[Screen::Load] ERROR: Invalid height of animation data, got %d", iSurfHeight );

	//Allocate offscreen surface
	memset( &m_Description, 0, sizeof( DDSURFACEDESC ) );

	m_Description.dwSize          = sizeof( DDSURFACEDESC );
	m_Description.dwFlags         = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
	m_Description.ddsCaps.dwCaps  = DDSCAPS_OFFSCREENPLAIN;
	m_Description.dwWidth         = iSurfWidth;
	m_Description.dwHeight        = iSurfHeight;
    
	HRESULT hres;

	if( DD_OK != ( hres = m_pDD->CreateSurface( &m_Description, &m_pOffscreen, 0 ) ) )
		return Log( "[Screen::Load] ERROR: Unable to create offscreen surface, dimensions <%dx%d> [0x%x]", iSurfWidth, iSurfHeight, hres );
	Log( "[Screen::Load] INFO: Offscreen surface created, dimensions <%dx%d>", iSurfWidth, iSurfHeight );

	//Now black surface
	DDBLTFX ddbltfx;
	ddbltfx.dwSize        = sizeof( DDBLTFX );
	ddbltfx.dwFillColor   = 0x00000000;

	if( DD_OK != ( hres = m_pOffscreen->Blt( 0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &ddbltfx ) ) )
		Log( "[Screen::Load] WARNING: Unable to clear glyph color buffer [0x%x]", hres );

	//Lock surface
	memset( &m_Description, 0, sizeof( DDSURFACEDESC ) );
	m_Description.dwSize = sizeof( DDSURFACEDESC );

	if( DD_OK != ( hres = m_pOffscreen->Lock( 0, &m_Description, DDLOCK_WAIT | DDLOCK_SURFACEMEMORYPTR, 0 ) ) )
		return Log( "[Screen::Load] Unable to lock offscreen surface [0x%x]", hres );

	unsigned char *pSurface = (unsigned char*)m_Description.lpSurface;
  
	unsigned char *pDest[3];
	unsigned char *pDestShade25[3];
	unsigned char *pDestShade50[3];
	unsigned char *pDestShade75[3];

	int iBytesPP            = m_PixelFormatInfo.m_iBPP / 8;
	int iRealWidth          = m_Description.lPitch;
  
	Log( "[Screen::Load] INFO: Offscreen surface locked, bpp %d, pitch %d", iBytesPP, iRealWidth );
	Log( "[Screen::Load] INFO: Flip flags: horizontal <%s>, vertical <%s>", ( g_Settings.m_iFlipHorz ) ? "true" : "false", ( g_Settings.m_iFlipVert ) ? "true" : "false" );

	//Parse data
	for( int j = 0; j < header.numframes; j++ )
	{
		int y    = ( g_Settings.m_iFlipVert ) ? 0 : ( header.height - 1 );
		int iAdd = ( j < MatrixClass::s_iNumberOfGlyphs ) ? 0 : 1;

		while( true )
		{
			int iXOffset = j - MatrixClass::s_iNumberOfGlyphs * iAdd;

			if( !g_Settings.m_iFlipHorz )
			{
				for( int i = 0; i < 3; i++ )
				{
					pDest[i]         = &pSurface[ ( iXOffset * header.width ) * iBytesPP + ( y + header.height * ( i * 8 + 0 + iAdd ) ) * iRealWidth ];
					pDestShade75[i]  = &pSurface[ ( iXOffset * header.width ) * iBytesPP + ( y + header.height * ( i * 8 + 2 + iAdd ) ) * iRealWidth ];
					pDestShade50[i]  = &pSurface[ ( iXOffset * header.width ) * iBytesPP + ( y + header.height * ( i * 8 + 4 + iAdd ) ) * iRealWidth ];
					pDestShade25[i]  = &pSurface[ ( iXOffset * header.width ) * iBytesPP + ( y + header.height * ( i * 8 + 6 + iAdd ) ) * iRealWidth ];
				}
			}
			else
			{
				for( int i = 0; i < 3; i++ )
				{
					pDest[i]         = &pSurface[ ( ( iXOffset + 1 ) * header.width - 1 ) * iBytesPP + ( y + header.height * ( i * 8 + 0 + iAdd ) ) * iRealWidth ];
					pDestShade75[i]  = &pSurface[ ( ( iXOffset + 1 ) * header.width - 1 ) * iBytesPP + ( y + header.height * ( i * 8 + 2 + iAdd ) ) * iRealWidth ];
					pDestShade50[i]  = &pSurface[ ( ( iXOffset + 1 ) * header.width - 1 ) * iBytesPP + ( y + header.height * ( i * 8 + 4 + iAdd ) ) * iRealWidth ];
					pDestShade25[i]  = &pSurface[ ( ( iXOffset + 1 ) * header.width - 1 ) * iBytesPP + ( y + header.height * ( i * 8 + 6 + iAdd ) ) * iRealWidth ];
				}
			}

			for( int x = 0; x < header.width; x++ )
			{
				//Read one pixel
				unsigned char pixelR = *pSrc++;
				unsigned char pixelG = *pSrc++;
				unsigned char pixelB = *pSrc++;

				//Convert to current pixel format
				ConvertPixel( pixelG, pixelR, pixelB, pDest[0] );
				ConvertPixel( unsigned char( (float)pixelG * 0.75f ), unsigned char( (float)pixelR * 0.75f ), unsigned char( (float)pixelB * 0.75f ), pDestShade75[0] );
				ConvertPixel( unsigned char( (float)pixelG * 0.50f ), unsigned char( (float)pixelR * 0.50f ), unsigned char( (float)pixelB * 0.50f ), pDestShade50[0] );
				ConvertPixel( unsigned char( (float)pixelG * 0.25f ), unsigned char( (float)pixelR * 0.25f ), unsigned char( (float)pixelB * 0.25f ), pDestShade25[0] );

				ConvertPixel( pixelR, pixelG, pixelB, pDest[1] );
				ConvertPixel( unsigned char( (float)pixelR * 0.75f ), unsigned char( (float)pixelG * 0.75f ), unsigned char( (float)pixelB * 0.75f ), pDestShade75[1] );
				ConvertPixel( unsigned char( (float)pixelR * 0.50f ), unsigned char( (float)pixelG * 0.50f ), unsigned char( (float)pixelB * 0.50f ), pDestShade50[1] );
				ConvertPixel( unsigned char( (float)pixelR * 0.25f ), unsigned char( (float)pixelG * 0.25f ), unsigned char( (float)pixelB * 0.25f ), pDestShade25[1] );

				ConvertPixel( pixelR, pixelB, pixelG, pDest[2] );
				ConvertPixel( unsigned char( (float)pixelR * 0.75f ), unsigned char( (float)pixelB * 0.75f ), unsigned char( (float)pixelG * 0.75f ), pDestShade75[2] );
				ConvertPixel( unsigned char( (float)pixelR * 0.50f ), unsigned char( (float)pixelB * 0.50f ), unsigned char( (float)pixelG * 0.50f ), pDestShade50[2] );
				ConvertPixel( unsigned char( (float)pixelR * 0.25f ), unsigned char( (float)pixelB * 0.25f ), unsigned char( (float)pixelG * 0.25f ), pDestShade25[2] );

				if( !g_Settings.m_iFlipHorz )
				{
					for( int i = 0; i < 3; i++ )
					{
						pDest[i]         += iBytesPP;
						pDestShade75[i]  += iBytesPP;
						pDestShade50[i]  += iBytesPP;
						pDestShade25[i]  += iBytesPP;
					}
				}
				else
				{
					for( int i = 0; i < 3; i++ )
					{
						pDest[i]         -= iBytesPP;
						pDestShade75[i]  -= iBytesPP;
						pDestShade50[i]  -= iBytesPP;
						pDestShade25[i]  -= iBytesPP;
					}
				}
			}

			if( g_Settings.m_iFlipVert )
			{
				y++;

				if( y >= header.height )
					break;
			}
			else
			{
				if( y <= 0 )
					break;

				y--;
			}
		}
	}

	Log( "[Screen::Load] INFO: Glyphs loaded" );

  m_pOffscreen->Unlock( 0 );


  pSrc = (unsigned char*)pCharData;

	memcpy( &header, pSrc, sizeof( AnimationHeader ) );
  pSrc += sizeof( AnimationHeader );

	if( header.version != 2 )
    return Log( "[Screen::Load] ERROR: Wrong file format version [char], found <%d>", header.version );

  Log( "[Screen::Load] Char dimension [%dx%d]", header.width, header.height );

  iSurfWidth  = header.width;
  iSurfHeight = header.height * header.numframes;

  if( iSurfWidth <= 0 )
    return Log( "[Screen::Load] ERROR: Invalid width of char animation data, got %d", iSurfWidth );

  if( iSurfHeight <= 0 )
    return Log( "[Screen::Load] ERROR: Invalid height of char animation data, got %d", iSurfHeight );

  //Allocate offscreen surface
  memset( &m_Description, 0, sizeof( DDSURFACEDESC ) );

  m_Description.dwSize          = sizeof( DDSURFACEDESC );
  m_Description.dwFlags         = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
  m_Description.ddsCaps.dwCaps  = DDSCAPS_OFFSCREENPLAIN;
  m_Description.dwWidth         = iSurfWidth;
  m_Description.dwHeight        = iSurfHeight;

  if( DD_OK != m_pDD->CreateSurface( &m_Description, &m_pCharOffscreen, 0 ) )
    return Log( "[Screen::Load] ERROR: Unable to create char offscreen surface, dimensions <%dx%d>", iSurfWidth, iSurfHeight );
  Log( "[Screen::Load] INFO: Char offscreen surface created, dimensions <%dx%d>", iSurfWidth, iSurfHeight );

  //Now black surface
  ddbltfx.dwSize        = sizeof( DDBLTFX );
  ddbltfx.dwFillColor   = 0x00000000;

	m_pCharOffscreen->Blt( 0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &ddbltfx );

  //Lock surface
	memset( &m_Description, 0, sizeof( DDSURFACEDESC ) );
	m_Description.dwSize = sizeof( DDSURFACEDESC );

  if( DD_OK != m_pCharOffscreen->Lock( 0, &m_Description, DDLOCK_WAIT | DDLOCK_SURFACEMEMORYPTR, 0 ) )
    return Log( "[Screen::Load] Unable to lock char offscreen surface" );

  pSurface = (unsigned char*)m_Description.lpSurface;

  iBytesPP            = m_PixelFormatInfo.m_iBPP / 8;
	iRealWidth          = m_Description.lPitch;

  //Parse data
  for( j = header.numframes - 1; j >= 0; --j )
	{
    for( int y = ( header.height - 1 ); y >= 0; --y )
      for( int x = 0; x < header.width; x++ )
      {
        //Read one pixel
        unsigned char pixelG = *pSrc++;
        unsigned char pixelR = *pSrc++;
        unsigned char pixelB = *pSrc++;

        //Convert to current pixel format
        ConvertPixel( pixelG, pixelR, pixelB, &pSurface[ ( j * header.height + y ) * iRealWidth + x * iBytesPP ] );
      }
	}

  Log( "[Screen::Load] INFO: Chars loaded" );

  m_pCharOffscreen->Unlock( 0 );



  if( m_pMatrix )
    delete m_pMatrix;

  m_pMatrix = new MatrixClass( ( m_pCurMode->m_iWidth / MatrixClass::s_iGlyphWidth ) + 2, ( m_pCurMode->m_iHeight / MatrixClass::s_iGlyphHeight ) + 2 );

  for( int i = 0; i < ( m_pMatrix->m_iMatrixWidth * m_pMatrix->m_iMatrixHeight ); i++ )
  {
    if( ( rand() % 100 ) < 5 )
      m_pMatrix->m_pMatrix[i].m_iGlyph  = m_pMatrix->s_iNumberOfGlyphs ? ( rand() % m_pMatrix->s_iNumberOfGlyphs ) : 0;
    else
      m_pMatrix->m_pMatrix[i].m_iGlyph  = ( m_pMatrix->s_iNumberOfGlyphs ? ( rand() % m_pMatrix->s_iNumberOfGlyphs ) : 0 ) + m_pMatrix->s_iNumberOfGlyphs;

    m_pMatrix->m_pMatrix[i].m_iVisible  = 0;
    m_pMatrix->m_pMatrix[i].m_iAge      = 0;
    m_pMatrix->m_pMatrix[i].m_iTTL      = rand() % MAX_GLYPH_AGE;
  }

  for( i = 0; i < m_iDensity; i++ )
  {
    //Spawn new string
    m_pMatrix->m_Strings[i].m_iX    = m_pMatrix->m_iMatrixWidth ? ( rand() % m_pMatrix->m_iMatrixWidth ) : 0;
    m_pMatrix->m_Strings[i].m_iY    = rand() % ( m_pMatrix->m_iMatrixHeight + 30 );
    m_pMatrix->m_Strings[i].m_iLen  = 10 + ( rand() % 35 );
  }



  //Parse messages
  if( pMsgData && ( g_Settings.m_iUseMessages > 0 ) )
  {
	Log( "[Screen::Load] parsing messages" );

    char *pszData = (char*)pMsgData;

    while( *pszData )
    {
      char szMsg[1024];
      int i = 0;

      while( *pszData && ( *pszData != '\n' ) && ( *pszData != '\r' ) )
        szMsg[i++] = *pszData++;

      szMsg[i] = 0;

			if( ( strlen( szMsg ) > 0 ) && ( szMsg[0] != '#' ) )
			{
        //Check message format
        for( int i = 0; i < strlen( szMsg ); ++i )
        {
          if( ( szMsg[i] >= 'a' ) && ( szMsg[i] <= 'z' ) )
            szMsg[i] += int( 'A' - 'a' );

          if( ( ( szMsg[i] < 'A' ) || ( szMsg[i] > 'Z' ) ) &&
			  ( ( szMsg[i] < '0' ) || ( szMsg[i] > '9' ) ) &&
              ( szMsg[i] != '.' ) && ( szMsg[i] != ',' ) && ( szMsg[i] != '*' ) &&
			  ( szMsg[i] != ':' ) && ( szMsg[i] != ';' ) && ( szMsg[i] != '?' ) &&
			  ( szMsg[i] != '!' ) && ( szMsg[i] != '-' ) && ( szMsg[i] != '_' ) &&
			  ( szMsg[i] != '"' ) && ( szMsg[i] != '^' ) && ( szMsg[i] != '\'' ) &&
			  ( szMsg[i] != '&' ) && ( szMsg[i] != '#' ) && ( szMsg[i] != '=' ) &&
			  ( szMsg[i] != '+' ) && ( szMsg[i] != '~' ) && ( szMsg[i] != '$' ) &&
			  ( szMsg[i] != '@' ) && ( szMsg[i] != '|' ) && ( szMsg[i] != '%' ) &&
			  ( szMsg[i] != '<' ) && ( szMsg[i] != '>' ) && ( szMsg[i] != '(' ) &&
			  ( szMsg[i] != ')' ) && ( szMsg[i] != '[' ) && ( szMsg[i] != ']' ) &&
			  ( szMsg[i] != '{' ) && ( szMsg[i] != '}' ) && ( szMsg[i] != '/' ) &&
			  ( szMsg[i] != '\\' ) )
            szMsg[i] = ' ';
        }

		//Log( "[Screen::Load] parsing message [%s]", szMsg );

        Message *pkMsg = new Message;

        int iMsgLen = strlen( szMsg );
        int iCurPos = 0;

        //Replace all backslash (hardcoded linebreak) with null
        for( int iPos = 0; iPos < iMsgLen; ++iPos )
          if( szMsg[iPos] == '*' )
            szMsg[iPos] = 0;

        while( iCurPos < iMsgLen )
        {
          int iThisAdd = strlen( &szMsg[iCurPos] );

          if( strlen( &szMsg[iCurPos] ) > m_pMatrix->m_iMatrixWidth - 2 )
          {
            //Split message in lines
            int iStart = iCurPos;
            int iStop  = iCurPos + strlen( &szMsg[iCurPos] ) - 1;

            while( iStart < iStop )
            {
              if( szMsg[ iStart + m_pMatrix->m_iMatrixWidth - 2 ] != ' ' )
              {
                //Back up until last separating character
                int iLen = m_pMatrix->m_iMatrixWidth - 2;

                while( ( iLen > 0 ) && ( szMsg[ iStart + iLen ] != ' ' ) ) iLen--;
    
                if( iLen > 0 )
                {
                  szMsg[ iStart + iLen ] = 0;

                  MessageLine *pkLine = new MessageLine;

                  pkLine->m_iLen      = strlen( &szMsg[ iStart ] );
                  pkLine->m_iPrevLen  = pkMsg->m_vpkLines.size() ? ( pkMsg->m_vpkLines[ pkMsg->m_vpkLines.size() - 1 ]->m_iPrevLen + pkMsg->m_vpkLines[ pkMsg->m_vpkLines.size() - 1 ]->m_iLen ) : 0;
                  pkLine->m_iLine     = pkMsg->m_vpkLines.size() ? ( pkMsg->m_vpkLines[ pkMsg->m_vpkLines.size() - 1 ]->m_iLine + 1 ) : 0;
                  pkLine->m_pszMsg    = strdup( &szMsg[ iStart ] );

                  pkMsg->m_vpkLines.push_back( pkLine );

                  iStart += iLen + 1;

                  //Log( "[Screen::Load]   added line [%s]", pkLine->m_pszMsg );
                }
                else
                {
                  iLen = m_pMatrix->m_iMatrixWidth - 2;

                  char cTemp = szMsg[ iStart + iLen ];

                  szMsg[ iStart + iLen ] = 0;

                  MessageLine *pkLine = new MessageLine;

                  pkLine->m_iLen      = strlen( &szMsg[ iStart ] );
                  pkLine->m_iPrevLen  = pkMsg->m_vpkLines.size() ? ( pkMsg->m_vpkLines[ pkMsg->m_vpkLines.size() - 1 ]->m_iPrevLen + pkMsg->m_vpkLines[ pkMsg->m_vpkLines.size() - 1 ]->m_iLen ) : 0;
                  pkLine->m_iLine     = pkMsg->m_vpkLines.size() ? ( pkMsg->m_vpkLines[ pkMsg->m_vpkLines.size() - 1 ]->m_iLine + 1 ) : 0;
                  pkLine->m_pszMsg    = strdup( &szMsg[ iStart ] );

                  pkMsg->m_vpkLines.push_back( pkLine );

                  szMsg[ iStart + iLen ] = cTemp;

                  iStart += iLen;

                  //Log( "[Screen::Load]   added line [%s]", pkLine->m_pszMsg );
                }
              }
              else
              {
                szMsg[ iStart + m_pMatrix->m_iMatrixWidth - 2 ] = 0;

                MessageLine *pkLine = new MessageLine;

                pkLine->m_iLen      = strlen( &szMsg[ iStart ] );
                pkLine->m_iPrevLen  = pkMsg->m_vpkLines.size() ? ( pkMsg->m_vpkLines[ pkMsg->m_vpkLines.size() - 1 ]->m_iPrevLen + pkMsg->m_vpkLines[ pkMsg->m_vpkLines.size() - 1 ]->m_iLen ) : 0;
                pkLine->m_iLine     = pkMsg->m_vpkLines.size() ? ( pkMsg->m_vpkLines[ pkMsg->m_vpkLines.size() - 1 ]->m_iLine + 1 ) : 0;
                pkLine->m_pszMsg    = strdup( &szMsg[ iStart ] );

                pkMsg->m_vpkLines.push_back( pkLine );

                iStart += m_pMatrix->m_iMatrixWidth - 1;
  
                //Log( "[Screen::Load]   added line [%s]", pkLine->m_pszMsg );
              }
            }
          }
          else
          {
            MessageLine *pkLine = new MessageLine;

            pkLine->m_iLen      = strlen( &szMsg[ iCurPos ] );
            pkLine->m_iPrevLen  = pkMsg->m_vpkLines.size() ? ( pkMsg->m_vpkLines[ pkMsg->m_vpkLines.size() - 1 ]->m_iPrevLen + pkMsg->m_vpkLines[ pkMsg->m_vpkLines.size() - 1 ]->m_iLen ) : 0;
            pkLine->m_iLine     = pkMsg->m_vpkLines.size() ? ( pkMsg->m_vpkLines[ pkMsg->m_vpkLines.size() - 1 ]->m_iLine + 1 ) : 0;
            pkLine->m_pszMsg    = strdup( &szMsg[ iCurPos ] );

            pkMsg->m_vpkLines.push_back( pkLine );

            //Log( "[Screen::Load]   single line message [%s]", pkLine->m_pszMsg );
          }

          iCurPos += iThisAdd + 1;
        }

        pkMsg->m_iTotalLen = pkMsg->m_vpkLines[ pkMsg->m_vpkLines.size() - 1 ]->m_iPrevLen + pkMsg->m_vpkLines[ pkMsg->m_vpkLines.size() - 1 ]->m_iLen;

				g_vpkMessages.push_back( pkMsg );
			}

      while( *pszData && ( ( *pszData == '\n' ) || ( *pszData == '\r' ) ) )
        pszData++;
    }
  
    if( g_Settings.m_iMessageRandom )
      g_iCurMessage = g_vpkMessages.size() ? ( rand() % g_vpkMessages.size() ) : 0;
	else
      g_iCurMessage = 0;

	Log( "[Screen::Load] %d messages parsed", g_vpkMessages.size() );
  }

  return true;
}

/////////////////////////////
// Screen::Draw
// ************
//
// PURPOSE: Draw matrix
// RETURNS: N/A
///////////////////////////////////////////////////////////////
void Screen::Draw()
{
  static unsigned long lastDisplayTime = 0;

  if( !m_pMatrix )
    return;

  RECT rc = { 0, 0, 0, 0 };

  int iDisplaceX = -int( ( (float)g_Settings.m_iDisplaceX / 100.0f ) * (float)m_pMatrix->s_iGlyphWidth );
  int iDisplaceY = -int( ( (float)g_Settings.m_iDisplaceY / 100.0f ) * (float)m_pMatrix->s_iGlyphWidth );

  for( unsigned int i = 0; i < m_iDensity; i++ )
  {
    if( m_pMatrix->m_Strings[i].m_iMove )
    {
      m_pMatrix->m_Strings[i].m_iMove = 0;
      m_pMatrix->m_Strings[i].m_iY++;
    }
    else
      m_pMatrix->m_Strings[i].m_iMove = 1;

    if( m_pMatrix->m_Strings[i].m_iY - m_pMatrix->m_Strings[i].m_iLen >= m_pMatrix->m_iMatrixHeight )
    {
      //Spawn new string
      m_pMatrix->m_Strings[i].m_iX   =  m_pMatrix->m_iMatrixWidth ? ( rand() % m_pMatrix->m_iMatrixWidth ) : 0;
      m_pMatrix->m_Strings[i].m_iY   = -( rand() % 5 ) - 1;
      m_pMatrix->m_Strings[i].m_iLen = 10 + ( rand() % 35 );
    }
    else if( m_pMatrix->m_Strings[i].m_iY >= 0 )
    {
      int loop = 0;

      while( ( m_pMatrix->m_Strings[i].m_iY - loop >= 0 ) && ( loop < m_pMatrix->m_Strings[i].m_iLen ) )
      {
        if( m_pMatrix->m_Strings[i].m_iY - loop < m_pMatrix->m_iMatrixHeight )
        {
          if( loop < m_pMatrix->m_Strings[i].m_iLen - 3 )
            m_pMatrix->m_pMatrix[ m_pMatrix->m_Strings[i].m_iX + ( m_pMatrix->m_Strings[i].m_iY - loop ) * m_pMatrix->m_iMatrixWidth ].m_iVisible = 4;
          else if( loop < m_pMatrix->m_Strings[i].m_iLen - 2 )
            m_pMatrix->m_pMatrix[ m_pMatrix->m_Strings[i].m_iX + ( m_pMatrix->m_Strings[i].m_iY - loop ) * m_pMatrix->m_iMatrixWidth ].m_iVisible = 3;
          else if( loop < m_pMatrix->m_Strings[i].m_iLen - 1 )
            m_pMatrix->m_pMatrix[ m_pMatrix->m_Strings[i].m_iX + ( m_pMatrix->m_Strings[i].m_iY - loop ) * m_pMatrix->m_iMatrixWidth ].m_iVisible = 2;
          else
            m_pMatrix->m_pMatrix[ m_pMatrix->m_Strings[i].m_iX + ( m_pMatrix->m_Strings[i].m_iY - loop ) * m_pMatrix->m_iMatrixWidth ].m_iVisible = 1;
        }

        loop++;
      }
    }
  }

  for( int y = m_pMatrix->m_iMatrixHeight - 1; y >= 0; y-- )
  {
    int iYDest = y * m_pMatrix->s_iGlyphHeight + iDisplaceY;
    int iYMult  = y * m_pMatrix->m_iMatrixWidth;

    for( int x = 0; x < m_pMatrix->m_iMatrixWidth; x++ )
    {
      int iOffset = x + iYMult;
      int iXDest  = x * m_pMatrix->s_iGlyphWidth + iDisplaceX;
      int iGlyph  = m_pMatrix->m_pMatrix[ iOffset ].m_iGlyph;

      if( iGlyph < m_pMatrix->s_iNumberOfGlyphs )
        rc.left = ( iGlyph                                ) * m_pMatrix->s_iGlyphWidth;
      else
        rc.left = ( iGlyph - m_pMatrix->s_iNumberOfGlyphs ) * m_pMatrix->s_iGlyphWidth;

      rc.right   = rc.left + m_pMatrix->s_iGlyphWidth;

      int iMultiplier = ( g_Settings.m_iColorTint == COLOR_TINT_RED ) ? 0 : ( ( g_Settings.m_iColorTint == COLOR_TINT_GREEN ) ? 8 : 16 );

      if( m_pMatrix->m_pMatrix[ iOffset ].m_iVisible )
        rc.top    = m_pMatrix->s_iGlyphHeight * ( iMultiplier + ( 4 - m_pMatrix->m_pMatrix[ iOffset ].m_iVisible ) * 2 + ( ( iGlyph < m_pMatrix->s_iNumberOfGlyphs ) ? 0 : 1 ) );
      else
      {
        rc.left   = m_pMatrix->s_iNumberOfGlyphs * m_pMatrix->s_iGlyphWidth;
        rc.right  = rc.left + m_pMatrix->s_iGlyphWidth;

        rc.top    = 0;
      }

      rc.bottom = rc.top + m_pMatrix->s_iGlyphWidth;

      if( iXDest < 0 )
      {
        rc.left -= iXDest;
        iXDest = 0;
      }

      if( iYDest < 0 )
      {
        rc.top -= iYDest;
        iYDest = 0;
      }

      if( ( iXDest < (int)m_pCurMode->m_iWidth ) && ( iYDest < (int)m_pCurMode->m_iHeight ) )
      {
        if( iXDest + m_pMatrix->s_iGlyphWidth >= m_pCurMode->m_iWidth )
          rc.right -= ( iXDest + m_pMatrix->s_iGlyphWidth - m_pCurMode->m_iWidth ) + 1;

        if( iYDest + m_pMatrix->s_iGlyphHeight >= m_pCurMode->m_iHeight )
          rc.bottom -= ( iYDest + m_pMatrix->s_iGlyphHeight - m_pCurMode->m_iHeight ) + 1;
        
        HRESULT hres;
        if( DD_OK != ( hres = m_pBackBuffer->BltFast( iXDest, iYDest, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT ) ) )
        {
          if( !g_flagSuspend.IsSet() && !g_flagTerminate.IsSet() )
          {
            if( hres == DDERR_SURFACELOST )
            {
			  if( !g_bTerminate )
			  {
				if( !m_bSurfLost )
                  Log( "[Screen::Draw] WARNING: BltFast returned DDERR_SURFACELOST on screen %s [not restoring surfaces]", m_szDesc );

				m_bSurfLost = true;

				return;
                //if( m_bFullscreen )
                  //m_pPrimary->Restore();
			  }
            }
          }
          else
            return;
        }
      }

      if( y < m_pMatrix->m_iMatrixHeight - 1 )
      {
        if( m_pMatrix->m_pMatrix[ iOffset ].m_iGlyph < m_pMatrix->s_iNumberOfGlyphs )
        {
          m_pMatrix->m_pMatrix[ iOffset ].m_iGlyph += m_pMatrix->s_iNumberOfGlyphs;

          if( m_pMatrix->m_pMatrix[ iOffset + m_pMatrix->m_iMatrixWidth ].m_iGlyph >= m_pMatrix->s_iNumberOfGlyphs )
            m_pMatrix->m_pMatrix[ iOffset + m_pMatrix->m_iMatrixWidth ].m_iGlyph -= m_pMatrix->s_iNumberOfGlyphs;
        }
      }

      m_pMatrix->m_pMatrix[ iOffset ].m_iAge++;
      if( m_pMatrix->m_pMatrix[ iOffset ].m_iAge > m_pMatrix->m_pMatrix[ iOffset ].m_iTTL )
      {
        if( ( ( rand() % 100 ) < (int)m_iHighlightDensity ) && ( y < (int)( (float)m_pMatrix->m_iMatrixHeight * 1.8f / 3.0f ) ) )
          m_pMatrix->m_pMatrix[ iOffset ].m_iGlyph = m_pMatrix->s_iNumberOfGlyphs ? ( rand() % m_pMatrix->s_iNumberOfGlyphs ) : 0;
        else
          m_pMatrix->m_pMatrix[ iOffset ].m_iGlyph = ( m_pMatrix->s_iNumberOfGlyphs ? ( rand() % m_pMatrix->s_iNumberOfGlyphs ) : 0 ) + m_pMatrix->s_iNumberOfGlyphs;

        m_pMatrix->m_pMatrix[ iOffset ].m_iAge = 0;
        m_pMatrix->m_pMatrix[ iOffset ].m_iTTL = rand() % MAX_GLYPH_AGE;
      }

      m_pMatrix->m_pMatrix[ iOffset ].m_iVisible = 0;
    }
  }


  if( g_Settings.m_iCodeTrace )
  {
	  if( m_CodeBurst.m_iActivateTimestamp == -1 )
        m_CodeBurst.m_iActivateTimestamp = GetTickCount() + 2 * ( rand() % ( 5 + abs( 100 - g_Settings.m_iCodeTraceDensity ) * 400 ) );

	  if( m_bFullscreen && m_CodeBurst.m_bActive )
	  {
		bool bActive = false;

		int iX, iY;

		//Draw left sides
		for( iX = m_CodeBurst.m_iX - m_CodeBurst.m_iRadii; ( iX < m_CodeBurst.m_iX ) && ( iX < ( m_CodeBurst.m_iX - m_CodeBurst.m_iRadii + 3 ) ); iX++ )
		{
		  if( iX >= 0 )
		  {
			bActive = true;

			//Draw this edge
			for( iY = m_CodeBurst.m_iY - m_CodeBurst.m_iRadii; iY < m_CodeBurst.m_iY + m_CodeBurst.m_iRadii; iY++ )
			{
			  if( ( iY >= 0 ) && ( iY < m_pMatrix->m_iMatrixHeight ) )
			  {
				int iYDest = iY * m_pMatrix->s_iGlyphHeight + iDisplaceY;
				int iXDest  = iX * m_pMatrix->s_iGlyphWidth + iDisplaceX;

				int iGlyph  = m_pMatrix->m_pMatrix[ iX + iY * m_pMatrix->m_iMatrixWidth ].m_iGlyph;

				if( iGlyph >= m_pMatrix->s_iNumberOfGlyphs )
				  iGlyph -= m_pMatrix->s_iNumberOfGlyphs;

				rc.left  = iGlyph * m_pMatrix->s_iGlyphWidth;
				rc.right = rc.left + m_pMatrix->s_iGlyphWidth;

				int iMultiplier = ( g_Settings.m_iColorTint == COLOR_TINT_RED ) ? 0 : ( ( g_Settings.m_iColorTint == COLOR_TINT_GREEN ) ? 8 : 16 );

				rc.top    = m_pMatrix->s_iGlyphHeight * ( iMultiplier + ( ( iGlyph < m_pMatrix->s_iNumberOfGlyphs ) ? 0 : 1 ) );
				rc.bottom = rc.top + m_pMatrix->s_iGlyphWidth;

				if( iXDest < 0 )
				{
				  rc.left -= iXDest;
				  iXDest = 0;
				}

				if( iYDest < 0 )
				{
				  rc.top -= iYDest;
				  iYDest = 0;
				}

				if( ( iXDest < (int)m_pCurMode->m_iWidth ) && ( iYDest < (int)m_pCurMode->m_iHeight ) )
				{
				  if( iXDest + m_pMatrix->s_iGlyphWidth >= m_pCurMode->m_iWidth )
					rc.right -= ( iXDest + m_pMatrix->s_iGlyphWidth - m_pCurMode->m_iWidth ) + 1;

				  if( iYDest + m_pMatrix->s_iGlyphHeight >= m_pCurMode->m_iHeight )
					rc.bottom -= ( iYDest + m_pMatrix->s_iGlyphHeight - m_pCurMode->m_iHeight ) + 1;
        
				  m_pBackBuffer->BltFast( iXDest, iYDest, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );
				}
			  }
			}
		  }
		}

		//Draw right sides
		for( iX = m_CodeBurst.m_iX + m_CodeBurst.m_iRadii; ( iX > m_CodeBurst.m_iX ) && ( iX > ( m_CodeBurst.m_iX + m_CodeBurst.m_iRadii - 3 ) ); iX-- )
		{
		  if( iX < m_pMatrix->m_iMatrixWidth )
		  {
			bActive = true;

			//Draw this edge
			for( iY = m_CodeBurst.m_iY - m_CodeBurst.m_iRadii; iY < m_CodeBurst.m_iY + m_CodeBurst.m_iRadii; iY++ )
			{
			  if( ( iY >= 0 ) && ( iY < m_pMatrix->m_iMatrixHeight ) )
			  {
				int iYDest = iY * m_pMatrix->s_iGlyphHeight + iDisplaceY;
				int iXDest  = iX * m_pMatrix->s_iGlyphWidth + iDisplaceX;

				int iGlyph  = m_pMatrix->m_pMatrix[ iX + iY * m_pMatrix->m_iMatrixWidth ].m_iGlyph;

				if( iGlyph >= m_pMatrix->s_iNumberOfGlyphs )
				  iGlyph -= m_pMatrix->s_iNumberOfGlyphs;

				rc.left  = iGlyph * m_pMatrix->s_iGlyphWidth;
				rc.right = rc.left + m_pMatrix->s_iGlyphWidth;

				int iMultiplier = ( g_Settings.m_iColorTint == COLOR_TINT_RED ) ? 0 : ( ( g_Settings.m_iColorTint == COLOR_TINT_GREEN ) ? 8 : 16 );

				rc.top    = m_pMatrix->s_iGlyphHeight * ( iMultiplier + ( ( iGlyph < m_pMatrix->s_iNumberOfGlyphs ) ? 0 : 1 ) );
				rc.bottom = rc.top + m_pMatrix->s_iGlyphWidth;

				if( iXDest < 0 )
				{
				  rc.left -= iXDest;
				  iXDest = 0;
				}

				if( iYDest < 0 )
				{
				  rc.top -= iYDest;
				  iYDest = 0;
				}

				if( ( iXDest < (int)m_pCurMode->m_iWidth ) && ( iYDest < (int)m_pCurMode->m_iHeight ) )
				{
				  if( iXDest + m_pMatrix->s_iGlyphWidth >= m_pCurMode->m_iWidth )
					rc.right -= ( iXDest + m_pMatrix->s_iGlyphWidth - m_pCurMode->m_iWidth ) + 1;

				  if( iYDest + m_pMatrix->s_iGlyphHeight >= m_pCurMode->m_iHeight )
					rc.bottom -= ( iYDest + m_pMatrix->s_iGlyphHeight - m_pCurMode->m_iHeight ) + 1;
        
				  m_pBackBuffer->BltFast( iXDest, iYDest, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );
				}
			  }
			}
		  }
		}

		//Draw top sides
		for( iY = m_CodeBurst.m_iY - m_CodeBurst.m_iRadii; ( iY < m_CodeBurst.m_iY ) && ( iY < ( m_CodeBurst.m_iY - m_CodeBurst.m_iRadii + 3 ) ); iY++ )
		{
		  if( iY >= 0 )
		  {
			bActive = true;

			//Draw this edge
			for( iX = m_CodeBurst.m_iX - m_CodeBurst.m_iRadii; iX < m_CodeBurst.m_iX + m_CodeBurst.m_iRadii; iX++ )
			{
			  if( ( iX >= 0 ) && ( iX < m_pMatrix->m_iMatrixWidth ) )
			  {
				int iYDest = iY * m_pMatrix->s_iGlyphHeight + iDisplaceY;
				int iXDest = iX * m_pMatrix->s_iGlyphWidth  + iDisplaceX;

				int iGlyph  = m_pMatrix->m_pMatrix[ iX + iY * m_pMatrix->m_iMatrixWidth ].m_iGlyph;

				if( iGlyph >= m_pMatrix->s_iNumberOfGlyphs )
				  iGlyph -= m_pMatrix->s_iNumberOfGlyphs;

				rc.left  = iGlyph * m_pMatrix->s_iGlyphWidth;
				rc.right = rc.left + m_pMatrix->s_iGlyphWidth;

				int iMultiplier = ( g_Settings.m_iColorTint == COLOR_TINT_RED ) ? 0 : ( ( g_Settings.m_iColorTint == COLOR_TINT_GREEN ) ? 8 : 16 );

				rc.top    = m_pMatrix->s_iGlyphHeight * ( iMultiplier + ( ( iGlyph < m_pMatrix->s_iNumberOfGlyphs ) ? 0 : 1 ) );
				rc.bottom = rc.top + m_pMatrix->s_iGlyphWidth;

				if( iXDest < 0 )
				{
				  rc.left -= iXDest;
				  iXDest = 0;
				}

				if( iYDest < 0 )
				{
				  rc.top -= iYDest;
				  iYDest = 0;
				}

				if( ( iXDest < (int)m_pCurMode->m_iWidth ) && ( iYDest < (int)m_pCurMode->m_iHeight ) )
				{
				  if( iXDest + m_pMatrix->s_iGlyphWidth >= m_pCurMode->m_iWidth )
					rc.right -= ( iXDest + m_pMatrix->s_iGlyphWidth - m_pCurMode->m_iWidth ) + 1;

				  if( iYDest + m_pMatrix->s_iGlyphHeight >= m_pCurMode->m_iHeight )
					rc.bottom -= ( iYDest + m_pMatrix->s_iGlyphHeight - m_pCurMode->m_iHeight ) + 1;
        
				  m_pBackBuffer->BltFast( iXDest, iYDest, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );
				}
			  }
			}
		  }
		}

		//Draw bottom sides
		for( iY = m_CodeBurst.m_iY + m_CodeBurst.m_iRadii; ( iY > m_CodeBurst.m_iY ) && ( iY > ( m_CodeBurst.m_iY + m_CodeBurst.m_iRadii - 3 ) ); iY-- )
		{
		  if( iY < m_pMatrix->m_iMatrixHeight )
		  {
			bActive = true;

			//Draw this edge
			for( iX = m_CodeBurst.m_iX - m_CodeBurst.m_iRadii; iX < m_CodeBurst.m_iX + m_CodeBurst.m_iRadii; iX++ )
			{
			  if( ( iX >= 0 ) && ( iX < m_pMatrix->m_iMatrixWidth ) )
			  {
				int iYDest = iY * m_pMatrix->s_iGlyphHeight + iDisplaceY;
				int iXDest = iX * m_pMatrix->s_iGlyphWidth  + iDisplaceX;

				int iGlyph  = m_pMatrix->m_pMatrix[ iX + iY * m_pMatrix->m_iMatrixWidth ].m_iGlyph;

				if( iGlyph >= m_pMatrix->s_iNumberOfGlyphs )
				  iGlyph -= m_pMatrix->s_iNumberOfGlyphs;

				rc.left  = iGlyph * m_pMatrix->s_iGlyphWidth;
				rc.right = rc.left + m_pMatrix->s_iGlyphWidth;

				int iMultiplier = ( g_Settings.m_iColorTint == COLOR_TINT_RED ) ? 0 : ( ( g_Settings.m_iColorTint == COLOR_TINT_GREEN ) ? 8 : 16 );

				rc.top    = m_pMatrix->s_iGlyphHeight * ( iMultiplier + ( ( iGlyph < m_pMatrix->s_iNumberOfGlyphs ) ? 0 : 1 ) );
				rc.bottom = rc.top + m_pMatrix->s_iGlyphWidth;

				if( iXDest < 0 )
				{
				  rc.left -= iXDest;
				  iXDest = 0;
				}

				if( iYDest < 0 )
				{
				  rc.top -= iYDest;
				  iYDest = 0;
				}

				if( ( iXDest < (int)m_pCurMode->m_iWidth ) && ( iYDest < (int)m_pCurMode->m_iHeight ) )
				{
				  if( iXDest + m_pMatrix->s_iGlyphWidth >= m_pCurMode->m_iWidth )
					rc.right -= ( iXDest + m_pMatrix->s_iGlyphWidth - m_pCurMode->m_iWidth ) + 1;

				  if( iYDest + m_pMatrix->s_iGlyphHeight >= m_pCurMode->m_iHeight )
					rc.bottom -= ( iYDest + m_pMatrix->s_iGlyphHeight - m_pCurMode->m_iHeight ) + 1;
        
				  m_pBackBuffer->BltFast( iXDest, iYDest, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );
				}
			  }
			}
		  }
		}

		
		if( !( m_CodeBurst.m_bActive = !m_CodeBurst.m_iRadii || bActive ) )
		{
           //Set new activate timestamp
           m_CodeBurst.m_iActivateTimestamp = GetTickCount() + 2 * ( rand() % ( 5 + abs( 100 - g_Settings.m_iCodeTraceDensity ) * 400 ) );
		}
		else
		  m_CodeBurst.m_iRadii += 2;
      }
	  else if( GetTickCount() > m_CodeBurst.m_iActivateTimestamp )
	  {
		m_CodeBurst.m_iX = 10 + rand() % ( m_pMatrix->m_iMatrixWidth - 10 );
		m_CodeBurst.m_iY = 10 + rand() % ( m_pMatrix->m_iMatrixHeight - 10 );
		m_CodeBurst.m_iRadii = 0;
		m_CodeBurst.m_bActive = true;
	  }
  }

  static int lStartDisplayWait = 0;
  static int lNewMessageWaitStart = GetTickCount();
  static int lNewMessageWaitTime  = ( 4 + g_Settings.m_iMessageDensity ) * 200;

  while( m_bFullscreen && ( g_Settings.m_iUseMessages > 0 ) && g_vpkMessages.size() )
  {
    //Draw message
    bool bEnterWait  = true;
    bool bNewMessage = true;

    if( lNewMessageWaitTime > 0 )
    {
      if( GetTickCount() - lNewMessageWaitStart > lNewMessageWaitTime )
        lNewMessageWaitTime = 0;
      else
        break;
    }

    if( g_bMessageReset )
    {
      if( g_piMessageVis )
        delete [] g_piMessageVis;

      g_piMessageVis = new int[ g_vpkMessages[g_iCurMessage]->m_iTotalLen ];

      memset( g_piMessageVis, 0, sizeof( int ) * g_vpkMessages[g_iCurMessage]->m_iTotalLen );

      if( g_piMessagePos )
        delete [] g_piMessagePos;

      g_piMessagePos = new int[ g_vpkMessages[g_iCurMessage]->m_iTotalLen ];

      memset( g_piMessagePos, 0, sizeof( int ) * g_vpkMessages[g_iCurMessage]->m_iTotalLen );

      if( g_piMessageWait )
        delete [] g_piMessageWait;

      g_piMessageWait = new int[ g_vpkMessages[g_iCurMessage]->m_iTotalLen ];

      for( int a = 0; a < g_vpkMessages[g_iCurMessage]->m_iTotalLen; ++a )
        g_piMessageWait[a] = rand() % 30;

      g_iMessageShow = -1;

      g_bMessageReset = false;
    }

    if( g_iMessageDisplay > 0 )
    {
      unsigned long lDelay = GetTickCount() - lStartDisplayWait;

      if( lDelay >= g_iMessageDisplay )
        g_iMessageDisplay = 0;

      if( g_iMessageDisplay <= 0 )
        g_iMessageShow = 0;
    }

    if( g_iMessageShow >= 0 )
    {
      if( g_iMessageShow-- <= 0 )
      {
        for( int a = 0; a < g_vpkMessages[g_iCurMessage]->m_iTotalLen; ++a )
        {
          g_piMessageVis[a]  = 3;
          g_piMessageWait[a] = rand() % 30;
        }
      }
    }

    memset( g_aiCharAbove, 0, sizeof( int ) * 1024 );
    memset( g_aiCharAboveNew, 0, sizeof( int ) * 1024 );

    for( int iLine = 0; iLine < g_vpkMessages[g_iCurMessage]->m_vpkLines.size(); ++iLine )
    {
      memcpy( g_aiCharAbove, g_aiCharAboveNew, sizeof( int ) * 1024 );
      memset( g_aiCharAboveNew, 0, sizeof( int ) * 1024 );

      //Calc start pos
      int iStartX = int( m_pMatrix->m_iMatrixWidth - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iLen ) / 2 - 1;

      if( iStartX < 1 )
        iStartX = 1;

      for( int x = g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen; x < g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen + g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iLen; ++x, ++iStartX )
      {
        int iStartY = ( m_pMatrix->m_iMatrixHeight - g_vpkMessages[g_iCurMessage]->m_vpkLines.size() ) / 2 - MESSAGE_DISPLACE_ROWS + g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iLine;

        if( g_piMessageVis[x] == 0 )
        {
          if( g_piMessageWait[x]-- < 0 )
          {
            g_piMessageVis[x] = 1;
            g_piMessagePos[x] = 0;
          }
        }
      
        if( g_piMessageVis[x] == 1 )
        {
          g_piMessagePos[x]++;

          if( g_piMessagePos[x] >= iStartY )
            g_piMessageVis[x] = 2;
          else
            iStartY =  g_piMessagePos[x];
        }
      
        if( g_piMessageVis[x] == 3 )
        {
          if( g_piMessageWait[x]-- < 0 )
          {
            g_piMessagePos[x]++;
            iStartY =  g_piMessagePos[x];
          }
        }

        if( ( g_piMessageVis[x] != 2 ) || ( g_iMessageShow >= 0 ) || ( g_iMessageDisplay > 0 ) )
          bEnterWait = false;
      
        if( ( g_piMessageVis[x] != 3 ) || ( iStartY <= m_pMatrix->m_iMatrixHeight ) )
          bNewMessage = false;
        
        if( ( g_piMessageVis[x] > 0 ) && ( iStartY < m_pMatrix->m_iMatrixHeight ) )
        {
          int iXDest = iStartX * m_pMatrix->s_iGlyphWidth + iDisplaceX;
          int iYDest = iStartY * m_pMatrix->s_iGlyphHeight + iDisplaceY;

          if( ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] >= 'A' ) && 
              ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] <= 'Z' ) )
          {
            rc.top = ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] - (int)'A' ) * m_pMatrix->s_iGlyphHeight;
            rc.left = 0;
            rc.bottom = rc.top + m_pMatrix->s_iGlyphHeight;
            rc.right = 14;

            m_pBackBuffer->BltFast( iXDest, iYDest, m_pCharOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );

            g_aiCharAboveNew[ iStartX ] = 1;
          }
          else if( ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] >= '0' ) && 
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] <= '9' ) )
          {
            rc.top = ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] - (int)'0' + 36 ) * m_pMatrix->s_iGlyphHeight;
            rc.left = 0;
            rc.bottom = rc.top + m_pMatrix->s_iGlyphHeight;
            rc.right = 14;

            m_pBackBuffer->BltFast( iXDest, iYDest, m_pCharOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );

            g_aiCharAboveNew[ iStartX ] = 1;
          }
          else if( ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '.' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == ',' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == ':' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == ';' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '?' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '!' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '-' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '_' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '"' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '\'' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '&' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '#' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '=' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '+' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '^' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '~' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '$' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '@' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '|' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '%' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '*' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '<' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '>' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '[' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == ']' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '(' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == ')' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '{' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '}' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '/' ) ||
                   ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] == '\\' ) )
          {
            int iOffset = 0;
            
            switch( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_pszMsg[ x - g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen ] )
            {
              case '.':
                iOffset = 26;
                break;

              case ',':
                iOffset = 27;
                break;

              case ':':
                iOffset = 28;
                break;

              case ';':
                iOffset = 29;
                break;

              case '?':
                iOffset = 30;
                break;

              case '!':
                iOffset = 31;
                break;

              case '-':
                iOffset = 32;
                break;

              case '_':
                iOffset = 33;
                break;

              case '"':
                iOffset = 34;
                break;

              case '\'':
                iOffset = 35;
                break;

              case '&':
                iOffset = 46;
                break;

              case '#':
                iOffset = 47;
                break;

              case '=':
                iOffset = 48;
                break;

              case '+':
                iOffset = 49;
                break;

              case '^':
                iOffset = 50;
                break;

              case '~':
                iOffset = 51;
                break;

              case '$':
                iOffset = 52;
                break;

              case '@':
                iOffset = 53;
                break;

              case '|':
                iOffset = 54;
                break;

              case '%':
                iOffset = 55;
                break;

              case '*':
                iOffset = 56;
                break;

              case '<':
                iOffset = 57;
                break;

              case '>':
                iOffset = 58;
                break;

              case '{':
                iOffset = 59;
                break;

              case '}':
                iOffset = 60;
                break;

              case '[':
                iOffset = 61;
                break;

              case ']':
                iOffset = 62;
                break;

              case '(':
                iOffset = 63;
                break;

              case ')':
                iOffset = 64;
                break;

              case '/':
                iOffset = 65;
                break;

              case '\\':
                iOffset = 66;
                break;
            }

            rc.top = iOffset * m_pMatrix->s_iGlyphHeight;
            rc.left = 0;
            rc.bottom = rc.top + m_pMatrix->s_iGlyphHeight;
            rc.right = 14;

            m_pBackBuffer->BltFast( iXDest, iYDest, m_pCharOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );

            g_aiCharAboveNew[ iStartX ] = 1;
          }
          else
          {
            rc.left   = m_pMatrix->s_iNumberOfGlyphs * m_pMatrix->s_iGlyphWidth;
            rc.right  = rc.left + m_pMatrix->s_iGlyphWidth;
            rc.top    = 0;
            rc.bottom = rc.top + m_pMatrix->s_iGlyphWidth;

            m_pBackBuffer->BltFast( iXDest, iYDest, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );

            g_aiCharAboveNew[ iStartX ] = 0;
          }

          if( ( g_piMessageVis[x] == 2 ) || ( ( g_piMessageVis[x] == 3 ) && ( g_piMessageWait[x] >= 0 ) ) )
          {
            rc.left   = m_pMatrix->s_iNumberOfGlyphs * m_pMatrix->s_iGlyphWidth;
            rc.right  = rc.left + m_pMatrix->s_iGlyphWidth;
            rc.top    = 0;
            rc.bottom = rc.top + m_pMatrix->s_iGlyphWidth;

            iYDest -= m_pMatrix->s_iGlyphHeight;

            if( !g_aiCharAbove[ iStartX ] )
              m_pBackBuffer->BltFast( iXDest, iYDest, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );

            iYDest += 2 * m_pMatrix->s_iGlyphHeight;

            m_pBackBuffer->BltFast( iXDest, iYDest, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );

            if( x == g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen )
            {
              iXDest -= m_pMatrix->s_iGlyphWidth;
              iYDest -= 2 * m_pMatrix->s_iGlyphHeight;

              if( !g_aiCharAbove[ iStartX - 1 ] )
                m_pBackBuffer->BltFast( iXDest, iYDest, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );

              iYDest += m_pMatrix->s_iGlyphHeight;

              m_pBackBuffer->BltFast( iXDest, iYDest, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );

              iYDest += m_pMatrix->s_iGlyphHeight;

              m_pBackBuffer->BltFast( iXDest, iYDest, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );
            }
            else if( x == ( g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iPrevLen + g_vpkMessages[g_iCurMessage]->m_vpkLines[iLine]->m_iLen - 1 ) )
            {
              iXDest += m_pMatrix->s_iGlyphWidth;
              iYDest -= 2 * m_pMatrix->s_iGlyphHeight;

              if( !g_aiCharAbove[ iStartX + 1 ] )
                m_pBackBuffer->BltFast( iXDest, iYDest, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );

              iYDest += m_pMatrix->s_iGlyphHeight;

              m_pBackBuffer->BltFast( iXDest, iYDest, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );

              iYDest += m_pMatrix->s_iGlyphHeight;

              m_pBackBuffer->BltFast( iXDest, iYDest, m_pOffscreen, &rc, DDBLTFAST_NOCOLORKEY | DDBLTFAST_WAIT );
            }
          }
        }
      }
    }

		if( bEnterWait && ( g_iMessageDisplay <= 0 ) )
		{
			g_iMessageDisplay = g_Settings.m_iMessageDisplay * 1000;

			lStartDisplayWait = GetTickCount();
		}

		if( bNewMessage )
		{
			g_bMessageReset = true;

			if( g_vpkMessages.size() >= 1 )
			{
				if( g_Settings.m_iMessageRandom )
					g_iCurMessage      = rand() % g_vpkMessages.size();
				else
				{
					g_iCurMessage++;

					if( g_iCurMessage >= g_vpkMessages.size() )
						g_iCurMessage = 0;
				}
			}

			lNewMessageWaitStart = GetTickCount();
			lNewMessageWaitTime  = ( 10 + rand() % ( g_Settings.m_iMessageDensity ? g_Settings.m_iMessageDensity : 1 ) ) * 400;
		}

		break;
	}
}

/////////////////////////////
// Screen::Flip
// ************
//
// PURPOSE: Flip back and front buffer
// RETURNS: N/A
///////////////////////////////////////////////////////////////
void Screen::Flip()
{
  if( m_bFullscreen )
  {
    m_pPrimary->Flip( 0, DDFLIP_WAIT );
  }
  else
  {
    POINT pt = { 0, 0 };
		ClientToScreen( m_hDrawWnd, &pt );

    RECT DestRect = { pt.x, pt.y, pt.x + m_pCurMode->m_iWidth, pt.y + m_pCurMode->m_iHeight };
    RECT SrcRect = { 0, 0, m_pCurMode->m_iWidth, m_pCurMode->m_iHeight };

		m_pPrimary->Blt( &DestRect, m_pBackBuffer, &SrcRect, DDBLT_WAIT, 0 );
  }
}

/////////////////////////////
// Screen::ParsePixelFormat
// ************************
//
// PURPOSE: Extract useful information from pixel format
// RETURNS: N/A
///////////////////////////////////////////////////////////////
void Screen::ParsePixelFormat()
{
  Log( "[Screen::ParsePixelFormat] Parsing pixel format data" );

  //Parse pixelformat
  int iRBMask = m_PixelFormat.dwRBitMask;
  int iGBMask = m_PixelFormat.dwGBitMask;
  int iBBMask = m_PixelFormat.dwBBitMask;

  int iRShift = 0;
  int iGShift = 0;
  int iBShift = 0;

  int iRBits  = 0;
  int iGBits  = 0;
  int iBBits  = 0;

  //Get red pixelbits information
  while( !( iRBMask & 1 ) )
  {
    iRBMask >>= 1;
    iRShift++;
  }

  while( iRBMask & 1 )
  {
    iRBMask >>= 1;
    iRBits++;
  }

  //Get green pixelbits information
  while( !( iGBMask & 1 ) )
  {
    iGBMask >>= 1;
    iGShift++;
  }

  while( iGBMask & 1 )
  {
    iGBMask >>= 1;
    iGBits++;
  }

  //Get red pixelbits information
  while( !( iBBMask & 1 ) )
  {
    iBBMask >>= 1;
    iBShift++;
  }

  while( iBBMask & 1 )
  {
    iBBMask >>= 1;
    iBBits++;
  }

  //Store result
  m_PixelFormatInfo.m_iBPP = m_PixelFormat.dwRGBBitCount;

  while( m_PixelFormatInfo.m_iBPP % 2 )
    m_PixelFormatInfo.m_iBPP++;

  m_PixelFormatInfo.m_iRedBits      = iRBits;
  m_PixelFormatInfo.m_iGreenBits    = iGBits;
  m_PixelFormatInfo.m_iBlueBits     = iBBits;

  m_PixelFormatInfo.m_iRedShift     = iRShift;
  m_PixelFormatInfo.m_iGreenShift   = iGShift;
  m_PixelFormatInfo.m_iBlueShift    = iBShift;

  Log( "[Screen::ParsePixelFormat] INFO: Pixel format data: <%d:%d:%d> bits, <%d,%d,%d> bitpos", iRBits, iGBits, iBBits, iRShift, iGShift, iBShift );
}

/////////////////////////////
// Screen::ConvertPixel
// ********************
//
// PURPOSE: Convert pixel data from 24bit to current format
// RETURNS: N/A
///////////////////////////////////////////////////////////////
void Screen::ConvertPixel( unsigned char r, unsigned char g, unsigned char b, unsigned char *pDest )
{
  unsigned int converted;
  unsigned char *pConv = (unsigned char*)&converted;

  int iBytes = m_PixelFormatInfo.m_iBPP / 8;

  converted = ( ( r >> ( 8 - m_PixelFormatInfo.m_iRedBits ) ) << m_PixelFormatInfo.m_iRedShift ) | 
              ( ( g >> ( 8 - m_PixelFormatInfo.m_iGreenBits ) ) << m_PixelFormatInfo.m_iGreenShift ) |
              ( ( b >> ( 8 - m_PixelFormatInfo.m_iBlueBits ) ) << m_PixelFormatInfo.m_iBlueShift );

  memcpy( pDest, pConv, iBytes );
}

/////////////////////////////
// Screen::SetMode
// ***************
//
// PURPOSE: Search available modes and set m_pCurMode pointer
// RETURNS: true if mode found, false otherwise
///////////////////////////////////////////////////////////////
bool Screen::SetMode( int iWidth, int iHeight, int iBPP )
{
	Log( "[Screen::SetMode] INFO: setting mode to [%dx%d@%d], searching %d modes", iWidth, iHeight, iBPP, m_pModes->size() );

	if( !m_pModes )
		return Log( "[Screen::SetMode] ERROR: null ptr to mode vector" );

	if( !m_pModes->size() )
		return Log( "[Screen::SetMode] ERROR: no modes in vector" );

  for( vector<DisplayMode*>::iterator pNode = m_pModes->begin(); pNode != m_pModes->end(); ++pNode )
  {
	if( !pNode )
	{
		Log( "[Screen::SetMode] ERROR: null ptr iterator in mode vector" );
		continue;
	}

    DisplayMode *pMode = *pNode;

	if( !pMode )
		Log( "[Screen::SetMode] WARNING: null ptr mode found" );
    else if( ( pMode->m_iWidth == iWidth ) && ( pMode->m_iHeight == iHeight ) && ( pMode->m_iBPP == iBPP ) )
    {
      m_pCurMode = pMode;
      return true;
    }
  }

  Log( "[Screen::SetMode] WARNING: mode not found" );

  return false;
}

/////////////////////////////
// ::EnumScreens
// *************
//
// PURPOSE: Enumerate all devices and modes
// RETURNS: vector<Screen*>* (null if failed)
///////////////////////////////////////////////////////////////
vector<Screen*> *EnumScreens()
{
  if( Screen::s_pScreens )
    return Screen::s_pScreens;

  Screen::s_pScreens = new vector<Screen*>;

  HRESULT hr;
  HMODULE hModule                   = 0;
  LPDIRECTDRAWENUMERATEEX pDDEnumEx = 0;

  hModule = LoadLibrary( TEXT( "ddraw.dll" ) );
  if( !hModule )
  {
    // If ddraw.dll doesn't exist in the search path,
    // then DirectX probably isn't installed, so fail.
    for( vector<Screen*>::iterator pNode = Screen::s_pScreens->begin(); pNode != Screen::s_pScreens->end(); ++pNode )
      if( *pNode )
        delete( *pNode );

    Log( "[EnumScreens] ERROR: Unable to load DirectDraw dll (ddraw.dll)" );

    return 0;
  }

   
  pDDEnumEx = (LPDIRECTDRAWENUMERATEEX) GetProcAddress(hModule, 
#ifdef UNICODE
    "DirectDrawEnumerateExW"
#else
    "DirectDrawEnumerateExA"
#endif
   );

  if( ( !pDDEnumEx) ) //|| ( (cOSVer.dwMajorVersion <= 4 ) && (cOSVer.dwPlatformId == VER_PLATFORM_WIN32_NT ) ) )
  {
    Log( "[EnumScreens] INFO: Multi-monitor not supported (could not get proc address)" );

      // We must be running on an old version of DirectDraw.
      // Therefore MultiMon isn't supported. Fall back on
      // DirectDrawEnumerate to enumerate standard devices on a 
      // single-monitor system.
      hr = DirectDrawEnumerate( DDEnumCallback, Screen::s_pScreens );
  }
  else
  {
    Log( "[EnumScreens] INFO: Multi-monitor supported, got proc address)" );

    hr = pDDEnumEx( DDEnumCallbackEx, Screen::s_pScreens, DDENUM_ATTACHEDSECONDARYDEVICES );

    if( !Screen::s_pScreens->size() )
    {
      Log( "[EnumScreens] WARNING: In multi-monitor mode, unable to enumerate screens. Single-monitor fallback invoked" );

      // Fall back on
      // DirectDrawEnumerate to enumerate standard devices on a 
      // single-monitor system.
      hr = DirectDrawEnumerate( DDEnumCallback, Screen::s_pScreens );
    }
  }

  if( !Screen::s_pScreens->size() )
  {
    Log( "[EnumScreens] WARNING: Enumeration failed, null-guid fallback invoked" );

    DDEnumCallbackEx( &guidNULL, "Default", 0, Screen::s_pScreens, NULL );
  }

  // If something failed inside the enumeration, be sure to return that HRESULT
  FreeLibrary( hModule );

  Log( "[EnumScreens] INFO: %d screens enumerated", Screen::s_pScreens->size() );

  return Screen::s_pScreens;
}

/////////////////////////////
// ::DDEnumModesCallback
// *********************
//
// PURPOSE: Callback during mode enumeration
// RETURNS: TRUE if continue enumeration, FALSE otherwise
///////////////////////////////////////////////////////////////
HRESULT WINAPI DDEnumModesCallback( LPDDSURFACEDESC pDDSurfaceDesc, LPVOID pContext )
{
  vector<DisplayMode*> *pModes = (vector<DisplayMode*>*)pContext;

  if( ( pDDSurfaceDesc->ddpfPixelFormat.dwRGBBitCount >= 15 ) && ( pDDSurfaceDesc->dwWidth >= 640 ) )
  {
    DisplayMode *pModeNew = new DisplayMode;

    pModeNew->m_iWidth   = pDDSurfaceDesc->dwWidth;
    pModeNew->m_iHeight  = pDDSurfaceDesc->dwHeight;
    pModeNew->m_iBPP     = pDDSurfaceDesc->ddpfPixelFormat.dwRGBBitCount;

    pModes->push_back( pModeNew );

    Log( "[DDEnumModesCallback] INFO: Found mode <%dx%d@%d>", pModeNew->m_iWidth, pModeNew->m_iHeight, pModeNew->m_iBPP );
  }
  else 
    return DDENUMRET_OK;

  return DDENUMRET_OK;
}

/////////////////////////////
// ::DDEnumCallbackEx
// ******************
//
// PURPOSE: Callback during device enumeration (possible multimonitor system)
// RETURNS: TRUE if continue enumeration, FALSE otherwise
///////////////////////////////////////////////////////////////
BOOL WINAPI DDEnumCallbackEx( GUID *pGuid, LPTSTR pszDesc, LPTSTR pszDriverName, VOID *pContext, HMONITOR hmon )
{
  vector<Screen*> *pScreens = (vector<Screen*>*)pContext;

  if( pScreens->size() && ( (*(pScreens->begin()))->m_GUID == guidNULL ) )
  {
    // We must be running on a multimon system, so get rid of the 
    // guidNull Screen -- we want devices with specific GUIDs.

    Log( "[DDEnumCallbackEx] INFO: Deleting NULL guid device, found <%s>", pszDesc );

    delete ( *(pScreens->begin()) );
    pScreens->erase( pScreens->begin() );
  }

  // Store all the info in a Screen structure
  Screen *pNewScreen = new Screen;

  if( pGuid == NULL )
    pNewScreen->m_GUID = guidNULL;
  else
    pNewScreen->m_GUID = *pGuid;
    
  lstrcpy( pNewScreen->m_szDesc, pszDesc );
  pNewScreen->m_hMonitor = hmon;

  pScreens->push_back( pNewScreen );

  Log( "[DDEnumCallbackEx] INFO: Found device <%s> (%s), enumerating modes", pszDesc, ( pNewScreen->m_GUID != guidNULL ) ? "non-null GUID" : "null GUID" );

  //Create DirectDraw object
  HRESULT hr;

  if( pNewScreen->m_GUID != guidNULL )
    hr = DirectDrawCreate( &pNewScreen->m_GUID, &pNewScreen->m_pDD, 0 );
  else
    hr = DirectDrawCreate( 0, &pNewScreen->m_pDD, 0 );

  if( !pNewScreen->m_pDD || ( hr != DD_OK ) )
  {
    Log( "[DDEnumCallbackEx] WARNING: Unable to create DirectDraw object on device <%s> with, deleting...", pszDesc, ( pNewScreen->m_GUID != guidNULL ) ? "non-null GUID" : "null GUID" );

    for( vector<Screen*>::iterator pNode = pScreens->begin(); pNode != pScreens->end(); ++pNode )
      if( *pNode == pNewScreen )
      {
        pScreens->erase( pNode );

        break;
      }

    delete pNewScreen;

    return TRUE;
  }
  else
  {
    Log( "[DDEnumCallbackEx] INFO: IID_DirectDraw interface created on device <%s> with %s", pszDesc, ( pNewScreen->m_GUID != guidNULL ) ? "non-null GUID" : "null GUID" );

    pNewScreen->m_pDD->EnumDisplayModes( 0, 0, pNewScreen->m_pModes, &DDEnumModesCallback );

	Log( "[DDEnumCallbackEx] INFO: Found [%d] modes", pNewScreen->m_pModes->size() );

    pNewScreen->m_pCurMode = *(pNewScreen->m_pModes->begin());
  }

  return TRUE; // Keep enumerating
}

/////////////////////////////
// ::DDEnumCallback
// ****************
//
// PURPOSE: Callback during device enumeration ( forced singlemonitor system due to ddraw incompability )
// RETURNS: TRUE if continue enumeration, FALSE otherwise
///////////////////////////////////////////////////////////////
BOOL WINAPI DDEnumCallback( GUID *pGuid, LPTSTR pszDesc, LPTSTR pszDriverName, VOID *pContext )
{
  Log( "DDEnumCallback] Single-monitor setup, found device <%s>", pszDesc );

  DDEnumCallbackEx( pGuid, pszDesc, pszDriverName, pContext, NULL );
  
  return FALSE; // Stop enumerating -- For this program, we don't want any non-display devices
}

/////////////////////////////
// ::DrawThread
// ************
//
// PURPOSE: Entry point for drawing thread on screen
// RETURNS: N/A
///////////////////////////////////////////////////////////////
void DrawThread( void *pData )
{
  float fCycleTimer = 0.0f;

  vector<Screen*> *pScreens = (vector<Screen*>*)pData;

  g_flagIsStarted.Set();

  SetThreadPriority( GetCurrentThread(), THREAD_PRIORITY_IDLE );

  Log( "[DrawThread] Starting draw thread" );

  unsigned long lastTime = timeGetTime();

  while( !g_flagTerminate.IsSet() )
  {
    unsigned long lDeltaTime = timeGetTime() - lastTime;
	unsigned long lRealDeltaTime = lDeltaTime;

    lastTime = timeGetTime();

  	//Using normal Sleep() call will cause the thread to die/hang from
	  //I/O callback notification when running for example WinAMP...
		//Weird Micro$oft magic!
    if( ( g_Settings.m_iDelay <= 10 ) && !(*pScreens->begin())->m_bFullscreen )
    {
      SleepEx( 10, TRUE );
      lDeltaTime = 10;
    }
    else
    {
      int iSleep = g_Settings.m_iDelay - lDeltaTime - 2;

      SleepEx( ( iSleep < 2 ) ? 2 : iSleep , TRUE );
      lDeltaTime = g_Settings.m_iDelay;
    }

    if( g_Settings.m_iCycleColors )
    {
      fCycleTimer += (float)lRealDeltaTime;

      if( fCycleTimer >= 1000.0f * (float)g_Settings.m_iCycleTime )
      {
        fCycleTimer -= 1000.0f * (float)g_Settings.m_iCycleTime;

        g_Settings.m_iColorTint = ( g_Settings.m_iColorTint == COLOR_TINT_RED ) ? COLOR_TINT_GREEN : ( ( g_Settings.m_iColorTint == COLOR_TINT_GREEN ) ? COLOR_TINT_BLUE : COLOR_TINT_RED );
      }
    }

    vector<Screen*>::iterator pNode;

    for( pNode = pScreens->begin(); pNode != pScreens->end(); ++pNode )
      (*pNode)->Draw();

    for( pNode = pScreens->begin(); pNode != pScreens->end(); ++pNode )
      (*pNode)->Flip();

    if( g_flagSuspend.IsSet() )
    {
      Log( "[DrawThread] Thread suspended" );

      g_flagIsSuspended.Set();

      do
      {
        SleepEx( 50, TRUE );
      } while( g_flagSuspend.IsSet() && !g_flagTerminate.IsSet() );

      g_flagSuspend.Reset();
      g_flagIsSuspended.Reset();
    }
  }

  Log( "[DrawThread] Terminating thread" );

  g_flagIsTerminated.Set();
}
