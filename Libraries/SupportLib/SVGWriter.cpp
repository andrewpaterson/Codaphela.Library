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

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/Numbers.h"
#include "SVGWriter.h"


//The anchors' text-anchor values, in ESVGAnchor's order.
static const char* gaszSVGAnchors[] = { "start", "middle", "end" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSVGWriter::Init(uint32 uiUnitsPerEm)
{
	mcXML.Init(false);
	muiUnitsPerEm = (uiUnitsPerEm == 0) ? 1 : uiUnitsPerEm;
	mszScratch.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSVGWriter::Kill(void)
{
	mszScratch.Kill();
	mcXML.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The <svg> element: its view box from 0, 0, its size in em, its font
// size one em, and its title, which a screen reader says (role="img").
//
//////////////////////////////////////////////////////////////////////////
void CSVGWriter::Begin(int32 iWidth, int32 iHeight, const char* szClass, const char* szTitle)
{
	mcXML.Begin("svg");
	mcXML.Attribute("xmlns", "http://www.w3.org/2000/svg");
	mszScratch.Clear();
	mszScratch.Append("0 0 ");
	AppendNumber(&mszScratch, iWidth);
	mszScratch.Append(' ');
	AppendNumber(&mszScratch, iHeight);
	mcXML.Attribute("viewBox", mszScratch.Text());
	mszScratch.Clear();
	AppendEm(&mszScratch, iWidth, muiUnitsPerEm);
	mcXML.Attribute("width", mszScratch.Text());
	mszScratch.Clear();
	AppendEm(&mszScratch, iHeight, muiUnitsPerEm);
	mcXML.Attribute("height", mszScratch.Text());
	if (szClass)
	{
		mcXML.Attribute("class", szClass);
	}
	mcXML.Attribute("role", "img");
	if (szTitle)
	{
		mcXML.Begin("title");
		mcXML.InlineText(szTitle);
		mcXML.End();
	}

	//One em in the view box's units, on a group: on the <svg> it would make the size's em its own, not the page's.
	mcXML.Begin("g");
	mcXML.Attribute("font-size", (int32)muiUnitsPerEm);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSVGWriter::End(void)
{
	mcXML.End();
	mcXML.End();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSVGWriter::BeginGroup(const char* szClass)
{
	mcXML.Begin("g");
	if (szClass)
	{
		mcXML.Attribute("class", szClass);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSVGWriter::EndGroup(void)
{
	mcXML.End();
}


//////////////////////////////////////////////////////////////////////////
//
// A link around what follows, to EndLink: false, and nothing written, if
// the link isn't a site path (IsSafeHref); EndLink isn't called then.
//
//////////////////////////////////////////////////////////////////////////
bool CSVGWriter::BeginLink(const char* szHref)
{
	if (!IsSafeHref(szHref))
	{
		return false;
	}
	mcXML.Begin("a");
	mcXML.Attribute("href", szHref);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSVGWriter::EndLink(void)
{
	mcXML.End();
}


//////////////////////////////////////////////////////////////////////////
//
// Each part of the path that draws as a <path> of the class, filled
// with the non-zero rule as the path's parts are.
//
//////////////////////////////////////////////////////////////////////////
void CSVGWriter::Path(CVectorPath* pcPath, const char* szClass)
{
	SVectorSegment*	psSegment;
	size			i;
	size			uiNext;
	bool			bExposure;

	i = 0;
	while (i < pcPath->NumSegments())
	{
		psSegment = pcPath->GetSegment(i);
		bExposure = (psSegment->eType != VS_Part) || psSegment->bExposure;
		mszScratch.Clear();
		uiNext = AppendPartData(&mszScratch, pcPath, i);
		if (bExposure && !mszScratch.Empty())
		{
			mcXML.Begin("path");
			if (szClass)
			{
				mcXML.Attribute("class", szClass);
			}
			mcXML.Attribute("d", mszScratch.Text());
			mcXML.End();
		}
		i = uiNext;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A <text> with its baseline's start, middle or end at iX, iY.
//
//////////////////////////////////////////////////////////////////////////
void CSVGWriter::Text(int32 iX, int32 iY, const char* szText, const char* szClass, ESVGAnchor eAnchor)
{
	CChars	szShown;
	size	i;

	mcXML.Begin("text");
	mcXML.Attribute("x", iX);
	mcXML.Attribute("y", iY);
	if (szClass)
	{
		mcXML.Attribute("class", szClass);
	}
	if (eAnchor != SA_Start)
	{
		mcXML.Attribute("text-anchor", gaszSVGAnchors[eAnchor]);
	}
	szShown.Init(szText);
	for (i = 0; i < szShown.Length(); i++)
	{
		if ((unsigned char)szShown.GetChar(i) < 0x20)
		{
			szShown.SetChar(i, ' ');
		}
	}
	mcXML.InlineText(szShown.Text());
	szShown.Kill();
	mcXML.End();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSVGWriter::GetText(void) const
{
	return mcXML.GetText();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSVGWriter::Write(const char* szFileName)
{
	return mcXML.Write(szFileName);
}


//////////////////////////////////////////////////////////////////////////
//
// The path data of the part starting at uiFirst (a VS_Part segment, or
// any other for a path that starts without one): M, L and A commands, Z
// closing each contour.  The segment after the part.
//
//////////////////////////////////////////////////////////////////////////
size CSVGWriter::AppendPartData(CChars* pszDest, CVectorPath* pcPath, size uiFirst)
{
	SVectorSegment*	psSegment;
	SFloat64Vec2	sCurrent;
	SFloat64Vec2	sOpposite;
	float64			fRadius;
	float64			fSweep;
	size			i;
	bool			bOpen;
	int				iSweep;

	bOpen = false;
	sCurrent = SFloat64Vec2(0, 0);
	for (i = uiFirst; i < pcPath->NumSegments(); i++)
	{
		psSegment = pcPath->GetSegment(i);
		if (psSegment->eType == VS_Part)
		{
			if (i != uiFirst)
			{
				break;
			}
			continue;
		}
		if (psSegment->eType == VS_Move)
		{
			if (bOpen)
			{
				pszDest->Append("Z ");
			}
			pszDest->Append('M');
			bOpen = true;
		}
		else if (psSegment->eType == VS_Line)
		{
			pszDest->Append('L');
		}
		else
		{
			//An arc's sweep flag is 1 for the way angles grow: counterclockwise with y up, as CVectorPath counts it.
			fRadius = sqrt((sCurrent.x - psSegment->sCenter.x) * (sCurrent.x - psSegment->sCenter.x) + (sCurrent.y - psSegment->sCenter.y) * (sCurrent.y - psSegment->sCenter.y));
			iSweep = psSegment->bClockwise ? 0 : 1;
			if ((sCurrent.x == psSegment->sPoint.x) && (sCurrent.y == psSegment->sPoint.y))
			{
				//A full circle: SVG's arc can't end where it starts, so two halves through the opposite point.
				sOpposite = SFloat64Vec2(2 * psSegment->sCenter.x - sCurrent.x, 2 * psSegment->sCenter.y - sCurrent.y);
				pszDest->Append('A');
				AppendNumber(pszDest, fRadius);
				pszDest->Append(' ');
				AppendNumber(pszDest, fRadius);
				pszDest->Append(" 0 0 ")->Append(iSweep)->Append(' ');
				AppendNumber(pszDest, sOpposite.x);
				pszDest->Append(' ');
				AppendNumber(pszDest, sOpposite.y);
				pszDest->Append(' ');
			}
			//noinspection RepeatedExpression: it is the named function; its arguments are this loop's.
			fSweep = Float64Vec2ArcSweep(&sCurrent, &psSegment->sPoint, &psSegment->sCenter, psSegment->bClockwise);
			pszDest->Append('A');
			AppendNumber(pszDest, fRadius);
			pszDest->Append(' ');
			AppendNumber(pszDest, fRadius);
			pszDest->Append(" 0 ")->Append((fSweep > N_PI_64) && (fSweep < 2 * N_PI_64) ? 1 : 0)->Append(' ')->Append(iSweep)->Append(' ');
		}
		AppendNumber(pszDest, psSegment->sPoint.x);
		pszDest->Append(' ');
		AppendNumber(pszDest, psSegment->sPoint.y);
		pszDest->Append(' ');
		sCurrent = psSegment->sPoint;
	}
	if (bOpen)
	{
		pszDest->Append('Z');
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// A number to two places, its trailing zeros (and point) left off: 12,
// 0.5, -3.25.
//
//////////////////////////////////////////////////////////////////////////
void CSVGWriter::AppendNumber(CChars* pszDest, float64 fValue)
{
	int64	iHundredths;
	int64	iWhole;
	int64	iPart;

	iHundredths = (int64)floor(fValue * 100.0 + 0.5);
	if (iHundredths < 0)
	{
		pszDest->Append('-');
		iHundredths = -iHundredths;
	}
	iWhole = iHundredths / 100;
	iPart = iHundredths % 100;
	pszDest->Append(iWhole);
	if (iPart != 0)
	{
		pszDest->Append('.');
		pszDest->Append((char)('0' + iPart / 10));
		if ((iPart % 10) != 0)
		{
			pszDest->Append((char)('0' + iPart % 10));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A length in units as em: 640 units at 64 an em is "10em".
//
//////////////////////////////////////////////////////////////////////////
void CSVGWriter::AppendEm(CChars* pszDest, int32 iUnits, uint32 uiUnitsPerEm)
{
	AppendNumber(pszDest, (float64)iUnits / (float64)uiUnitsPerEm);
	pszDest->Append("em");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a link is a site path: only letters, digits and / . _ - # in
// it.  No scheme (javascript:), no query, no spaces, no escapes.
//
//////////////////////////////////////////////////////////////////////////
//noinspection FacilityCopy: IsIDEIdentifier is HCP65-IDE's and allows other characters; only the loop's shape is the same.
bool CSVGWriter::IsSafeHref(const char* szHref)
{
	const char*	pc;

	if ((szHref == NULL) || (*szHref == '\0'))
	{
		return false;
	}
	for (pc = szHref; *pc != '\0'; pc++)
	{
		if (!IsAsciiNameCharacter(*pc) && (*pc != '/') && (*pc != '.') && (*pc != '-') && (*pc != '#'))
		{
			return false;
		}
	}
	return true;
}
