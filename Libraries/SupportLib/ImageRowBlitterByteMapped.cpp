#include "BaseLib/PointerRemapper.h"
#include "ImageRowBlitterByteMapped.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageRowBlitterByteMapped::Init(void)
{
	masBytes.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageRowBlitterByteMapped::Kill(void)
{
	masBytes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageRowBlitterByteMapped::Add(size uiSource, size uiDest)
{
	SImageMappedByte*	psByte;

	psByte = masBytes.Add();
	psByte->uiSource = uiSource;
	psByte->uiDest = uiDest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageRowBlitterByteMapped::Clear(void)
{
	masBytes.Kill();
	masBytes.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CImageRowBlitterByteMapped::NumBytes(void)
{
	return masBytes.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Every byte of the source's pixel is the same byte of the dest's, and
// the pixels are the same size: a run of pixels is one copy.
//
//////////////////////////////////////////////////////////////////////////
bool CImageRowBlitterByteMapped::IsWholePixel(size uiSourcePixelStride, size uiDestPixelStride)
{
	size				i;
	size				uiNumBytes;
	SImageMappedByte*	psByte;

	uiNumBytes = masBytes.NumElements();
	if ((uiSourcePixelStride != uiDestPixelStride) || (uiNumBytes != uiSourcePixelStride))
	{
		return false;
	}
	for (i = 0; i < uiNumBytes; i++)
	{
		psByte = masBytes.Get(i);
		if ((psByte->uiSource != i) || (psByte->uiDest != i))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageRowBlitterByteMapped::Copy(CImageBlitterContext* pcContext, void* pvSource, void* pvDest, size iDestX, size iDestY, size iSourceXLeft, size iSourceXRight, size iSourceY)
{
	size				x;
	size				i;
	size				uiNumBytes;
	SImageMappedByte*	pasBytes;
	uint8*				puiSource;
	uint8*				puiDest;
	size				uiSourcePixelStride;
	size				uiDestPixelStride;

	uiNumBytes = masBytes.NumElements();
	pasBytes = masBytes.GetData();
	uiSourcePixelStride = pcContext->miSourcePixelStride;
	uiDestPixelStride = pcContext->miDestPixelStride;
	puiSource = (uint8*)RemapSinglePointer(pvSource, iSourceY * pcContext->miSourceRowStride + (lsize)iSourceXLeft * uiSourcePixelStride);
	puiDest = (uint8*)RemapSinglePointer(pvDest, iDestY * pcContext->miDestRowStride + (lsize)iDestX * uiDestPixelStride);
	for (x = iSourceXLeft; x < iSourceXRight; x++)
	{
		for (i = 0; i < uiNumBytes; i++)
		{
			puiDest[pasBytes[i].uiDest] = puiSource[pasBytes[i].uiSource];
		}
		puiSource += uiSourcePixelStride;
		puiDest += uiDestPixelStride;
	}
}

