
#ifndef __LOG_H_
#define __LOG_H_


/////////////////////////////
// GLOBAL FUNCTIONS
///////////////////////////////////////
void InitLog( bool bRedirect, bool bFullscreen );
void CloseLog();
bool Log( char *pszString, ... );
const char *GetWMAsString( int iMsg );


#endif
