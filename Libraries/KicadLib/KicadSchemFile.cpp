/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela KicadLib

Codaphela KicadLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela KicadLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela KicadLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Logger.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "KicadSchemParser.h"
#include "KicadSchemImporter.h"
#include "KicadSchemFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKicadSchemFile::Init(void)
{
	mszFileName.Init();
	mbLibrary = false;
	miVersion = 0;
	mszGenerator.Init();
	mszGeneratorVersion.Init();
	mszUuid.Init();
	mszPaper.Init();
	mszTitle.Init();
	mszDate.Init();
	mszRevision.Init();
	mszCompany.Init();

	macLibSymbols.Init();
	macSymbols.Init();
	macWires.Init();
	macJunctions.Init();
	macNoConnects.Init();
	macBusEntries.Init();
	macLabels.Init();
	macSheets.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKicadSchemFile::Kill(void)
{
	size	i;

	for (i = 0; i < macSheets.NumElements(); i++)
	{
		GetSheet(i)->Kill();
	}
	macSheets.Kill();

	for (i = 0; i < macLabels.NumElements(); i++)
	{
		GetLabel(i)->Kill();
	}
	macLabels.Kill();

	for (i = 0; i < macBusEntries.NumElements(); i++)
	{
		GetBusEntry(i)->Kill();
	}
	macBusEntries.Kill();

	for (i = 0; i < macNoConnects.NumElements(); i++)
	{
		GetNoConnect(i)->Kill();
	}
	macNoConnects.Kill();

	for (i = 0; i < macJunctions.NumElements(); i++)
	{
		GetJunction(i)->Kill();
	}
	macJunctions.Kill();

	for (i = 0; i < macWires.NumElements(); i++)
	{
		GetWire(i)->Kill();
	}
	macWires.Kill();

	for (i = 0; i < macSymbols.NumElements(); i++)
	{
		GetSymbol(i)->Kill();
	}
	macSymbols.Kill();

	for (i = 0; i < macLibSymbols.NumElements(); i++)
	{
		GetLibSymbol(i)->Kill();
	}
	macLibSymbols.Kill();

	mszCompany.Kill();
	mszRevision.Kill();
	mszDate.Kill();
	mszTitle.Kill();
	mszPaper.Kill();
	mszUuid.Kill();
	mszGeneratorVersion.Kill();
	mszGenerator.Kill();
	mszFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CKicadSchemFile::Load(char* szPathName)
{
	CTextFile	cFile;
	bool		bResult;

	cFile.Init();
	if (!cFile.Read(szPathName))
	{
		cFile.Kill();
		gcLogger.Error2(__METHOD__, " Could not read KiCad schematic file [", szPathName, "].", NULL);
		return false;
	}

	//KiCad writes CRLF line endings on Windows.
	cFile.PassifyNewlines();

	bResult = Import(cFile.Text(), cFile.Length(), szPathName);
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CKicadSchemFile::Import(char* szText, lsize iTextLen, char* szFileName)
{
	CKicadSchemParser		cParser;
	CKicadSchemExpressions	cExpressions;
	CKicadSchemImporter		cImporter;
	CFileUtil				cFileUtil;
	ETristate				tResult;

	//The text must not contain carriage returns (see CTextFile::PassifyNewlines).
	mszFileName.Clear();
	cFileUtil.GetFileName(&mszFileName, szFileName);

	cExpressions.Init();
	if (!cParser.Init(szText, iTextLen, szFileName, &cExpressions))
	{
		cParser.Kill();
		cExpressions.Kill();
		return false;
	}

	tResult = cParser.Parse();
	cParser.Kill();
	if (tResult != TRITRUE)
	{
		cExpressions.Kill();
		gcLogger.Error2(__METHOD__, " Could not parse KiCad schematic file [", szFileName, "].", NULL);
		return false;
	}

	cImporter.Init(this, szFileName);
	tResult = cImporter.Import(cExpressions.GetRoot());
	cImporter.Kill();
	cExpressions.Kill();

	if (tResult != TRITRUE)
	{
		gcLogger.Error2(__METHOD__, " Could not import KiCad schematic file [", szFileName, "].", NULL);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKicadSchemFile::SetLibrary(bool bLibrary)
{
	mbLibrary = bLibrary;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKicadSchemFile::SetVersion(int32 iVersion)
{
	miVersion = iVersion;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKicadSchemFile::SetGenerator(const char* szGenerator, const char* szGeneratorVersion)
{
	mszGenerator.Set(szGenerator);
	mszGeneratorVersion.Set(szGeneratorVersion);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKicadSchemFile::SetUuid(const char* szUuid)
{
	mszUuid.Set(szUuid);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKicadSchemFile::SetPaper(const char* szPaper)
{
	mszPaper.Set(szPaper);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKicadSchemFile::SetTitleBlock(const char* szTitle, const char* szDate, const char* szRevision, const char* szCompany)
{
	mszTitle.Set(szTitle);
	mszDate.Set(szDate);
	mszRevision.Set(szRevision);
	mszCompany.Set(szCompany);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemLibSymbol* CKicadSchemFile::AddLibSymbol(const char* szName)
{
	CKicadSchemLibSymbol*	pcLibSymbol;

	pcLibSymbol = (CKicadSchemLibSymbol*)macLibSymbols.Add(sizeof(CKicadSchemLibSymbol));
	pcLibSymbol->Init(szName);
	return pcLibSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemSymbol* CKicadSchemFile::AddSymbol(const char* szLibId)
{
	CKicadSchemSymbol*	pcSymbol;

	pcSymbol = (CKicadSchemSymbol*)macSymbols.Add(sizeof(CKicadSchemSymbol));
	pcSymbol->Init(szLibId);
	return pcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemWire* CKicadSchemFile::AddWire(SFloat64Vec2* psStart, SFloat64Vec2* psEnd, bool bBus)
{
	CKicadSchemWire*	pcWire;

	pcWire = (CKicadSchemWire*)macWires.Add(sizeof(CKicadSchemWire));
	pcWire->Init(psStart, psEnd, bBus);
	return pcWire;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemJunction* CKicadSchemFile::AddJunction(SFloat64Vec2* psPosition, float64 fDiameter)
{
	CKicadSchemJunction*	pcJunction;

	pcJunction = (CKicadSchemJunction*)macJunctions.Add(sizeof(CKicadSchemJunction));
	pcJunction->Init(psPosition, fDiameter);
	return pcJunction;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemNoConnect* CKicadSchemFile::AddNoConnect(SFloat64Vec2* psPosition)
{
	CKicadSchemNoConnect*	pcNoConnect;

	pcNoConnect = (CKicadSchemNoConnect*)macNoConnects.Add(sizeof(CKicadSchemNoConnect));
	pcNoConnect->Init(psPosition);
	return pcNoConnect;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemBusEntry* CKicadSchemFile::AddBusEntry(SFloat64Vec2* psPosition, SFloat64Vec2* psSize)
{
	CKicadSchemBusEntry*	pcBusEntry;

	pcBusEntry = (CKicadSchemBusEntry*)macBusEntries.Add(sizeof(CKicadSchemBusEntry));
	pcBusEntry->Init(psPosition, psSize);
	return pcBusEntry;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemLabel* CKicadSchemFile::AddLabel(EKicadSchemLabelType eType, const char* szText)
{
	CKicadSchemLabel*	pcLabel;

	pcLabel = (CKicadSchemLabel*)macLabels.Add(sizeof(CKicadSchemLabel));
	pcLabel->Init(eType, szText);
	return pcLabel;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemSheet* CKicadSchemFile::AddSheet(SFloat64Vec2* psPosition, SFloat64Vec2* psSize)
{
	CKicadSchemSheet*	pcSheet;

	pcSheet = (CKicadSchemSheet*)macSheets.Add(sizeof(CKicadSchemSheet));
	pcSheet->Init(psPosition, psSize);
	return pcSheet;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CKicadSchemFile::GetFileName(void) const
{
	return mszFileName.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CKicadSchemFile::IsLibrary(void) const
{
	return mbLibrary;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CKicadSchemFile::GetVersion(void) const
{
	return miVersion;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CKicadSchemFile::GetGenerator(void) const
{
	return mszGenerator.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CKicadSchemFile::GetGeneratorVersion(void) const
{
	return mszGeneratorVersion.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CKicadSchemFile::GetUuid(void) const
{
	return mszUuid.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CKicadSchemFile::GetPaper(void) const
{
	return mszPaper.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CKicadSchemFile::GetTitle(void) const
{
	return mszTitle.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CKicadSchemFile::GetDate(void) const
{
	return mszDate.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CKicadSchemFile::GetRevision(void) const
{
	return mszRevision.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CKicadSchemFile::GetCompany(void) const
{
	return mszCompany.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CKicadSchemFile::NumLibSymbols(void) const
{
	return macLibSymbols.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemLibSymbol* CKicadSchemFile::GetLibSymbol(size uiIndex)
{
	return (CKicadSchemLibSymbol*)macLibSymbols.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemLibSymbol* CKicadSchemFile::GetLibSymbol(const char* szName)
{
	size					i;
	size					uiNumElements;
	CKicadSchemLibSymbol*	pcLibSymbol;

	uiNumElements = macLibSymbols.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcLibSymbol = GetLibSymbol(i);
		if (StringCompare(pcLibSymbol->GetName(), szName) == 0)
		{
			return pcLibSymbol;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemLibSymbol* CKicadSchemFile::GetLibSymbol(CKicadSchemSymbol* pcSymbol)
{
	return GetLibSymbol(pcSymbol->GetLibSymbolName());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CKicadSchemFile::NumSymbols(void) const
{
	return macSymbols.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemSymbol* CKicadSchemFile::GetSymbol(size uiIndex)
{
	return (CKicadSchemSymbol*)macSymbols.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemSymbol* CKicadSchemFile::GetSymbol(char* szReference)
{
	size				i;
	size				uiNumElements;
	CKicadSchemSymbol*	pcSymbol;
	const char*			szSymbolReference;

	uiNumElements = macSymbols.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcSymbol = GetSymbol(i);
		szSymbolReference = pcSymbol->GetReference();
		if ((szSymbolReference != NULL) && (StringCompare(szSymbolReference, szReference) == 0))
		{
			return pcSymbol;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemSymbol* CKicadSchemFile::GetSymbolByUuid(const char* szUuid)
{
	size				i;
	size				uiNumElements;
	CKicadSchemSymbol*	pcSymbol;

	uiNumElements = macSymbols.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcSymbol = GetSymbol(i);
		if (StringCompare(pcSymbol->GetUuid(), szUuid) == 0)
		{
			return pcSymbol;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CKicadSchemFile::NumWires(void) const
{
	return macWires.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemWire* CKicadSchemFile::GetWire(size uiIndex)
{
	return (CKicadSchemWire*)macWires.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CKicadSchemFile::NumJunctions(void) const
{
	return macJunctions.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemJunction* CKicadSchemFile::GetJunction(size uiIndex)
{
	return (CKicadSchemJunction*)macJunctions.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CKicadSchemFile::NumNoConnects(void) const
{
	return macNoConnects.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemNoConnect* CKicadSchemFile::GetNoConnect(size uiIndex)
{
	return (CKicadSchemNoConnect*)macNoConnects.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CKicadSchemFile::NumBusEntries(void) const
{
	return macBusEntries.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemBusEntry* CKicadSchemFile::GetBusEntry(size uiIndex)
{
	return (CKicadSchemBusEntry*)macBusEntries.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CKicadSchemFile::NumLabels(void) const
{
	return macLabels.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemLabel* CKicadSchemFile::GetLabel(size uiIndex)
{
	return (CKicadSchemLabel*)macLabels.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CKicadSchemFile::NumSheets(void) const
{
	return macSheets.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemSheet* CKicadSchemFile::GetSheet(size uiIndex)
{
	return (CKicadSchemSheet*)macSheets.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// Makes the file one use of the schematic, once it's loaded: its symbols'
// references are the use's, and the variables in its symbols' and sheets'
// fields that are the use's are put in (CKicadSchemSheetUse::Expand).  A
// file is one use's for good: another use loads it again.
//
//////////////////////////////////////////////////////////////////////////
void CKicadSchemFile::UseSheet(CKicadSchemSheetUse* pcUse)
{
	size	i;

	for (i = 0; i < NumSymbols(); i++)
	{
		GetSymbol(i)->UseInstance(pcUse->GetPath());
		pcUse->Expand(GetSymbol(i)->GetProperties());
	}
	for (i = 0; i < NumSheets(); i++)
	{
		pcUse->Expand(GetSheet(i)->GetProperties());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CKicadSchemFile::GetPinPosition(SFloat64Vec2* psDest, CKicadSchemSymbol* pcSymbol, CKicadSchemLibPin* pcPin)
{
	return pcSymbol->GetSheetPosition(psDest, pcPin->GetPosition());
}

