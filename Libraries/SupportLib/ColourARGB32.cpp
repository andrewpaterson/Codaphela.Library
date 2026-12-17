/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#include "BaseLib/IntegerHelper.h"
#include "ColourBlend.h"
#include "ColourARGB32.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 Get8BitAlphaColour(ARGB32 uiColour)
{
	return (uiColour >> RGBA32_ALPHA_SHIFT) & 0xff;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 Get8BitBlueColour(ARGB32 uiColour)
{
	return (uiColour >> RGBA32_BLUE_SHIFT) & 0xff;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 Get8BitGreenColour(ARGB32 uiColour)
{
	return (uiColour >> RGBA32_GREEN_SHIFT) & 0xff;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 Get8BitRedColour(ARGB32 uiColour)
{
	return (uiColour >> RGBA32_RED_SHIFT) & 0xff;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 Clamp8BitColour(uint32 uiColour)
{
	if (uiColour > 0xff)
	{
		return 0xff;
	}
	return uiColour;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Set8BitAlphaColour(uint32 uiAlpha)
{
	uiAlpha = Clamp8BitColour(uiAlpha);
	return uiAlpha << RGBA32_ALPHA_SHIFT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Set8BitBlueColour(uint32 uiBlue)
{
	uiBlue = Clamp8BitColour(uiBlue);
	return uiBlue << RGBA32_BLUE_SHIFT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Set8BitGreenColour(uint32 uiGreen)
{
	uiGreen = Clamp8BitColour(uiGreen);
	return uiGreen << RGBA32_GREEN_SHIFT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Set8BitRedColour(uint32 uiRed)
{
	uiRed = Clamp8BitColour(uiRed);
	return uiRed << RGBA32_RED_SHIFT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Set8BitAlphaColour(uint8 uiAlpha)
{
	return (ARGB32)uiAlpha << RGBA32_ALPHA_SHIFT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Set8BitBlueColour(uint8 uiBlue)
{
	return (ARGB32)uiBlue << RGBA32_BLUE_SHIFT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Set8BitGreenColour(uint8 uiGreen)
{
	return (ARGB32)uiGreen << RGBA32_GREEN_SHIFT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Set8BitRedColour(uint8 uiRed)
{
	return (ARGB32)uiRed << RGBA32_RED_SHIFT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 Convert8BitColourToFloat(ARGB32 uiColour)
{
	return (float32)uiColour / 255.0f;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 ConvertFloatTo8BitColour(float32 fColour)
{
	return ((uint8)(fColour * 255.0f));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Set32BitColour(uint32 r, uint32 g, uint32 b, uint32 a)
{
	ARGB32		uiColour;

	uiColour = Set8BitRedColour(r);
	uiColour |= Set8BitGreenColour(g);
	uiColour |= Set8BitBlueColour(b);
	uiColour |= Set8BitAlphaColour(a);

	return uiColour;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Set32BitColour(uint8 r, uint8 g, uint8 b, uint8 a)
{
	ARGB32		uiColour;

	uiColour = Set8BitRedColour(r);
	uiColour |= Set8BitGreenColour(g);
	uiColour |= Set8BitBlueColour(b);
	uiColour |= Set8BitAlphaColour(a);

	return uiColour;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Get32BitColour(uint32* r, uint32* g, uint32* b, uint32* a, ARGB32 uiColour)
{
	*r = Get8BitRedColour(uiColour);
	*g = Get8BitGreenColour(uiColour);
	*b = Get8BitBlueColour(uiColour);
	*a = Get8BitAlphaColour(uiColour);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Get32BitColour(float32* r, float32* g, float32* b, float32* a, ARGB32 uiColour)
{
	*r = Convert8BitColourToFloat(Get8BitRedColour(uiColour));
	*g = Convert8BitColourToFloat(Get8BitGreenColour(uiColour));
	*b = Convert8BitColourToFloat(Get8BitBlueColour(uiColour));
	*a = Convert8BitColourToFloat(Get8BitAlphaColour(uiColour));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Get32BitColour(float32* r, float32* g, float32* b, ARGB32 uiColour)
{
	*r = Convert8BitColourToFloat(Get8BitRedColour(uiColour));
	*g = Convert8BitColourToFloat(Get8BitGreenColour(uiColour));
	*b = Convert8BitColourToFloat(Get8BitBlueColour(uiColour));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Add32BitColours(ARGB32 uiColour1, ARGB32 uiColour2)
{
	uint32		r1, g1, b1, a1;
	uint32		r2, g2, b2, a2;

	Get32BitColour(&r1, &g1, &b1, &a1, uiColour1);
	Get32BitColour(&r2, &g2, &b2, &a2, uiColour2);
	r1 += r2;
	g1 += g2;
	b1 += b2;
	a1 += a2;

	return Set32BitColour(r1, g1, b1, a1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Subtract32BitColours(ARGB32 uiColour1, ARGB32 uiColour2)
{
	uint32		r1, g1, b1, a1;
	uint32		r2, g2, b2, a2;

	Get32BitColour(&r1, &g1, &b1, &a1, uiColour1);
	Get32BitColour(&r2, &g2, &b2, &a2, uiColour2);
	r1 -= r2;
	g1 -= g2;
	b1 -= b2;
	a1 -= a2;

	return Set32BitColour(r1, g1, b1, a1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Minimum32BitColour(ARGB32 uiColour1, ARGB32 uiColour2)
{
	uint32		r1, g1, b1, a1;
	uint32		r2, g2, b2, a2;

	Get32BitColour(&r1, &g1, &b1, &a1, uiColour1);
	Get32BitColour(&r2, &g2, &b2, &a2, uiColour2);
	if (r1 > r2) r1 = r2;
	if (g1 > g2) g1 = g2;
	if (b1 > b2) b1 = b2;
	if (a1 > a2) a1 = a2;

	return Set32BitColour(r1, g1, b1, a1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Maximum32BitColour(ARGB32 uiColour1, ARGB32 uiColour2)
{
	uint32		r1, g1, b1, a1;
	uint32		r2, g2, b2, a2;

	Get32BitColour(&r1, &g1, &b1, &a1, uiColour1);
	Get32BitColour(&r2, &g2, &b2, &a2, uiColour2);
	if (r1 < r2) r1 = r2;
	if (g1 < g2) g1 = g2;
	if (b1 < b2) b1 = b2;
	if (a1 < a2) a1 = a2;

	return Set32BitColour(r1, g1, b1, a1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Modulate32BitColours(ARGB32 uiColour1, ARGB32 uiColour2)
{
	uint32		r1, g1, b1, a1;
	uint32		r2, g2, b2, a2;

	Get32BitColour(&r1, &g1, &b1, &a1, uiColour1);
	Get32BitColour(&r2, &g2, &b2, &a2, uiColour2);

	r1 = (r1 * r2) / 255;
	g1 = (g1 * g2) / 255;
	b1 = (b1 * b2) / 255;
	a1 = (a1 * a2) / 255;

	return Set32BitColour(r1, g1, b1, a1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Weight32BitColours(ARGB32 uiColour1, ARGB32 uiColour2, float32 fWeight1)
{
	uint32		r1, g1, b1, a1;
	uint32		r2, g2, b2, a2;

	Get32BitColour(&r1, &g1, &b1, &a1, uiColour1);
	Get32BitColour(&r2, &g2, &b2, &a2, uiColour2);

	r1 = (uint32)(r1 * fWeight1 + r2 * (1.0f - fWeight1));
	g1 = (uint32)(g1 * fWeight1 + g2 * (1.0f - fWeight1));
	b1 = (uint32)(b1 * fWeight1 + b2 * (1.0f - fWeight1));
	a1 = (uint32)(a1 * fWeight1 + a2 * (1.0f - fWeight1));

	return Set32BitColour(r1, g1, b1, a1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 BlendAlpha32BitColours(ARGB32 uiColour1, ARGB32 uiColour2)
{
	uint32		r1, g1, b1, a1;
	uint32		r2, g2, b2, a2;
	uint8		auiSource[4];
	uint8		auiDest[4];

	Get32BitColour(&r1, &g1, &b1, &a1, uiColour1);
	Get32BitColour(&r2, &g2, &b2, &a2, uiColour2);

	//Colour 1 over colour 2 with straight (not premultiplied) alpha.
	auiSource[0] = (uint8)a1;
	auiSource[1] = (uint8)r1;
	auiSource[2] = (uint8)g1;
	auiSource[3] = (uint8)b1;
	auiDest[0] = (uint8)a2;
	auiDest[1] = (uint8)r2;
	auiDest[2] = (uint8)g2;
	auiDest[3] = (uint8)b2;
	BlendStraightOverPixel(auiDest, auiSource, 255);

	return Set32BitColour((uint32)auiDest[1], (uint32)auiDest[2], (uint32)auiDest[3], (uint32)auiDest[0]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Set32BitColour(float32 r, float32 g, float32 b, float32 a)
{
	uint8	ri, gi, bi, ai;

	ri = ConvertFloatTo8BitColour(r);
	gi = ConvertFloatTo8BitColour(g);
	bi = ConvertFloatTo8BitColour(b);
	ai = ConvertFloatTo8BitColour(a);

	return Set32BitColour(ri, gi, bi, ai);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Set32BitColour(uint32 r, uint32 g, uint32 b)
{
	ARGB32		uiColour;

	uiColour = Set8BitRedColour(r);
	uiColour |= Set8BitGreenColour(g);
	uiColour |= Set8BitBlueColour(b);
	uiColour |= (ARGB32)255 << RGBA32_ALPHA_SHIFT;

	return uiColour;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Set32BitColour(uint8 r, uint8 g, uint8 b)
{
	ARGB32		uiColour;

	uiColour = Set8BitRedColour(r);
	uiColour |= Set8BitGreenColour(g);
	uiColour |= Set8BitBlueColour(b);
	uiColour |= (ARGB32)255 << RGBA32_ALPHA_SHIFT;

	return uiColour;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 Set32BitColour(float32 r, float32 g, float32 b)
{
	uint8	ri, gi, bi;

	ri = ConvertFloatTo8BitColour(r);
	gi = ConvertFloatTo8BitColour(g);
	bi = ConvertFloatTo8BitColour(b);

	return Set32BitColour(ri, gi, bi);
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 ConvertToBGR(ARGB32 uiColour)
{
	SwapByte(&(((uint8*)(&uiColour))[0]), &(((uint8*)(&uiColour))[2]));
	return uiColour;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 ConvertToBGRA(ARGB32 uiColour)
{
	SwapByte(&(((uint8*)(&uiColour))[0]), &(((uint8*)(&uiColour))[2]));
	return uiColour;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 GetM8BitAlphaColour(ARGB32 uiColour)
{
	return (uiColour >> M_RGBA32_ALPHA_SHIFT) & 0xff;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 GetM8BitBlueColour(ARGB32 uiColour)
{
	return (uiColour >> M_RGBA32_BLUE_SHIFT) & 0xff;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 GetM8BitGreenColour(ARGB32 uiColour)
{
	return (uiColour >> M_RGBA32_GREEN_SHIFT) & 0xff;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 GetM8BitRedColour(ARGB32 uiColour)
{
	return (uiColour >> M_RGBA32_RED_SHIFT) & 0xff;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 SetM8BitAlphaColour(uint8 uiAlpha)
{
	return (ARGB32)uiAlpha << M_RGBA32_ALPHA_SHIFT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 SetM8BitBlueColour(uint8 uiBlue)
{
	return (ARGB32)uiBlue << M_RGBA32_BLUE_SHIFT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 SetM8BitGreenColour(uint8 uiGreen)
{
	return (ARGB32)uiGreen << M_RGBA32_GREEN_SHIFT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 SetM8BitRedColour(uint8 uiRed)
{
	return (ARGB32)uiRed << M_RGBA32_RED_SHIFT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 SetM32BitColour(uint8 r, uint8 g, uint8 b, uint8 a)
{
	ARGB32		uiColour;

	uiColour = SetM8BitRedColour(r);
	uiColour |= SetM8BitGreenColour(g);
	uiColour |= SetM8BitBlueColour(b);
	uiColour |= SetM8BitAlphaColour(a);

	return uiColour;
}


//////////////////////////////////////////////////////////////////////////
//
// The value is the largest of the three, the saturation how far the
// smallest is under it as a share of it, and the hue which sixth of the
// way round the largest and the middle one put it in.
//
//////////////////////////////////////////////////////////////////////////
void ColourRGBToHSV(float32 fRed, float32 fGreen, float32 fBlue, float32* pfHue, float32* pfSaturation, float32* pfValue)
{
	float32	fMost;
	float32	fLeast;
	float32	fSpread;
	float32	fHue;

	fMost = (fRed > fGreen) ? ((fRed > fBlue) ? fRed : fBlue) : ((fGreen > fBlue) ? fGreen : fBlue);
	fLeast = (fRed < fGreen) ? ((fRed < fBlue) ? fRed : fBlue) : ((fGreen < fBlue) ? fGreen : fBlue);
	fSpread = fMost - fLeast;

	*pfValue = fMost;
	*pfSaturation = (fMost > 0.0f) ? fSpread / fMost : 0.0f;
	if (fSpread <= 0.0f)
	{
		*pfHue = 0.0f;
		return;
	}
	if (fMost == fRed)
	{
		fHue = (fGreen - fBlue) / fSpread;
	}
	else if (fMost == fGreen)
	{
		fHue = 2.0f + (fBlue - fRed) / fSpread;
	}
	else
	{
		fHue = 4.0f + (fRed - fGreen) / fSpread;
	}
	fHue /= 6.0f;
	*pfHue = (fHue < 0.0f) ? fHue + 1.0f : fHue;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ColourHSVToRGB(float32 fHue, float32 fSaturation, float32 fValue, float32* pfRed, float32* pfGreen, float32* pfBlue)
{
	float32	fSixth;
	float32	fAlong;
	float32	fLow;
	float32	fFalling;
	float32	fRising;
	int32	iSixth;

	fSixth = (fHue - (float32)(int32)fHue) * 6.0f;
	if (fSixth < 0.0f)
	{
		fSixth += 6.0f;
	}
	iSixth = (int32)fSixth;
	fAlong = fSixth - (float32)iSixth;
	fLow = fValue * (1.0f - fSaturation);
	fFalling = fValue * (1.0f - fSaturation * fAlong);
	fRising = fValue * (1.0f - fSaturation * (1.0f - fAlong));
	switch (iSixth)
	{
	case 0:
		*pfRed = fValue;	*pfGreen = fRising;		*pfBlue = fLow;
		break;
	case 1:
		*pfRed = fFalling;	*pfGreen = fValue;		*pfBlue = fLow;
		break;
	case 2:
		*pfRed = fLow;		*pfGreen = fValue;		*pfBlue = fRising;
		break;
	case 3:
		*pfRed = fLow;		*pfGreen = fFalling;	*pfBlue = fValue;
		break;
	case 4:
		*pfRed = fRising;	*pfGreen = fLow;		*pfBlue = fValue;
		break;
	default:
		*pfRed = fValue;	*pfGreen = fLow;		*pfBlue = fFalling;
		break;
	}
}

