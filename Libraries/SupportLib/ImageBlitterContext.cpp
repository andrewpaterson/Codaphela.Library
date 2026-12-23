#include "BaseLib/TypeNames.h"
#include "ImageBlitterContext.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageBlitterContext::Init(void)
{
	memset(this, 0, sizeof(*this));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageBlitterContext::Init(Ptr<CImage> pSource, Ptr<CImage> pDest)
{
	ValidatePtr(pSource);
	ValidatePtr(pDest);

	Init();
	miSourcePixelStride = (size)pSource->GetPixelByteStride();
	miDestPixelStride = (size)pDest->GetPixelByteStride();
	miSourceWidth = pSource->GetWidth();
	miDestWidth = pDest->GetWidth();
	miSourceRowStride = (lsize)miSourceWidth * miSourcePixelStride;
	miDestRowStride = (lsize)miDestWidth * miDestPixelStride;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageBlitterContext::Init(Ptr<CImage> pSource, Ptr<CImage> pDest, CColourFormatHelper* pcSourceFormatHelper, CColourFormatHelper* pcDestFormatHelper)
{
	EPrimitiveType	eType;
	size			uiTypeSize;

	Init(pSource, pDest);
	InitSourceFormat(pcSourceFormatHelper);

	muiDestColourOffset = pcDestFormatHelper->GetFirstColourIndex();
	eType = pcDestFormatHelper->GetColourType(0);
	uiTypeSize = gcTypeNames.GetByteSize(eType);
	muiDestColourOffset *= uiTypeSize;

	muiDestAlphaOffset = pcDestFormatHelper->GetAlphaIndex();
	if (muiDestAlphaOffset != MAX_SIZE)
	{
		//The source may have no alpha at all so the destination alpha offset must be sized by the destination alpha type.
		eType = pcDestFormatHelper->GetAlphaType();
		uiTypeSize = gcTypeNames.GetByteSize(eType);
		muiDestAlphaOffset *= uiTypeSize;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A context for drawing pSource into pcDestination (CImageBlitterDestination):
// its row blitters read the source as the source's format says, and the
// destination's pixels as it says at each blit (SetDestination).
//
//////////////////////////////////////////////////////////////////////////
void CImageBlitterContext::Init(Ptr<CImage> pSource, CColourFormatHelper* pcSourceFormatHelper, CImageBlitterDestination* pcDestination)
{
	Init();
	miSourcePixelStride = (size)pSource->GetPixelByteStride();
	miSourceWidth = pSource->GetWidth();
	miSourceRowStride = (lsize)miSourceWidth * miSourcePixelStride;
	InitSourceFormat(pcSourceFormatHelper);
	muiDestColourOffset = 0;
	muiDestAlphaOffset = MAX_SIZE;
	SetDestination(pcDestination);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the destination's pixels are now, and their size.
//
//////////////////////////////////////////////////////////////////////////
void CImageBlitterContext::SetDestination(CImageBlitterDestination* pcDestination)
{
	miDestPixelStride = pcDestination->muiPixelStride;
	miDestWidth = pcDestination->muiWidth;
	miDestRowStride = (lsize)miDestWidth * miDestPixelStride;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a source pixel's colours and opacity are, in bytes.
//
//////////////////////////////////////////////////////////////////////////
void CImageBlitterContext::InitSourceFormat(CColourFormatHelper* pcSourceFormatHelper)
{
	EPrimitiveType	eType;
	size			uiTypeSize;

	muiSourceColourOffset = pcSourceFormatHelper->GetFirstColourIndex();
	eType = pcSourceFormatHelper->GetColourType(0);
	uiTypeSize = gcTypeNames.GetByteSize(eType);
	muiSourceColourOffset *= uiTypeSize;
	muiColourWidth = 3 * uiTypeSize;

	muiSourceAlphaOffset = pcSourceFormatHelper->GetAlphaIndex();
	if (muiSourceAlphaOffset != MAX_SIZE)
	{
		eType = pcSourceFormatHelper->GetAlphaType();
		uiTypeSize = gcTypeNames.GetByteSize(eType);
		muiSourceAlphaOffset *= uiTypeSize;
	}
}

