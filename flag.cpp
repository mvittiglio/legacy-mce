
/////////////////////////////
// INCLUDES
///////////////////////////////////////
#include "flag.h"



/////////////////////////////
// Flag Constructors
// *****************
//
// PURPOSE: Initialize critical section object, reset flag
// RETURNS: N/A
///////////////////////////////////////////////////////////////
Flag::Flag()
{
  m_bFlag             = false;
  m_pCriticalSection  = new CRITICAL_SECTION;

  InitializeCriticalSection( m_pCriticalSection );
}

/////////////////////////////
// Flag Destructors
// ****************
//
// PURPOSE: Deallocates objects
// RETURNS: N/A
///////////////////////////////////////////////////////////////
Flag::~Flag()
{
  if( m_pCriticalSection )
    delete m_pCriticalSection, m_pCriticalSection = 0;
}

/////////////////////////////
// Flag::Set
// *********
//
// PURPOSE: Sets flag
// RETURNS: N/A
///////////////////////////////////////////////////////////////
void Flag::Set()
{
  if( m_pCriticalSection )
    EnterCriticalSection( m_pCriticalSection );

  m_bFlag = true;

  if( m_pCriticalSection )
    LeaveCriticalSection( m_pCriticalSection );
}

/////////////////////////////
// Flag::Reset
// ***********
//
// PURPOSE: Resets flag
// RETURNS: N/A
///////////////////////////////////////////////////////////////
void Flag::Reset()
{
  if( m_pCriticalSection )
    EnterCriticalSection( m_pCriticalSection );

  m_bFlag = false;

  if( m_pCriticalSection )
    LeaveCriticalSection( m_pCriticalSection );
}

/////////////////////////////
// Flag::IsSet
// ***********
//
// PURPOSE: Query flag
// RETURNS: flag boolean value
///////////////////////////////////////////////////////////////
bool Flag::IsSet()
{
  bool bFlag = false;

  if( m_pCriticalSection )
    EnterCriticalSection( m_pCriticalSection );

  bFlag = m_bFlag;

  if( m_pCriticalSection )
    LeaveCriticalSection( m_pCriticalSection );

  return bFlag;
}
