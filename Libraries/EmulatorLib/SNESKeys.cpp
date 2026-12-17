/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela EmulatorLib

Codaphela EmulatorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela EmulatorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela EmulatorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/MarkupTag.h"
#include "BaseLib/XMLFile.h"
#include "BaseLib/XMLWriter.h"
#include "SNESKeys.h"


#define SNES_KEYS_NONE_NAME	"Not plugged in"


//The buttons' names, in the order a controller sends them.
static const char* gaszSNESButtons[SNES_KEYS_BUTTONS] = { "B", "Y", "Select", "Start", "Up", "Down", "Left", "Right", "A", "X", "L", "R" };

//The mappings there are without a file.  Each's keys are B, Y, Select, Start, Up, Down, Left, Right, A, X, L and R.
struct SSNESDefaultMapping
{
	const char*	szName;
	const char*	aszKeys[SNES_KEYS_BUTTONS];
};

static const SSNESDefaultMapping gasSNESDefaults[] =
{
	{ "Arrows", { "Z", "A", "Right Shift", "Enter", "Cursor Up", "Cursor Down", "Cursor Left", "Cursor Right", "X", "S", "Q", "W" } },
	{ "WASD", { "J", "U", "Tab", "Space", "W", "S", "A", "D", "K", "I", "Q", "E" } },
	{ "Numpad", { "Numpad 1", "Numpad 7", "Numpad -", "Numpad +", "Numpad 8", "Numpad 2", "Numpad 4", "Numpad 6", "Numpad 3", "Numpad 9", "Numpad /", "Numpad *" } },
};


//////////////////////////////////////////////////////////////////////////
//
// No keys.
//
//////////////////////////////////////////////////////////////////////////
void SSNESKeyMapping::Init(const char* szMappingName)
{
	int		i;

	szName.Init(szMappingName);
	for (i = 0; i < SNES_KEYS_BUTTONS; i++)
	{
		aszKeys[i].Init();
	}
}


