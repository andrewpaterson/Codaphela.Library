#ifndef __GERBER_FILE_SET_H__
#define __GERBER_FILE_SET_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "SupportLib/Float64Rect.h"
#include "GerberLayerFile.h"
#include "GerberDrillFile.h"


//The Gerber layer files and Excellon drill files of one board, loaded from one directory.  The set is named after the directory, eg: "Adder 16bit".
//The outline bounds are the bounding rectangle of the edge cuts layer's centre lines in millimetres, in the Gerber coordinates (y up).
//msTopLeft is the minimum corner and msBottomRight the maximum, so with y up msTopLeft.y is the bottom of the board.
class CGerberFileSet
{
protected:
	CChars						mszName;
	CChars						mszDirectory;
	CArrayGerberLayerFilePtr	macLayers;  //Sorted by file name.
	CArrayGerberDrillFilePtr	macDrills;  //Sorted by file name.
	bool						mbOutlineBounds;  //False if there is no edge cuts layer or it draws nothing.
	CFloat64Rect				mcOutlineBounds;

public:
	void				Init(void);
	void				Kill(void);

	bool				Load(char* szDirectory);

	const char*			GetName(void) const;
	const char*			GetDirectory(void) const;

	size				NumLayers(void) const;
	CGerberLayerFile*	GetLayer(size uiIndex);
	CGerberLayerFile*	GetLayer(EGerberBoardLayer eLayer, EGerberBoardSide eSide);

	size				NumDrills(void) const;
	CGerberDrillFile*	GetDrill(size uiIndex);
	CGerberDrillFile*	GetDrill(EGerberDrillPlating ePlating);

	bool				HasOutlineBounds(void) const;
	CFloat64Rect*		GetOutlineBounds(void);

protected:
	bool				CalculateOutlineBounds(void);
	bool				LoadLayer(char* szPathName);
	bool				LoadDrill(char* szPathName);
	bool				IsGerberFileName(CChars* pszFileName);
	bool				IsDrillFileName(CChars* pszFileName);
};


typedef CArrayTemplatePtr<CGerberFileSet>	CArrayGerberFileSetPtr;


#endif // __GERBER_FILE_SET_H__
