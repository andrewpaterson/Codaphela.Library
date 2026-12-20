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
#include "BaseLib/ArrayInt.h"
#include "StandardLib/ClassDefines.h"
#include "ImageChannelAdd.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageChannelAdd::Init(EChannel eChannel, EPrimitiveType eType, int iGroup)
{
	PreInit();

	maiChannels.Init();
	meType = eType;
	miGroup = iGroup;
	AddChannel(eChannel);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageChannelAdd::Class(void)
{
	CImageModifier::Class();
	U_Enum(meType);
	U_Unknown(CArrayInt, maiChannels);
	U_Int32(miGroup);
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageChannelAdd::Free(void)
{
	maiChannels.Kill();
	CImageModifier::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageChannelAdd::AddChannel(EChannel eChannel)
{
	maiChannels.Add((int)eChannel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CImageChannelAdd::Modify(ELifetime eLifetime, Ptr<CImage> pImage)
{
	size		i;
	EChannel	eChannel;
	size		uiNumElements;

	pImage->BeginChange();

	uiNumElements = maiChannels.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		eChannel = (EChannel)maiChannels.GetValue(i);
		pImage->AddChannel(eChannel, meType, miGroup);
	}

	pImage->EndChange();

	return pImage;
}

