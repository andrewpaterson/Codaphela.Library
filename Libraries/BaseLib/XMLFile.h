/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __XML_FILE_H__
#define __XML_FILE_H__
#include "Markup.h"
#include "XMLParser.h"


//An XML file read into a markup tree, its entities' files with it.
class CXMLFile
{
public:
	//A file being read, and the one whose entity names it.  Only this class uses it, but it can't be private: the HCP65's
	//compiler refuses a private type in the parameters of a member defined outside its class.
	struct SReading
	{
		const char*	szPath;
		const char*	szFilename;		//From the first file's folder, unless it is an absolute path.
		SReading*	psIncluder;

		bool	IsReading(const char* szPath) const;
	};

	CMarkup		mcMarkup;

	void	Init(void);
	void	Kill(void);
	bool	Read(const char* szFilename, const char* szDirectory, bool bAnyFolder = false);
	bool	Write(char* szFilename, char* szDirectory);

private:
	bool	Entities(CXMLParser* pcXMLParser, CChars* pszDirectory, SReading* psReading, bool bAnyFolder);
	bool	Read(const char* szFilename, CMarkupDoc* pcDoc, CChars* pszDirectory, SReading* psIncluder, bool bAnyFolder);
};


#endif // __XML_FILE_H__

