
#ifndef __MATRIXCLASS_H_
#define __MATRIXCLASS_H_

/////////////////////////////
// DEFINES
///////////////////////////////////////
#define MAX_GLYPH_AGE	      80
#define MAX_MATRIX_STRINGS	400




/////////////////////////////
// CLASS DEFINITIONS
///////////////////////////////////////
struct MatrixString
{
  public:

    //****** public data

    int   m_iX,
          m_iY,
          m_iLen,
          m_iMove;
};

struct MatrixElement
{
  public:

    //****** public data
    
    int   m_iGlyph,
          m_iTTL,
          m_iAge,
          m_iVisible;
};

class MatrixClass
{
  public:
    
    //****** public data

    static int            s_iGlyphWidth;
    static int            s_iGlyphHeight;
    static int            s_iNumberOfGlyphs;

    MatrixElement        *m_pMatrix;
    int                   m_iMatrixWidth;
    int                   m_iMatrixHeight;

    MatrixString          m_Strings[MAX_MATRIX_STRINGS];

    //****** public methods

    //Constructors and destructors
                           MatrixClass( int iWidth, int iHeight );
                          ~MatrixClass();
};


class CodeBurst
{
  public:

    int                   m_iX, m_iY;
    int                   m_iRadii;
    bool                  m_bActive;
	int                   m_iActivateTimestamp;

	CodeBurst() : m_iX(0), m_iY(0), m_iRadii(0), m_bActive(false), m_iActivateTimestamp(-1) {}
};


#endif
