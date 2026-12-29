#include "BaseLib/TypeNames.h"
#include "ImageRowSizingBlitterByteAlignedOpaque.h"


//////////////////////////////////////////////////////////////////////////
//
// Three bytes of colour for each destination pixel, which is what nearly
// every image has.  That many are copied without a call for each pixel.
//
//////////////////////////////////////////////////////////////////////////
static void CopyThreeBytes(CImageBlitterContext* pcContext, void* pvSource, void* pvDest, size uiPixels, int32* paiSourceX)
{
	size	ui;

	for (ui = 0; ui < uiPixels; ui++)
	{
		memcpy(pvDest, RemapSinglePointer(pvSource, paiSourceX[ui] * pcContext->miSourcePixelStride), 3);
		pvDest = RemapSinglePointer(pvDest, pcContext->miDestPixelStride);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The colours of a row's pixels from iDestXLeft to iDestXRight, and
// opaque where the destination has somewhere to say so.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate, LongParameterList: a row blitter's Copy, with where each pixel comes from, and it takes what that does.
static void CopyOpaqueRow(CImageBlitterContext* pcContext, void* pvSource, void* pvDest, size iDestXLeft, size iDestXRight, size iDestY, int32* paiSourceX, size iSourceY)
{
	size	ui;
	size	uiPixels;
	void*	pvAlphaDest;

	uiPixels = iDestXRight - iDestXLeft;
	//noinspection RepeatedExpression: where a row begins, as every row blitter works it out.
	pvSource = RemapSinglePointer(pvSource, iSourceY * pcContext->miSourceRowStride + pcContext->muiSourceColourOffset);
	pvDest = RemapSinglePointer(pvDest, iDestY * pcContext->miDestRowStride + (lsize)iDestXLeft * pcContext->miDestPixelStride);
	pvAlphaDest = pvDest;
	pvDest = RemapSinglePointer(pvDest, pcContext->muiDestColourOffset);

	if (pcContext->muiColourWidth == 3)
	{
		CopyThreeBytes(pcContext, pvSource, pvDest, uiPixels, paiSourceX);
	}
	else
	{
		for (ui = 0; ui < uiPixels; ui++)
		{
			memcpy(pvDest, RemapSinglePointer(pvSource, paiSourceX[ui] * pcContext->miSourcePixelStride), pcContext->muiColourWidth);
			pvDest = RemapSinglePointer(pvDest, pcContext->miDestPixelStride);
		}
	}

	if (pcContext->muiDestAlphaOffset != MAX_SIZE)
	{
		pvAlphaDest = RemapSinglePointer(pvAlphaDest, pcContext->muiDestAlphaOffset);
		for (ui = 0; ui < uiPixels; ui++)
		{
			*(uint8*)pvAlphaDest = 255;
			pvAlphaDest = RemapSinglePointer(pvAlphaDest, pcContext->miDestPixelStride);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The colours, and a byte of opacity if there's one, are all there is of
// a destination pixel.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOnlyColours(CImageBlitterContext* pcContext)
{
	return pcContext->miDestPixelStride == pcContext->muiColourWidth + ((pcContext->muiDestAlphaOffset != MAX_SIZE) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageRowSizingBlitterByteAlignedOpaque::Copy(CImageBlitterContext* pcContext, void* pvSource, void* pvDest, size iDestXLeft, size iDestXRight, size iDestY, int32* paiSourceX, size iSourceY)
{
	CopyOpaqueRow(pcContext, pvSource, pvDest, iDestXLeft, iDestXRight, iDestY, paiSourceX, iSourceY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageRowSizingBlitterByteAlignedOpaqueDestAlpha::Copy(CImageBlitterContext* pcContext, void* pvSource, void* pvDest, size iDestXLeft, size iDestXRight, size iDestY, int32* paiSourceX, size iSourceY)
{
	CopyOpaqueRow(pcContext, pvSource, pvDest, iDestXLeft, iDestXRight, iDestY, paiSourceX, iSourceY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageRowSizingBlitterByteAlignedOpaque::WritesWholePixels(CImageBlitterContext* pcContext) { return IsOnlyColours(pcContext); }
bool CImageRowSizingBlitterByteAlignedOpaqueDestAlpha::WritesWholePixels(CImageBlitterContext* pcContext) { return IsOnlyColours(pcContext); }