void SSNESKeyMapping::Kill(void)
{
	int		i;

	for (i = 0; i < SNES_KEYS_BUTTONS; i++)
	{
		aszKeys[i].Kill();
	}
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The defaults, nothing attached.
//
//////////////////////////////////////////////////////////////////////////
void CSNESKeys::Init(void)
{
	int		i;

	mpcControllers = NULL;
	muiNumMappings = 0;
	AddDefaults();
	for (i = 0; i < SNES_CONTROLLERS; i++)
	{
		mauiControllers[i] = SNES_KEYS_NONE;
		mauiButtons[i] = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSNESKeys::Kill(void)
{
	size	i;

	for (i = 0; i < muiNumMappings; i++)
	{
		masMappings[i].Kill();
	}
	muiNumMappings = 0;
	mpcControllers = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Only the mapping that is none.
//
//////////////////////////////////////////////////////////////////////////
void CSNESKeys::Clear(void)
{
	size	i;

	for (i = 0; i < muiNumMappings; i++)
	{
		masMappings[i].Kill();
	}
	masMappings[SNES_KEYS_NONE].Init(SNES_KEYS_NONE_NAME);
	muiNumMappings = 1;
}


//////////////////////////////////////////////////////////////////////////
//
// None and the three the emulator starts with.
//
//////////////////////////////////////////////////////////////////////////
void CSNESKeys::AddDefaults(void)
{
	size	i;

	Clear();
	for (i = 0; i < sizeof(gasSNESDefaults) / sizeof(SSNESDefaultMapping); i++)
	{
		SetMapping(gasSNESDefaults[i].szName, gasSNESDefaults[i].aszKeys);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The mappings in szFilename, in place of these.  False, keeping the
// defaults, if there is no such file or it isn't one.  The controllers
// keep their mappings by name (none if it has gone).
//
//////////////////////////////////////////////////////////////////////////
bool CSNESKeys::Load(const char* szFilename)
{
	CXMLFile		cFile;
	CFileUtil		cFileUtil;
	CChars			szName;
	CChars			szDirectory;
	CMarkupTag*		pcRoot;
	CMarkupTag*		pcMapping;
	CMarkupTag*		pcButton;
	STagIterator	sMappings;
	STagIterator	sButtons;
	const char*		aszKeys[SNES_KEYS_BUTTONS];
	const char*		szMappingName;
	CChars			aszNames[SNES_CONTROLLERS];
	int				iButton;
	int				i;
	bool			bResult;

	szName.Init();
	szDirectory.Init();
	cFileUtil.SplitPath(szFilename, &szName, &szDirectory);
	if (szDirectory.Empty())
	{
		szDirectory.Set(".");
	}
	cFile.Init();
	pcRoot = NULL;
	if (cFileUtil.Exists(szFilename) && cFile.Read(szName.Text(), szDirectory.Text()) && cFile.mcMarkup.mpcDoc)
	{
		pcRoot = cFile.mcMarkup.mpcDoc->GetRootTag();
	}
	bResult = pcRoot && (StringCompare(pcRoot->GetName(), SNES_KEYS_XML_TAG) == 0);
	if (bResult)
	{
		for (i = 0; i < SNES_CONTROLLERS; i++)
		{
			aszNames[i].Init(GetName(mauiControllers[i]));
		}
		Clear();
		for (pcMapping = pcRoot->GetTag(SNES_MAPPING_XML_TAG, &sMappings); pcMapping; pcMapping = pcRoot->GetNextTag(&sMappings))
		{
			szMappingName = pcMapping->GetStringAttribute("Name");
			if (!szMappingName || (szMappingName[0] == '\0'))
			{
				continue;
			}
			for (iButton = 0; iButton < SNES_KEYS_BUTTONS; iButton++)
			{
				aszKeys[iButton] = NULL;
			}
			for (pcButton = pcMapping->GetTag(SNES_BUTTON_XML_TAG, &sButtons); pcButton; pcButton = pcMapping->GetNextTag(&sButtons))
			{
				iButton = FindButton(pcButton->GetStringAttribute("Name"));
				if (iButton >= 0)
				{
					aszKeys[iButton] = pcButton->GetStringAttribute("Key");
				}
			}
			SetMapping(szMappingName, aszKeys);
		}
		for (i = 0; i < SNES_CONTROLLERS; i++)
		{
			mauiControllers[i] = FindMapping(aszNames[i].Text());
			aszNames[i].Kill();
		}
	}
	cFile.Kill();
	szDirectory.Kill();
	szName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Every mapping but none into szFilename.
//
//////////////////////////////////////////////////////////////////////////
bool CSNESKeys::Save(const char* szFilename)
{
	CXMLWriter	cWriter;
	size		uiMapping;
	int			iButton;
	bool		bResult;

	cWriter.Init();
	cWriter.SetIndent("\t");
	cWriter.Comment(" The emulator's SNES controller key mappings (its SNES Key Mappings dialog). ");
	cWriter.Begin(SNES_KEYS_XML_TAG);
	for (uiMapping = SNES_KEYS_NONE + 1; uiMapping < muiNumMappings; uiMapping++)
	{
		cWriter.Begin(SNES_MAPPING_XML_TAG);
		cWriter.Attribute("Name", masMappings[uiMapping].szName.Text());
		for (iButton = 0; iButton < SNES_KEYS_BUTTONS; iButton++)
		{
			if (!masMappings[uiMapping].aszKeys[iButton].Empty())
			{
				cWriter.Begin(SNES_BUTTON_XML_TAG);
				cWriter.Attribute("Name", gaszSNESButtons[iButton]);
				cWriter.Attribute("Key", masMappings[uiMapping].aszKeys[iButton].Text());
				cWriter.End();
			}
		}
		cWriter.End();
	}
	cWriter.End();
	bResult = cWriter.Write(szFilename);
	cWriter.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The controllers the keys drive, NULL for none; each one's mapping is
// the one the computer names (none if it names one there isn't), with
// nothing pressed.
//
//////////////////////////////////////////////////////////////////////////
void CSNESKeys::Attach(CSNESControllers* pcControllers)
{
	int		i;

	mpcControllers = pcControllers;
	for (i = 0; i < SNES_CONTROLLERS; i++)
	{
		mauiControllers[i] = pcControllers ? FindMapping(pcControllers->GetKeys(i)) : SNES_KEYS_NONE;
		Release(i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSNESKeys::HasControllers(void) const
{
	return mpcControllers != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// szName going down or up: true if a controller's mapping has it, and it
// pressed or let go of that button.
//
//////////////////////////////////////////////////////////////////////////
bool CSNESKeys::Key(const char* szName, bool bDown)
{
	SSNESKeyMapping*	psMapping;
	bool				bTaken;
	int					iController;
	int					iButton;

	if (!mpcControllers || !szName)
	{
		return false;
	}
	bTaken = false;
	for (iController = 0; iController < SNES_CONTROLLERS; iController++)
	{
		psMapping = &masMappings[mauiControllers[iController]];
		for (iButton = 0; iButton < SNES_KEYS_BUTTONS; iButton++)
		{
			if (!psMapping->aszKeys[iButton].Empty() && psMapping->aszKeys[iButton].Equals(szName))
			{
				if (bDown)
				{
					mauiButtons[iController] |= (uint16)(1 << iButton);
				}
				else
				{
					mauiButtons[iController] &= (uint16)~(1 << iButton);
				}
				mpcControllers->SetButtons(iController, mauiButtons[iController]);
				bTaken = true;
			}
		}
	}
	return bTaken;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSNESKeys::GetController(int iController) const
{
	return ((iController >= 0) && (iController < SNES_CONTROLLERS)) ? mauiControllers[iController] : SNES_KEYS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// iController driven by uiMapping's keys from now, with nothing pressed,
// and the computer keeps the mapping's name.
//
//////////////////////////////////////////////////////////////////////////
void CSNESKeys::SetController(int iController, size uiMapping)
{
	if ((iController < 0) || (iController >= SNES_CONTROLLERS) || (uiMapping >= muiNumMappings))
	{
		return;
	}
	mauiControllers[iController] = uiMapping;
	Release(iController);
	if (mpcControllers)
	{
		mpcControllers->SetKeys(iController, (uiMapping == SNES_KEYS_NONE) ? "" : masMappings[uiMapping].szName.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing pressed on iController.
//
//////////////////////////////////////////////////////////////////////////
void CSNESKeys::Release(int iController)
{
	mauiButtons[iController] = 0;
	if (mpcControllers)
	{
		mpcControllers->SetButtons(iController, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSNESKeys::NumMappings(void) const
{
	return muiNumMappings;
}


const char* CSNESKeys::GetName(size uiMapping)
{
	return masMappings[(uiMapping < muiNumMappings) ? uiMapping : SNES_KEYS_NONE].szName.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// uiMapping's key for iButton, "" for none.
//
//////////////////////////////////////////////////////////////////////////
const char* CSNESKeys::GetKey(size uiMapping, int iButton)
{
	if ((uiMapping >= muiNumMappings) || (iButton < 0) || (iButton >= SNES_KEYS_BUTTONS))
	{
		return "";
	}
	return masMappings[uiMapping].aszKeys[iButton].Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The mapping named szName, SNES_KEYS_NONE for NULL, "", or one
// there isn't.
//
//////////////////////////////////////////////////////////////////////////
size CSNESKeys::FindMapping(const char* szName)
{
	size	i;

	if (!szName || (szName[0] == '\0'))
	{
		return SNES_KEYS_NONE;
	}
	for (i = SNES_KEYS_NONE + 1; i < muiNumMappings; i++)
	{
		if (masMappings[i].szName.Equals(szName))
		{
			return i;
		}
	}
	return SNES_KEYS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The mapping named szName has aszKeys (one for each button, in order;
// NULL or "" for none), made if there isn't one.  Its index, or
// SNES_KEYS_NONE if there's no name, it is the name of none, or
// there are as many as there can be.
//
//////////////////////////////////////////////////////////////////////////
size CSNESKeys::SetMapping(const char* szName, const char* const* aszKeys)
{
	size	uiMapping;
	int		i;

	if (!szName || (szName[0] == '\0') || (StringCompare(szName, SNES_KEYS_NONE_NAME) == 0))
	{
		return SNES_KEYS_NONE;
	}
	uiMapping = FindMapping(szName);
	if (uiMapping == SNES_KEYS_NONE)
	{
		if (muiNumMappings >= SNES_KEYS_MAX)
		{
			return SNES_KEYS_NONE;
		}
		uiMapping = muiNumMappings;
		masMappings[uiMapping].Init(szName);
		muiNumMappings++;
	}
	for (i = 0; i < SNES_KEYS_BUTTONS; i++)
	{
		masMappings[uiMapping].aszKeys[i].Set((aszKeys && aszKeys[i]) ? aszKeys[i] : "");
	}
	for (i = 0; i < SNES_CONTROLLERS; i++)
	{
		if (mauiControllers[i] == uiMapping)
		{
			Release(i);
		}
	}
	return uiMapping;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSNESKeys::GetButtonName(int iButton)
{
	return ((iButton >= 0) && (iButton < SNES_KEYS_BUTTONS)) ? gaszSNESButtons[iButton] : "";
}


int CSNESKeys::FindButton(const char* szName)
{
	int		i;

	if (!szName)
	{
		return -1;
	}
	for (i = 0; i < SNES_KEYS_BUTTONS; i++)
	{
		if (StringCompare(gaszSNESButtons[i], szName) == 0)
		{
			return i;
		}
	}
	return -1;
}
