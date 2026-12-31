#include "StandardLib/ClassDefines.h"
#include "SupportLib/Image.h"
#include "WindowLib/Canvas.h"
#include "PatternCanvasDraw.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPatternCanvasDraw::Init(uint8 uiShade)
{
	PreInit();

	CCanvasDraw::Init();
	muiShade = uiShade;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPatternCanvasDraw::Class(void)
{
	CCanvasDraw::Class();
	U_UInt8(muiShade);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPatternCanvasDraw::Draw(Ptr<CCanvas> pCanvas)
{
	Ptr<CImage>	pImage;
	CInt32Rect	cArea;
	SInt32Vec2	sOrigin;
	uint8*		puiPixel;
	size		uiPixelBytes;
	int32		x;
	int32		y;

	pImage = pCanvas->BeginPixels(&cArea);
	if (pImage.IsNull())
	{
		return true;
	}
	sOrigin = pCanvas->GetNativeOrigin();
	uiPixelBytes = (size)(pImage->GetByteSize() / ((lsize)pImage->GetWidth() * pImage->GetHeight()));
	for (y = cArea.GetTop(); y < cArea.GetBottom(); y++)
	{
		puiPixel = (uint8*)pImage->GetData() + ((lsize)y * pImage->GetWidth() + (lsize)cArea.GetLeft()) * uiPixelBytes;
		for (x = cArea.GetLeft(); x < cArea.GetRight(); x++)
		{
			puiPixel[0] = (uint8)((x + sOrigin.x) * 3 + 1);
			puiPixel[1] = (uint8)((y + sOrigin.y) * 3 + 1);
			puiPixel[2] = muiShade;
			puiPixel += uiPixelBytes;
		}
	}
	pCanvas->EndPixels();
	return true;
}


bool CPatternCanvasDraw::CanDrawPart(Ptr<CCanvas> pCanvas) { return true; }
void CPatternCanvasDraw::SetShade(uint8 uiShade) { muiShade = uiShade; }

