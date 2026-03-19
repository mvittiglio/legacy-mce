
/////////////////////////////
// INCLUDES
///////////////////////////////////////
#include "matrixclass.h"



int MatrixClass::s_iGlyphWidth      = 0;
int MatrixClass::s_iGlyphHeight     = 0;
int MatrixClass::s_iNumberOfGlyphs  = 0;

/////////////////////////////
// MatrixClass Constructors
// ************************
//
// PURPOSE: Allocates memory, initializes variables
// RETURNS: N/A
///////////////////////////////////////////////////////////////
MatrixClass::MatrixClass( int iWidth, int iHeight )
{
  m_pMatrix             = new MatrixElement[ iWidth * iHeight ]; 
  m_iMatrixWidth        = iWidth;
  m_iMatrixHeight       = iHeight;
}

/////////////////////////////
// MatrixClass Destructors
// ***********************
//
// PURPOSE: Deallocates memory
// RETURNS: N/A
///////////////////////////////////////////////////////////////
MatrixClass::~MatrixClass()
{
  if( m_pMatrix )
    delete [] m_pMatrix, m_pMatrix = 0;
}
