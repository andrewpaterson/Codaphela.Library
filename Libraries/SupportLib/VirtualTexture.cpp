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
#include "BaseLib/ArrayUint32.h"
#include "BaseLib/IntegerHelper.h"
#include "StandardLib/Objects.h"
#include "BitmapPacker.h"
#include "VirtualTexture.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVirtualPage::Init(int32 iLevel, int32 iX, int32 iY)
{
	PreInit();
	miLevel = iLevel;
	miX = iX;
	miY = iY;
	macColour.Init();
	macNormal.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVirtualPage::Class(void)
{
	U_Int32(miLevel);
	U_Int32(miX);
	U_Int32(miY);
	U_Unknown(CArrayChar, macColour);
	U_Unknown(CArrayChar, macNormal);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVirtualPage::Free(void)
{
	macNormal.Kill();
	macColour.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The blocks aren't fields the object system saves.
//
//////////////////////////////////////////////////////////////////////////
bool CVirtualPage::Save(CObjectWriter* pcFile)
{
	return macColour.Write(pcFile) && macNormal.Write(pcFile);
}


bool CVirtualPage::Load(CObjectReader* pcFile)
{
	return macColour.Read(pcFile) && macNormal.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// A page's texels (VIRTUAL_PAGE_TEXELS square, 0xAARRGGBB) encoded: the
// colours by their perceived error, the normals by their plain error.
//
//////////////////////////////////////////////////////////////////////////
void CVirtualPage::SetTexels(uint32* puiColours, uint32* puiNormals, CBC7Encoder* pcEncoder)
{
	SBC7Settings	sSettings;

	macColour.Resize(VIRTUAL_PAGE_BLOCKS * 16);
	macNormal.Resize(VIRTUAL_PAGE_BLOCKS * 16);
	sSettings.Init(true);
	pcEncoder->EncodeTexels((uint8*)macColour.GetData(), puiColours, VIRTUAL_PAGE_TEXELS, VIRTUAL_PAGE_TEXELS, &sSettings);
	sSettings.Init(false);
	pcEncoder->EncodeTexels((uint8*)macNormal.GetData(), puiNormals, VIRTUAL_PAGE_TEXELS, VIRTUAL_PAGE_TEXELS, &sSettings);
}


//////////////////////////////////////////////////////////////////////////
//
// Either destination may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CVirtualPage::GetTexels(uint32* puiColours, uint32* puiNormals)
{
	if (puiColours)
	{
		BC7DecodeTexels(puiColours, (uint8*)macColour.GetData(), VIRTUAL_PAGE_TEXELS, VIRTUAL_PAGE_TEXELS);
	}
	if (puiNormals)
	{
		BC7DecodeTexels(puiNormals, (uint8*)macNormal.GetData(), VIRTUAL_PAGE_TEXELS, VIRTUAL_PAGE_TEXELS);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVirtualTexture::Init(void)
{
	PreInit();
	mapMeshes.Init();
	mapEditors.Init();
	mapTextures.Init();
	maiPlaces.Init();
	miPages = 0;
	miLevels = 0;
	miSamples = MESH_BAKE_SAMPLES;
	mbStore = false;
	miPagesBaked = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVirtualTexture::Class(void)
{
	M_Embedded(mapMeshes);
	M_Embedded(mapEditors);
	M_Embedded(mapTextures);
	U_Unknown(CArrayInt, maiPlaces);
	U_Int32(miPages);
	U_Int32(miLevels);
	U_Int32(miSamples);
	U_Bool(mbStore);
	U_Int32(miPagesBaked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVirtualTexture::Free(void)
{
	maiPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The places aren't fields the object system saves.
//
//////////////////////////////////////////////////////////////////////////
bool CVirtualTexture::Save(CObjectWriter* pcFile)
{
	return maiPlaces.Write(pcFile);
}


bool CVirtualTexture::Load(CObjectReader* pcFile)
{
	return maiPlaces.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh unwrapped (UV layer 0 a layout), and what it's baked from.  Its
// index; it has no place until Layout.
//
//////////////////////////////////////////////////////////////////////////
int CVirtualTexture::Add(Ptr<CMesh> pMesh, Ptr<CSolidTexture> pTexture)
{
	int		i;

	mapMeshes.Add(pMesh);
	mapEditors.Add(NULL);
	mapTextures.Add(pTexture);
	for (i = 0; i < 4; i++)
	{
		maiPlaces.Add(0);
	}
	return (int)mapMeshes.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// An editor whose output is unwrapped: the output now, given again by
// SetMesh when it's made again.
//
//////////////////////////////////////////////////////////////////////////
int CVirtualTexture::Add(Ptr<CMeshEditor> pEditor, Ptr<CSolidTexture> pTexture)
{
	int		iMesh;

	iMesh = Add(pEditor->GetOutput(), pTexture);
	mapEditors.Set((size)iMesh, pEditor);
	return iMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// An editor's place, -1 if it hasn't one.
//
//////////////////////////////////////////////////////////////////////////
int CVirtualTexture::Find(CMeshEditor* pcEditor)
{
	int		i;

	for (i = 0; i < NumMeshes(); i++)
	{
		if (&mapEditors.Get(i) == pcEditor)
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh made again: its pages are thrown away.  False, keeping the old,
// if its layout isn't the size its place is.
//
//////////////////////////////////////////////////////////////////////////
bool CVirtualTexture::SetMesh(int iMesh, Ptr<CMesh> pMesh)
{
	CMeshUVLayer*	pcLayer;
	SVirtualPlace	sPlace;

	if (!pMesh->mcUVs.InUse() || (pMesh->mcUVs.mcLayers.NumElements() == 0))
	{
		return false;
	}
	pcLayer = pMesh->mcUVs.mcLayers.Get(0);
	GetPlace(iMesh, &sPlace);
	if ((pcLayer->miLayoutWidth != sPlace.iWidth) || (pcLayer->miLayoutHeight != sPlace.iHeight))
	{
		return false;
	}
	if (&mapMeshes.Get(iMesh) != &pMesh)
	{
		mapMeshes.Set((size)iMesh, pMesh);
		Changed(iMesh);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each mesh's layout, in whole pages, biggest first where it first fits
// (CBitmapPacker) in the smallest square of pages, a power of two a side,
// they all fit in.  False if a mesh has no layout.
//
//////////////////////////////////////////////////////////////////////////
bool CVirtualTexture::Layout(void)
{
	CArrayTemplate<CBitRows>	acShapes;
	CArrayInt					aiOrder;
	CBitmapPacker				cPacker;
	CMeshUVLayer*				pcLayer;
	CBitRows*					pcShape;
	int*						piPlace;
	int							iNumMeshes;
	int							iMesh;
	int							iTotal;
	int							iWidest;
	int							iPages;
	int							x;
	int							y;
	int							i;
	int							j;
	bool						bFits;

	iNumMeshes = NumMeshes();
	acShapes.Init();
	acShapes.Resize((size)iNumMeshes);
	iTotal = 0;
	iWidest = 1;
	for (iMesh = 0; iMesh < iNumMeshes; iMesh++)
	{
		pcLayer = NULL;
		if (mapMeshes.Get(iMesh)->mcUVs.InUse() && (mapMeshes.Get(iMesh)->mcUVs.mcLayers.NumElements() > 0))
		{
			pcLayer = mapMeshes.Get(iMesh)->mcUVs.mcLayers.Get(0);
		}
		if ((pcLayer == NULL) || (pcLayer->miLayoutWidth <= 0) || (pcLayer->miLayoutHeight <= 0))
		{
			for (i = 0; i < iMesh; i++)
			{
				acShapes.Get((size)i)->Kill();
			}
			acShapes.Kill();
			return false;
		}
		piPlace = maiPlaces.Get((size)iMesh * 4);
		piPlace[2] = pcLayer->miLayoutWidth;
		piPlace[3] = pcLayer->miLayoutHeight;

		pcShape = acShapes.Get((size)iMesh);
		pcShape->Init((piPlace[2] + VIRTUAL_PAGE_USED - 1) / VIRTUAL_PAGE_USED, (piPlace[3] + VIRTUAL_PAGE_USED - 1) / VIRTUAL_PAGE_USED);
		for (y = 0; y < pcShape->miHeight; y++)
		{
			for (x = 0; x < pcShape->miWidth; x++)
			{
				pcShape->Set(x, y);
			}
		}
		iTotal += pcShape->miWidth * pcShape->miHeight;
		iWidest = (pcShape->miWidth > iWidest) ? pcShape->miWidth : iWidest;
		iWidest = (pcShape->miHeight > iWidest) ? pcShape->miHeight : iWidest;
	}

	aiOrder.Init();
	for (i = 0; i < iNumMeshes; i++)
	{
		j = i - 1;
		while ((j >= 0) && (acShapes.Get((size)aiOrder.GetValue((size)j))->Count() < acShapes.Get((size)i)->Count()))
		{
			j--;
		}
		aiOrder.InsertAt(i, (size)(j + 1));
	}

	iPages = 1;
	while ((iPages * iPages < iTotal) || (iPages < iWidest))
	{
		iPages *= 2;
	}
	for (;;)
	{
		bFits = true;
		cPacker.Init(iPages);
		for (i = 0; (i < iNumMeshes) && bFits; i++)
		{
			iMesh = aiOrder.GetValue((size)i);
			pcShape = acShapes.Get((size)iMesh);
			if (!cPacker.Find(pcShape, &x, &y) || (y + pcShape->miHeight > iPages))
			{
				bFits = false;
				break;
			}
			cPacker.Add(pcShape, x, y);
			piPlace = maiPlaces.Get((size)iMesh * 4);
			piPlace[0] = x * VIRTUAL_PAGE_USED;
			piPlace[1] = y * VIRTUAL_PAGE_USED;
		}
		cPacker.Kill();
		if (bFits)
		{
			break;
		}
		iPages *= 2;
	}

	miPages = iPages;
	miLevels = 1;
	while ((1 << (miLevels - 1)) < iPages)
	{
		miLevels++;
	}

	aiOrder.Kill();
	for (i = 0; i < iNumMeshes; i++)
	{
		acShapes.Get((size)i)->Kill();
	}
	acShapes.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CVirtualTexture::NumMeshes(void)
{
	return (int)mapMeshes.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// A side, at a level: at least one.
//
//////////////////////////////////////////////////////////////////////////
int32 CVirtualTexture::NumPages(int32 iLevel)
{
	int32	iPages;

	iPages = miPages >> iLevel;
	return (iPages > 0) ? iPages : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A side, in texels at level 0.
//
//////////////////////////////////////////////////////////////////////////
int32 CVirtualTexture::GetSize(void)
{
	return miPages * VIRTUAL_PAGE_USED;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVirtualTexture::GetPlace(int iMesh, SVirtualPlace* psPlace)
{
	int*	piPlace;

	piPlace = maiPlaces.Get((size)iMesh * 4);
	psPlace->iX = piPlace[0];
	psPlace->iY = piPlace[1];
	psPlace->iWidth = piPlace[2];
	psPlace->iHeight = piPlace[3];
}


//////////////////////////////////////////////////////////////////////////
//
// A UV of a mesh's layout as a UV of the whole virtual texture.
//
//////////////////////////////////////////////////////////////////////////
void CVirtualTexture::GetUV(int iMesh, SFloat32Vec2* psDest, SFloat32Vec2* psUV)
{
	SVirtualPlace	sPlace;
	float32			fSize;

	GetPlace(iMesh, &sPlace);
	fSize = (float32)GetSize();
	psDest->Init(((float32)sPlace.iX + (psUV->x * (float32)sPlace.iWidth)) / fSize, ((float32)sPlace.iY + (psUV->y * (float32)sPlace.iHeight)) / fSize);
}


//////////////////////////////////////////////////////////////////////////
//
// The page's texels (VIRTUAL_PAGE_TEXELS square, 0xAARRGGBB, either may be
// NULL), and a margin round them, baked from every mesh whose layout is
// over them, as each is at this level; then filled out from the texels
// covered, and the page cut out of the middle.
//
//////////////////////////////////////////////////////////////////////////
void CVirtualTexture::BakePage(int32 iLevel, int32 iX, int32 iY, uint32* puiColours, uint32* puiNormals)
{
	CMeshBakeRegion		cRegion;
	SMeshBakePlace		sPlace;
	SMeshBakeSettings	sSettings;
	SVirtualPlace		sMesh;
	CArrayLargeUint32	auiTints;
	float32				fScale;
	float32				fLeft;
	float32				fTop;
	float32				fRight;
	float32				fBottom;
	int32				iSize;
	int32				iOriginX;
	int32				iOriginY;
	int					iMesh;

	iSize = VIRTUAL_PAGE_TEXELS + (2 * VIRTUAL_BAKE_MARGIN);
	iOriginX = (iX * VIRTUAL_PAGE_USED) - VIRTUAL_PAGE_BORDER - VIRTUAL_BAKE_MARGIN;
	iOriginY = (iY * VIRTUAL_PAGE_USED) - VIRTUAL_PAGE_BORDER - VIRTUAL_BAKE_MARGIN;
	fScale = 1.0f / (float32)(1 << iLevel);

	sSettings.Init();
	sSettings.iSamples = ((1 << iLevel) < miSamples) ? (1 << iLevel) : miSamples;
	sSettings.fRelief = 0.0f;

	cRegion.Init(iSize, iSize);
	for (iMesh = 0; iMesh < NumMeshes(); iMesh++)
	{
		GetPlace(iMesh, &sMesh);
		fLeft = (float32)sMesh.iX * fScale;
		fTop = (float32)sMesh.iY * fScale;
		fRight = (float32)(sMesh.iX + sMesh.iWidth) * fScale;
		fBottom = (float32)(sMesh.iY + sMesh.iHeight) * fScale;
		if ((fRight <= (float32)iOriginX) || (fLeft >= (float32)(iOriginX + iSize)) || (fBottom <= (float32)iOriginY) || (fTop >= (float32)(iOriginY + iSize)))
		{
			continue;
		}

		auiTints.Init();
		MeshBakeTints(&auiTints, &mapMeshes.Get(iMesh));
		sPlace.Init((float32)sMesh.iWidth * fScale, (float32)sMesh.iHeight * fScale, fLeft - (float32)iOriginX, fTop - (float32)iOriginY);
		cRegion.Bake(&mapMeshes.Get(iMesh), 0, &mapTextures.Get(iMesh), auiTints.GetData(), &sSettings, &sPlace, true);
		auiTints.Kill();
	}
	cRegion.Dilate();
	cRegion.GetTexels(VIRTUAL_BAKE_MARGIN, VIRTUAL_BAKE_MARGIN, VIRTUAL_PAGE_TEXELS, VIRTUAL_PAGE_TEXELS, puiColours, puiNormals);
	cRegion.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVirtualTexture::PageName(CChars* psz, int32 iLevel, int32 iX, int32 iY)
{
	psz->Init(GetName());
	psz->Append("/Page/");
	psz->Append(iLevel);
	psz->Append("/");
	psz->Append(iX);
	psz->Append("/");
	psz->Append(iY);
}


//////////////////////////////////////////////////////////////////////////
//
// The page, from the database if it was stored, else baked (and stored
// with mbStore).  pcEncoder encodes it; its tables are only read.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CVirtualPage> CVirtualTexture::GetPage(int32 iLevel, int32 iX, int32 iY, CBC7Encoder* pcEncoder)
{
	Ptr<CVirtualPage>	pPage;
	CChars				szName;
	uint32*				puiColours;
	uint32*				puiNormals;
	bool				bStore;

	bStore = mbStore && IsNamed();
	if (bStore)
	{
		PageName(&szName, iLevel, iX, iY);
		pPage = gcObjects.Get(szName.Text());
		if (pPage.IsNotNull())
		{
			szName.Kill();
			return pPage;
		}
		pPage = ONMalloc<CVirtualPage>(szName.Text(), iLevel, iX, iY);
		szName.Kill();
	}
	else
	{
		pPage = OMalloc<CVirtualPage>(iLevel, iX, iY);
	}

	puiColours = (uint32*)gcSystemAllocator.Malloc((lsize)VIRTUAL_PAGE_TEXELS * VIRTUAL_PAGE_TEXELS * sizeof(uint32));
	puiNormals = (uint32*)gcSystemAllocator.Malloc((lsize)VIRTUAL_PAGE_TEXELS * VIRTUAL_PAGE_TEXELS * sizeof(uint32));
	BakePage(iLevel, iX, iY, puiColours, puiNormals);
	miPagesBaked++;
	pPage->SetTexels(puiColours, puiNormals, pcEncoder);
	gcSystemAllocator.Free(puiNormals);
	gcSystemAllocator.Free(puiColours);

	if (bStore)
	{
		gcObjects.ForceSave(&pPage);
	}
	return pPage;
}


//////////////////////////////////////////////////////////////////////////
//
// The stored pages a mesh's layout touches, at every level, are thrown
// away, so they're baked again when they're next wanted.
//
//////////////////////////////////////////////////////////////////////////
void CVirtualTexture::Changed(int iMesh)
{
	Ptr<CVirtualPage>	pPage;
	SVirtualPlace		sPlace;
	CChars				szName;
	int32				iLevel;
	int32				iLeft;
	int32				iTop;
	int32				iRight;
	int32				iBottom;
	int32				x;
	int32				y;
	int32				iUsed;
	int32				iReach;

	if (!mbStore || !IsNamed())
	{
		return;
	}
	GetPlace(iMesh, &sPlace);
	for (iLevel = 0; iLevel < miLevels; iLevel++)
	{
		//A page's texels at this level are VIRTUAL_PAGE_USED of its, as many shifted up by the level at level 0; its border
		//and the bake's margin round it reach that much further.
		iUsed = VIRTUAL_PAGE_USED << iLevel;
		iReach = (VIRTUAL_PAGE_BORDER + VIRTUAL_BAKE_MARGIN) << iLevel;
		iLeft = (sPlace.iX - iReach) / iUsed;
		iTop = (sPlace.iY - iReach) / iUsed;
		iRight = (sPlace.iX + sPlace.iWidth + iReach) / iUsed;
		iBottom = (sPlace.iY + sPlace.iHeight + iReach) / iUsed;
		iLeft = (iLeft < 0) ? 0 : iLeft;
		iTop = (iTop < 0) ? 0 : iTop;
		iRight = (iRight >= NumPages(iLevel)) ? (NumPages(iLevel) - 1) : iRight;
		iBottom = (iBottom >= NumPages(iLevel)) ? (NumPages(iLevel) - 1) : iBottom;
		for (y = iTop; y <= iBottom; y++)
		{
			for (x = iLeft; x <= iRight; x++)
			{
				PageName(&szName, iLevel, x, y);
				pPage = gcObjects.Get(szName.Text());
				szName.Kill();
				if (pPage.IsNotNull())
				{
					pPage->Destroy();
					pPage = NULL;
				}
			}
		}
	}
}

