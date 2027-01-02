/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela AssemblerLib

Codaphela AssemblerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela AssemblerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela AssemblerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include <string.h>
#include "BaseLib/DiskFile.h"
#include "AsmFileSource.h"


//////////////////////////////////////////////////////////////////////////
//
// False if the file can't be opened: it has no lines then.  Killed either
// way.
//
//////////////////////////////////////////////////////////////////////////
bool CAsmFileSource::Init(const char* szFileName)
{
	muiSize = 0;
	mszBlock = NULL;
	mcFile.Init(DiskFile(szFileName));
	ReadFileStamp(szFileName, &msStamp);
	mbOpen = msStamp.Exists() && mcFile.Open(EFM_Read);
	mbWhole = mbOpen;
	Rewind();
	return mbOpen;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmFileSource::Kill(void)
{
	if (mbOpen)
	{
		mcFile.Close();
		mbOpen = false;
	}
	mcFile.Kill();
	SafeFree(mszBlock);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmFileSource::Rewind(void)
{
	muiLine = 0;
	muiEnd = 0;
	mulliLeft = mbOpen ? (filePos)msStamp.iSize : 0;
	mbDone = !mbOpen;
	if (mbOpen && !mcFile.Seek(0))
	{
		mbWhole = false;
		mbDone = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The line is in the block.  A carriage return with a line feed after it, or
// several, is left out of the line; any other ends a line, as
// PassifyNewlines has it.
//
//////////////////////////////////////////////////////////////////////////
const char* CAsmFileSource::NextLine(void)
{
	const char*	szLine;
	size		uiEnd;

	if (mbDone)
	{
		return NULL;
	}
	uiEnd = FindLineEnd();
	if (muiLine + uiEnd == muiEnd)
	{
		//The text after the last line end.
		mbDone = true;
		CheckUnchanged();
		if (!mszBlock)
		{
			//An empty file, or there was no memory for a block.
			return "";
		}
		mszBlock[muiEnd] = '\0';
		return &mszBlock[muiLine];
	}
	if (mszBlock[muiLine + uiEnd] == '\r')
	{
		return EndReturns(uiEnd);
	}
	mbDone = mszBlock[muiLine + uiEnd] == '\0';
	szLine = &mszBlock[muiLine];
	muiLine += uiEnd + 1;
	return szLine;
}


//////////////////////////////////////////////////////////////////////////
//
// The next line, whose carriage returns start uiReturn into it.  Those with no
// line feed after them become line feeds in the block, each but the first
// another line.
//
//////////////////////////////////////////////////////////////////////////
const char* CAsmFileSource::EndReturns(size uiReturn)
{
	const char*	szLine;
	size		uiNext;

	uiNext = uiReturn;
	do
	{
		uiNext++;
	}
	while (((muiLine + uiNext < muiEnd) || ReadBlock()) && (mszBlock[muiLine + uiNext] == '\r'));

	szLine = &mszBlock[muiLine];
	if ((muiLine + uiNext < muiEnd) && (mszBlock[muiLine + uiNext] == '\n'))
	{
		mszBlock[muiLine + uiReturn] = '\n';
		muiLine += uiNext + 1;
		return szLine;
	}
	memset(&mszBlock[muiLine + uiReturn], '\n', uiNext - uiReturn);
	muiLine += uiReturn + 1;
	return szLine;
}


//////////////////////////////////////////////////////////////////////////
//
// How far into the next line its first line feed, carriage return or '\0' is,
// more of the file read until there is one.  The end of what was read if the
// file has no more.
//
//////////////////////////////////////////////////////////////////////////
size CAsmFileSource::FindLineEnd(void)
{
	size	ui;
	char	c;

	for (ui = 0; (muiLine + ui < muiEnd) || ReadBlock(); ui++)
	{
		c = mszBlock[muiLine + ui];
		if ((c == '\n') || (c == '\r') || (c == '\0'))
		{
			break;
		}
	}
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads on after what is in the block, whose lines already given are dropped
// (those before muiLine, which becomes 0).  False at the end of the file, or if
// it can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CAsmFileSource::ReadBlock(void)
{
	size	uiRead;

	if (mulliLeft == 0)
	{
		return false;
	}
	if (muiLine > 0)
	{
		memmove(mszBlock, &mszBlock[muiLine], muiEnd - muiLine);
		muiEnd -= muiLine;
		muiLine = 0;
	}
	if ((muiEnd == muiSize) && !Grow())
	{
		mbWhole = false;
		return false;
	}
	uiRead = muiSize - muiEnd;
	if ((filePos)uiRead > mulliLeft)
	{
		uiRead = (size)mulliLeft;
	}
	if (!mcFile.ReadData(&mszBlock[muiEnd], uiRead))
	{
		mbWhole = false;
		mulliLeft = 0;
		return false;
	}
	muiEnd += uiRead;
	mulliLeft -= uiRead;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The block is made, or twice as big for a line longer than it.
//
//////////////////////////////////////////////////////////////////////////
bool CAsmFileSource::Grow(void)
{
	char*	szBlock;
	size	uiSize;

	uiSize = (muiSize == 0) ? ASM_FILE_SOURCE_BLOCK : muiSize * 2;
	szBlock = (uiSize > muiSize) ? (char*)realloc(mszBlock, uiSize + 1) : NULL;
	if (!szBlock)
	{
		return false;
	}
	mszBlock = szBlock;
	muiSize = uiSize;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// At the end of the file: if it isn't as it was when it was opened, what was
// read may be some of each.
//
//////////////////////////////////////////////////////////////////////////
void CAsmFileSource::CheckUnchanged(void)
{
	SFileStamp	sStamp;

	ReadFileStamp(mcFile.GetFilename(), &sStamp);
	mbWhole &= sStamp.Equals(&msStamp);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CAsmFileSource::IsWhole(void) const { return mbWhole; }

