#include "ImageRowBlitterFactory.h"
#include "ImageRowBlitterContiguous.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageRowBlitterContiguous::Copy(CImageBlitterContext* pcContext, void* pvSource, void* pvDest, size iDestX, size iDestY, size iSourceXLeft, size iSourceXRight, size iSourceY)
{
	pvSource = RemapSinglePointer(pvSource, iSourceY * pcContext->miSourceRowStride + (lsize)iSourceXLeft * pcContext->miSourcePixelStride);
	pvDest = RemapSinglePointer(pvDest, iDestY * pcContext->miDestRowStride + (lsize)iDestX * pcContext->miDestPixelStride);
	memcpy(pvDest, pvSource, (lsize)(iSourceXRight - iSourceXLeft) * pcContext->miSourcePixelStride);
}

