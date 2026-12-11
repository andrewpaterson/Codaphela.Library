#include "BaseLib/TypeNames.h"
#include "ImageRowBlitterFactory.h"
#include "ImageRowBlitterByteAlignedOpaque.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageRowBlitterByteAlignedOpaque::Copy(CImageBlitterContext* pcContext, void* pvSource, void* pvDest, size iDestX, size iDestY, size iSourceXLeft, size iSourceXRight, size iSourceY)
{
	size	x;
	void*	pvAlphaDest;

	pvAlphaDest = pvDest;

	pvSource = RemapSinglePointer(pvSource, iSourceY * pcContext->miSourceRowStride + (lsize)iSourceXLeft * pcContext->miSourcePixelStride + pcContext->muiSourceColourOffset);
	pvDest = RemapSinglePointer(pvDest, iDestY * pcContext->miDestRowStride + (lsize)iDestX * pcContext->miDestPixelStride + pcContext->muiDestColourOffset);

	for (x = iSourceXLeft; x < iSourceXRight; x++)
	{
		memcpy(pvDest, pvSource, pcContext->muiColourWidth);

		pvSource = RemapSinglePointer(pvSource, pcContext->miSourcePixelStride);
		pvDest = RemapSinglePointer(pvDest, pcContext->miDestPixelStride);
	}

	if (pcContext->muiDestAlphaOffset != MAX_SIZE)
	{
		pvDest = RemapSinglePointer(pvAlphaDest, iDestY * pcContext->miDestRowStride + (lsize)iDestX * pcContext->miDestPixelStride + pcContext->muiDestAlphaOffset);

		for (x = iSourceXLeft; x < iSourceXRight; x++)
		{
			*(uint8*)pvDest = 255;
			pvDest = RemapSinglePointer(pvDest, pcContext->miDestPixelStride);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageRowBlitterByteAlignedOpaqueDestAlpha::Copy(CImageBlitterContext* pcContext, void* pvSource, void* pvDest, size iDestX, size iDestY, size iSourceXLeft, size iSourceXRight, size iSourceY)
{
	size	x;
	void*	pvAlphaDest;

	pvAlphaDest = pvDest;

	pvSource = RemapSinglePointer(pvSource, iSourceY * pcContext->miSourceRowStride + (lsize)iSourceXLeft * pcContext->miSourcePixelStride + pcContext->muiSourceColourOffset);
	pvDest = RemapSinglePointer(pvDest, iDestY * pcContext->miDestRowStride + (lsize)iDestX * pcContext->miDestPixelStride + pcContext->muiDestColourOffset);
	pvAlphaDest = RemapSinglePointer(pvAlphaDest, iDestY * pcContext->miDestRowStride + (lsize)iDestX * pcContext->miDestPixelStride + pcContext->muiDestAlphaOffset);

	for (x = iSourceXLeft; x < iSourceXRight; x++)
	{
		memcpy(pvDest, pvSource, pcContext->muiColourWidth);
		*(uint8*)pvAlphaDest = 255;

		pvSource = RemapSinglePointer(pvSource, pcContext->miSourcePixelStride);
		pvDest = RemapSinglePointer(pvDest, pcContext->miDestPixelStride);
		pvAlphaDest = RemapSinglePointer(pvAlphaDest, pcContext->miDestPixelStride);
	}
}

