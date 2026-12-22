#include "SupportLib/ImageColourConverter.h"
#include "WindowLib/ImageCanvasDraw.h"
#include "BorderCanvasDraw.h"
#include "SpaceCrusade.h"
#include "DarkForest.h"
#include "StandardLib/Objects.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> ReadDarkForestCel(const char* szFilename, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pImage;

	pImage = ReadSpaceImage("DarkForest", (char*)szFilename);
	pImage = CImageColourConverter::ConvertColour(LT_Transient, pImage, pcFormat->meOrder);
	return OPMalloc<CImageCel>(pImage);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCanvasDraw> CreateDarkForestDraw(SDarkForestComponent* psComponent, CColourFormatHelper* pcFormat)
{
	Ptr<CImageCel>	pCel;

	if (psComponent->szImage)
	{
		pCel = ReadDarkForestCel(psComponent->szImage, pcFormat);
		return OTMalloc<CImageCanvasDraw>(pCel);
	}
	else
	{
		return OTMalloc<CBorderCanvasDraw>(psComponent->sBorderColour);
	}
}

