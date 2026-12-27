#include "StandardLib/Objects.h"
#include "SupportLib/ImageCopier.h"
#include "WindowLib/Canvas.h"
#include "WinGDIWindowFactory.h"
#include "WinGDICanvas.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinGDICanvas::Init(CCanvas* pcCanvas, CNativeWindowFactory* pcWindowFactory)
{
	CNativeCanvas::Init(pcCanvas, pcWindowFactory);
	mpuiPixelData = NULL;
}




//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinGDICanvas::Kill(void)
{
	//The image owns the pixels; whoever else holds it keeps them.
	SetImage(NULL);
	mpuiPixelData = NULL;
	CNativeCanvas::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWinGDICanvas::CreateNativeCanvas(void)
{
	//This is split from .Init() so that it can fail on its own.

	SInt32Vec2	sSize;
	Ptr<CImage>	pImage;

	sSize = mpcCanvas->GetNativeSize();
	if ((sSize.x <= 0) || (sSize.y <= 0))
	{
		SetSize(-1, -1);
		return false;
	}

	//Laid out as a 32 bit BI_RGB DIB (B, G, R, X) so Paint can show it as it is.  A transparent canvas uses X for its
	//opacity and, like the reference canvas, holds its colours multiplied by it.  It starts all zero; black, and
	//transparent if the canvas is.
	if (mpcCanvas->IsTransparent())
	{
		pImage = OTMalloc<CImage>(sSize.x, sSize.y, PT_uint8, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, IMAGE_OPACITY, CHANNEL_STOP);
	}
	else
	{
		pImage = OTMalloc<CImage>(sSize.x, sSize.y, PT_uint8, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, IMAGE_IGNORED, CHANNEL_STOP);
	}
	if (pImage.IsNull() || (pImage->GetData() == NULL))
	{
		SetSize(-1, -1);
		return false;
	}
	pImage->Black();
	mpuiPixelData = (uint8*)pImage->GetData();
	SetImage(pImage);
	SetSize(sSize.x, sSize.y);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8* CWinGDICanvas::GetPixelData(void) const
{
	return mpuiPixelData;
}


//////////////////////////////////////////////////////////////////////////
//
// Shows the canvas's pixels in hDC (the window's, while it paints), from
// its top left, at most iWidth by iHeight of them.
//
//////////////////////////////////////////////////////////////////////////
void CWinGDICanvas::Paint(HDC hDC, int32 iWidth, int32 iHeight)
{
	if (mpuiPixelData == NULL)
	{
		return;
	}
	PaintWinGDIPixels(hDC, mpuiPixelData, msSize.x, msSize.y, iWidth, iHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// As a 32 bit DIB, top down (a negative height): the first row in memory
// is the top of the window.
//
//////////////////////////////////////////////////////////////////////////
void PaintWinGDIPixels(HDC hDC, void* pvPixels, int32 iPixelsWidth, int32 iPixelsHeight, int32 iWidth, int32 iHeight)
{
	BITMAPINFO  sBitmapInfo;

	iWidth = (iWidth < iPixelsWidth) ? iWidth : iPixelsWidth;
	iHeight = (iHeight < iPixelsHeight) ? iHeight : iPixelsHeight;

	memset(&sBitmapInfo, 0, sizeof(BITMAPINFO));
	sBitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	sBitmapInfo.bmiHeader.biWidth = iPixelsWidth;
	sBitmapInfo.bmiHeader.biHeight = -iPixelsHeight;
	sBitmapInfo.bmiHeader.biPlanes = 1;
	sBitmapInfo.bmiHeader.biBitCount = 32;
	sBitmapInfo.bmiHeader.biCompression = BI_RGB;

	//With a top down DIB the first scan line is the top row, so all the rows are given and the destination clips.
	SetDIBitsToDevice(hDC, 0, 0, iWidth, iHeight, 0, 0, 0, iPixelsHeight, pvPixels, &sBitmapInfo, DIB_RGB_COLORS);
}


//////////////////////////////////////////////////////////////////////////
//
// As much of the source as fits, from the top left, row by row.
//
//////////////////////////////////////////////////////////////////////////
void CWinGDICanvas::CopyCanvas(CNativeCanvas* pcSourceCanvas)
{
	CWinGDICanvas*	pcSource;
	SInt32Vec2		sSize;
	int32			y;

	if (!pcSourceCanvas)
	{
		return;
	}

	pcSource = (CWinGDICanvas*)pcSourceCanvas;
	if ((mpuiPixelData == NULL) || (pcSource->mpuiPixelData == NULL))
	{
		return;
	}
	sSize.x = (msSize.x < pcSource->msSize.x) ? msSize.x : pcSource->msSize.x;
	sSize.y = (msSize.y < pcSource->msSize.y) ? msSize.y : pcSource->msSize.y;
	for (y = 0; y < sSize.y; y++)
	{
		memcpy(&((uint32*)mpuiPixelData)[y * msSize.x], &((uint32*)pcSource->mpuiPixelData)[y * pcSource->msSize.x], (size_t)sSize.x * sizeof(uint32));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The rectangle includes its right and bottom edges.  An opaque canvas
// takes the colour without its alpha, as GDI's FillRect did, with its
// fourth byte 0; a transparent one takes it multiplied by its opacity.
//
//////////////////////////////////////////////////////////////////////////
void CWinGDICanvas::DrawBox(CInt32Rect* pcRectangle, bool bFilled, ARGB32 sColour)
{
	DrawPixelBox(pcRectangle, bFilled, sColour);
}


//////////////////////////////////////////////////////////////////////////
//
// As DrawBox, one pixel.
//
//////////////////////////////////////////////////////////////////////////
void CWinGDICanvas::DrawPixel(int iX, int iY, ARGB32 sColour)
{
	CInt32Rect	cPixel;

	cPixel.Init(iX, iY, iX, iY);
	DrawPixelBox(&cPixel, true, sColour);
}


//////////////////////////////////////////////////////////////////////////
//
// Draws the source with its top left at iX, iY, clipped to this canvas
// and to pcClip if there is one.  An opaque source is copied a row at a
// time, all four bytes; a transparent one is blended so what it didn't
// cover shows through.
//
//////////////////////////////////////////////////////////////////////////
void CWinGDICanvas::DrawCanvas(int iX, int iY, CNativeCanvas* pcSource, CInt32Rect* pcClip)
{
	DrawPixelCanvas(iX, iY, pcSource, pcClip);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinGDICanvas::DrawImage(int iX, int iY, Ptr<CImage> pSource)
{
	if (pSource.IsNull() || GetImage().IsNull())
	{
		return;
	}

	CImageCopier::Copy(pSource, GetImage(), iX, iY);
}
