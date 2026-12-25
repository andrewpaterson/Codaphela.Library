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
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Version.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/FileUtil.h"
#include "MeshEditor.h"
#include "MeshPolygonCut.h"
#include "OBJWriter.h"
#include "PNGWriter.h"
#include "Scene.h"


//A corner of a line in the file.  iUV and iNormal are -1 if it has none.  iNormal is the mesh's until AddOBJNormals.
struct SOBJCorner
{
	int		iPosition;
	int		iUV;
	int		iNormal;
};


typedef CArrayTemplate<SOBJCorner>	CArrayOBJCorner;


//What's in a mesh that goes in a file, and the lines the file's faces will be.
struct SOBJFaces
{
	CMesh*			pcMesh;
	CMeshUVLayer*	pcUVLayer;  //NULL if the file has no UVs.  A file only holds one layer of them.
	bool			bNormals;
	bool			bMaterials;  //A line is of one material.
	CArrayOBJCorner	asCorners;
	CArrayInt		aiLineSizes;
	CArrayInt		aiLineFaces;  //One of the faces each line is.

	void	Init(CMesh* pcMesh);
	void	Kill(void);
};


//How much of a file is written already: what a mesh's own indices count on from.
struct SOBJWritten
{
	int		iPositions;
	int		iUVs;
	int		iNormals;
};


//Where one of a scene's meshes is, for a file of the world's.
struct SOBJPlace
{
	CArrayFloat32Vec3	asPositions;
	SFloat4x4			sWorld;
	bool				bMirrored;  //By sWorld, so its lines go the other way round.
};


//A scene's materials, each written once: what the file calls each, and its image's file, empty for none.
struct SOBJMaterials
{
	CArrayTemplate<CMaterial*>	apcMaterials;
	CArrayChars					aszNames;
	CArrayChars					aszImages;
};


//The faces' material where a mesh has none.
#define OBJ_NO_MATERIAL		(-1)


//Normals this close are one normal: a written normal is rounded to more than this.
#define OBJ_SAME_NORMAL_TOLERANCE	(1.0f / 65536.0f)


//Each number has this many decimals, and OBJ_UNITS of the last of them are one.
#define OBJ_DECIMALS		6
#define OBJ_UNITS			1000000
#define OBJ_LARGEST_UNITS	1000000000000.0  //A number this large is written by CChars.


//////////////////////////////////////////////////////////////////////////
//
// By whole numbers: CChars works each out with CNumber, to any
// precision, which was nearly all the time a large file took.  Below
// 1,000 the text is CChars's; from there it stops at nine figures and
// this doesn't.
//
//////////////////////////////////////////////////////////////////////////
static void AddOBJNumber(CLargeChars* psz, float32 f)
{
	char	szText[32];
	size	uiAt;
	size	uiDecimals;
	uint64	uiUnits;
	float64	fSize;

	fSize = fabs((float64)f);
	if (!(fSize < OBJ_LARGEST_UNITS))
	{
		psz->Append(f, OBJ_DECIMALS);
		return;
	}

	uiUnits = (uint64)(fSize * OBJ_UNITS + 0.5);
	if ((f < 0.0f) && (uiUnits != 0))
	{
		psz->Append('-');
	}

	uiAt = sizeof(szText) - 1;
	szText[uiAt] = 0;
	uiDecimals = 0;
	while ((uiUnits != 0) || (uiDecimals <= OBJ_DECIMALS))
	{
		if (uiDecimals == OBJ_DECIMALS)
		{
			uiAt--;
			szText[uiAt] = '.';
		}
		uiAt--;
		szText[uiAt] = (char)('0' + (uiUnits % 10));
		uiUnits /= 10;
		uiDecimals++;
	}
	psz->Append(&szText[uiAt]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddOBJHeading(CLargeChars* psz)
{
	psz->Append("# Codaphela Wavefront OBJ Exporter ");
	psz->Append(ENGINE_VERSION);
	psz->Append(" - copyright 2025 Andrew Paterson");
	psz->AppendNewLine();
	psz->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddOBJName(CMesh* pcMesh, CLargeChars* psz)
{
	psz->Append("#\n");
	psz->Append("# ");
	psz->Append(pcMesh->GetName());
	psz->AppendNewLine();
	psz->Append("#\n");
	psz->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddOBJVector(CLargeChars* psz, const char* szStart, SFloat32Vec3* psVector)
{
	psz->Append(szStart);
	AddOBJNumber(psz, psVector->x);
	psz->Append(" ");
	AddOBJNumber(psz, psVector->y);
	psz->Append(" ");
	AddOBJNumber(psz, psVector->z);
	psz->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// Where they are in the mesh, or for one that's placed in the world.
//
//////////////////////////////////////////////////////////////////////////
static void AddOBJVertices(CMesh* pcMesh, SOBJPlace* psPlace, CLargeChars* psz)
{
	int				i;
	SFloat32Vec3	sPosition;
	int				iNumPositions;

	iNumPositions = pcMesh->NumCorners();
	for (i = 0; i < iNumPositions; i++)
	{
		sPosition = (psPlace == NULL) ? *pcMesh->GetPosition(i) : *psPlace->asPositions.Get(i);
		sPosition.Fix();

		AddOBJVector(psz, "v  ", &sPosition);
	}

	psz->Append("# ");
	psz->Append(iNumPositions);
	psz->Append(" vertices\n");
	psz->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// A corner of a face: its own normal if it has one, or the face's flat one.
//
//////////////////////////////////////////////////////////////////////////
static void GetOBJCorner(SOBJFaces* psFaces, int iFace, int iFaceCorner, SOBJCorner* psCorner)
{
	SMeshNormalFace*	psFaceNormal;

	psCorner->iPosition = psFaces->pcMesh->GetFaceCorners(iFace)[iFaceCorner];
	psCorner->iUV = psFaces->pcUVLayer ? psFaces->pcUVLayer->mcFaces.Get(iFace)->aiUVs[iFaceCorner] : -1;
	psCorner->iNormal = -1;
	if (psFaces->bNormals)
	{
		psFaceNormal = psFaces->pcMesh->mcNormals.mcFaces.Get(iFace);
		psCorner->iNormal = psFaceNormal->aiCornerNormals[iFaceCorner];
		if (psCorner->iNormal < 0)
		{
			psCorner->iNormal = psFaceNormal->iFaceNormal;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool AreOBJNormalsSame(CMesh* pcMesh, int iNormal1, int iNormal2)
{
	SFloat32Vec3*	psNormal1;
	SFloat32Vec3*	psNormal2;

	if (iNormal1 == iNormal2)
	{
		return true;
	}
	psNormal1 = pcMesh->mcNormals.mcNormals.Get(iNormal1);
	psNormal2 = pcMesh->mcNormals.mcNormals.Get(iNormal2);
	return (fabsf(psNormal1->x - psNormal2->x) <= OBJ_SAME_NORMAL_TOLERANCE) &&
		   (fabsf(psNormal1->y - psNormal2->y) <= OBJ_SAME_NORMAL_TOLERANCE) &&
		   (fabsf(psNormal1->z - psNormal2->z) <= OBJ_SAME_NORMAL_TOLERANCE);
}


//////////////////////////////////////////////////////////////////////////
//
// A line in a file only has one UV and one normal for each corner.  False if
// a polygon's faces don't agree about one, as with a seam across it.
//
//////////////////////////////////////////////////////////////////////////
static bool DoOBJPolygonCornersAgree(SOBJFaces* psFaces, CArrayMeshPolygonEdge* pasEdges, CArrayMeshPolygonEdge* pasLoop)
{
	SMeshPolygonEdge*	psEdge;
	SMeshPolygonEdge*	psLoop;
	SOBJCorner	sCorner;
	SOBJCorner	sLoopCorner;
	size		i;
	size		j;
	size		uiNumEdges;
	size		uiNumLoop;

	uiNumEdges = pasEdges->NumElements();
	uiNumLoop = pasLoop->NumElements();
	for (i = 0; i < uiNumEdges; i++)
	{
		psEdge = pasEdges->Get(i);
		GetOBJCorner(psFaces, psEdge->iFace, psEdge->iFaceCorner, &sCorner);
		for (j = 0; j < uiNumLoop; j++)
		{
			psLoop = pasLoop->Get(j);
			if (psLoop->iFrom == psEdge->iFrom)
			{
				GetOBJCorner(psFaces, psLoop->iFace, psLoop->iFaceCorner, &sLoopCorner);
				if (sCorner.iUV != sLoopCorner.iUV)
				{
					return false;
				}
				if (psFaces->bNormals && !AreOBJNormalsSame(psFaces->pcMesh, sCorner.iNormal, sLoopCorner.iNormal))
				{
					return false;
				}
			}
		}
	}
	return true;
}


//The slot of the mesh's materials a face has.
static int GetOBJSlot(CMesh* pcMesh, int iFace)
{
	return ((size)iFace < pcMesh->mcMaterials.mcFaces.NumElements()) ? (int)pcMesh->mcMaterials.mcFaces.GetValue(iFace) : OBJ_NO_MATERIAL;
}


static bool DoOBJPolygonMaterialsAgree(CMesh* pcMesh, CArrayMeshPolygonEdge* pasEdges)
{
	size	i;

	for (i = 1; i < pasEdges->NumElements(); i++)
	{
		if (GetOBJSlot(pcMesh, pasEdges->Get(i)->iFace) != GetOBJSlot(pcMesh, pasEdges->Get(0)->iFace))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a polygon as one line, starting from its lowest numbered corner, so
// that the line doesn't depend on how the polygon was cut into faces.  False
// if one line can't say what its faces do, and then it's left to its faces.
//
//////////////////////////////////////////////////////////////////////////
static bool AddOBJPolygonLine(SOBJFaces* psFaces, CMeshPolygon* pcPolygon)
{
	CArrayMeshPolygonEdge	asEdges;
	CArrayMeshPolygonEdge	asLoop;
	SMeshPolygonEdge*	psLoop;
	SOBJCorner*		psCorner;
	int				iFirstNormal;
	bool			bResult;
	size			i;
	size			uiNumLoop;

	asEdges.Init();
	asLoop.Init();

	bResult = GetMeshPolygonLoop(psFaces->pcMesh, pcPolygon, &asEdges, &asLoop);
	bResult = bResult && DoOBJPolygonCornersAgree(psFaces, &asEdges, &asLoop) && (!psFaces->bMaterials || DoOBJPolygonMaterialsAgree(psFaces->pcMesh, &asEdges));
	if (bResult)
	{
		uiNumLoop = asLoop.NumElements();
		for (i = 0; i < uiNumLoop; i++)
		{
			psLoop = asLoop.Get(i);
			psCorner = psFaces->asCorners.Add();
			GetOBJCorner(psFaces, psLoop->iFace, psLoop->iFaceCorner, psCorner);

			//A flat polygon's faces each have a normal, and it only needs one.
			if (i == 0)
			{
				iFirstNormal = psCorner->iNormal;
			}
			else if (psFaces->bNormals && AreOBJNormalsSame(psFaces->pcMesh, iFirstNormal, psCorner->iNormal))
			{
				psCorner->iNormal = iFirstNormal;
			}
		}
		psFaces->aiLineSizes.Add((int)uiNumLoop);
		psFaces->aiLineFaces.Add(asLoop.Get(0)->iFace);
	}

	asLoop.Kill();
	asEdges.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddOBJFaceLine(SOBJFaces* psFaces, int iFace)
{
	int		i;

	for (i = 0; i < NUM_FACE_CORNERS; i++)
	{
		GetOBJCorner(psFaces, iFace, i, psFaces->asCorners.Add());
	}
	psFaces->aiLineSizes.Add(NUM_FACE_CORNERS);
	psFaces->aiLineFaces.Add(iFace);
}


//////////////////////////////////////////////////////////////////////////
//
// A line for each face, in order, but for a polygon that can be one line,
// which goes where its first face would.  pcPolygons is NULL for a mesh on
// its own.  A face added directly to the mesh has no polygon.
//
//////////////////////////////////////////////////////////////////////////
static void AddOBJLines(SOBJFaces* psFaces, CMeshPolygons* pcPolygons)
{
	CArrayLargeInt	aiPolygonLines;  //-1 for not looked at yet, 1 if it's a line, 0 if it's left to its faces.
	int			iNumFaces;
	int			iPolygon;
	int			i;

	aiPolygonLines.Init();
	if (pcPolygons)
	{
		aiPolygonLines.Resize(pcPolygons->mcPolygons.NumElements());
		aiPolygonLines.SetArrayValues(-1);
	}

	iNumFaces = psFaces->pcMesh->NumFaces();
	for (i = 0; i < iNumFaces; i++)
	{
		iPolygon = -1;
		if (pcPolygons && (i < (int)pcPolygons->maiFacesToPolygons.NumElements()))
		{
			iPolygon = pcPolygons->maiFacesToPolygons.GetValue(i);
		}

		if (iPolygon == -1)
		{
			AddOBJFaceLine(psFaces, i);
		}
		else
		{
			if (aiPolygonLines.GetValue(iPolygon) == -1)
			{
				aiPolygonLines.SetValue(iPolygon, AddOBJPolygonLine(psFaces, pcPolygons->mcPolygons.Get(iPolygon)) ? 1 : 0);
			}
			if (aiPolygonLines.GetValue(iPolygon) == 0)
			{
				AddOBJFaceLine(psFaces, i);
			}
		}
	}

	aiPolygonLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A normal stays at a right angle to its surface however that's scaled: it
// goes by the matrix's cofactors, which turn it round in a mirror, and back.
//
//////////////////////////////////////////////////////////////////////////
static void PlaceOBJNormal(SFloat32Vec3* psNormal, SOBJPlace* psPlace)
{
	SFloat32Vec3	sX;
	SFloat32Vec3	sY;
	SFloat32Vec3	sZ;
	SFloat32Vec3	sAcross;
	SFloat32Vec3	sPlaced;

	sX.Init(psPlace->sWorld.x.x, psPlace->sWorld.x.y, psPlace->sWorld.x.z);
	sY.Init(psPlace->sWorld.y.x, psPlace->sWorld.y.y, psPlace->sWorld.y.z);
	sZ.Init(psPlace->sWorld.z.x, psPlace->sWorld.z.y, psPlace->sWorld.z.z);
	Float32Vec3Cross(&sAcross, &sY, &sZ);
	sPlaced = sAcross * psNormal->x;
	Float32Vec3Cross(&sAcross, &sZ, &sX);
	sPlaced += sAcross * psNormal->y;
	Float32Vec3Cross(&sAcross, &sX, &sY);
	sPlaced += sAcross * psNormal->z;
	if (psPlace->bMirrored)
	{
		sPlaced *= -1.0f;
	}
	if (sPlaced.Magnitude() > 0.0)
	{
		Float32Vec3Normalise(psNormal, &sPlaced);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only the normals the lines use are written, as a reader makes flat normals
// of its own.  The lines' corners are changed to index what's written.
//
//////////////////////////////////////////////////////////////////////////
static int AddOBJNormals(SOBJFaces* psFaces, SOBJPlace* psPlace, CLargeChars* psz)
{
	CMeshNormals*	pcNormals;
	CArrayInt		aiOBJNormals;
	SOBJCorner*		psCorner;
	SFloat32Vec3	sNormal;
	int				iNumNormals;
	int				iNumWritten;
	size			i;
	size			uiNumCorners;

	if (!psFaces->bNormals)
	{
		return 0;
	}

	pcNormals = &psFaces->pcMesh->mcNormals;
	iNumNormals = (int)pcNormals->mcNormals.NumElements();
	aiOBJNormals.Init();
	aiOBJNormals.Resize(iNumNormals);
	aiOBJNormals.SetArrayValues(-1);

	uiNumCorners = psFaces->asCorners.NumElements();
	for (i = 0; i < uiNumCorners; i++)
	{
		aiOBJNormals.SetValue(psFaces->asCorners.Get(i)->iNormal, 0);
	}

	iNumWritten = 0;
	for (i = 0; i < (size)iNumNormals; i++)
	{
		if (aiOBJNormals.GetValue(i) == 0)
		{
			aiOBJNormals.SetValue(i, iNumWritten);
			iNumWritten++;

			sNormal = *pcNormals->mcNormals.Get(i);
			if (psPlace != NULL)
			{
				PlaceOBJNormal(&sNormal, psPlace);
			}
			sNormal.Fix();

			AddOBJVector(psz, "vn ", &sNormal);
		}
	}

	for (i = 0; i < uiNumCorners; i++)
	{
		psCorner = psFaces->asCorners.Get(i);
		psCorner->iNormal = aiOBJNormals.GetValue(psCorner->iNormal);
	}
	aiOBJNormals.Kill();

	psz->Append("# ");
	psz->Append(iNumWritten);
	psz->Append(" vertex normals\n");
	psz->AppendNewLine();
	return iNumWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// As the mesh has them, V going down an image, or with bUp as other
// programs read them.
//
//////////////////////////////////////////////////////////////////////////
static void AddOBJTextureCoords(CMeshUVLayer* pcUVLayer, bool bUp, CLargeChars* psz)
{
	lsize			i;
	SFloat32Vec2	sUV;
	lsize			uiNumUVs;

	if (!pcUVLayer)
	{
		return;
	}

	uiNumUVs = pcUVLayer->mcUVs.NumElements();
	for (i = 0; i < uiNumUVs; i++)
	{
		sUV = *pcUVLayer->mcUVs.Get(i);
		if (bUp)
		{
			sUV.y = 1.0f - sUV.y;
		}
		sUV.Fix();

		psz->Append("vt ");
		AddOBJNumber(psz, sUV.x);
		psz->Append(" ");
		AddOBJNumber(psz, sUV.y);
		psz->AppendNewLine();
	}

	psz->Append("# ");
	psz->Append(uiNumUVs);
	psz->Append(" texture coords\n");
	psz->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// A file's indices count from 1, over all its meshes.  A corner with a normal and no UV is written
// v//n.
//
//////////////////////////////////////////////////////////////////////////
static void AddOBJFaceCorner(CLargeChars* psz, SOBJCorner* psCorner, SOBJWritten* psWritten)
{
	psz->Append(psWritten->iPositions + psCorner->iPosition + 1);

	if ((psCorner->iUV >= 0) || (psCorner->iNormal >= 0))
	{
		psz->Append("/");
		if (psCorner->iUV >= 0)
		{
			psz->Append(psWritten->iUVs + psCorner->iUV + 1);
		}
	}

	if (psCorner->iNormal >= 0)
	{
		psz->Append("/");
		psz->Append(psWritten->iNormals + psCorner->iNormal + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The material a slot is, the instance's own if it has one there.  NULL for
// none.
//
//////////////////////////////////////////////////////////////////////////
static CMaterial* GetOBJMaterial(CInstanceMesh* pcInstanceMesh, CMesh* pcMesh, int iSlot)
{
	if (iSlot < 0)
	{
		return NULL;
	}
	if (((size)iSlot < pcInstanceMesh->mapMaterials.NumElements()) && pcInstanceMesh->mapMaterials.Get(iSlot).IsNotNull())
	{
		return &pcInstanceMesh->mapMaterials.Get(iSlot);
	}
	return ((size)iSlot < pcMesh->mcMaterials.mapMaterials.NumElements()) ? &pcMesh->mcMaterials.mapMaterials.Get(iSlot) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The name the file has for a material, which it's given when it's first
// used: its own, or Material, with no spaces, and a number after it if
// another has that.
//
//////////////////////////////////////////////////////////////////////////
static CChars* NameOBJMaterial(CMaterial* pcMaterial, SOBJMaterials* psMaterials)
{
	CChars	szName;
	CChars	szTry;
	size	i;
	int		iNumber;

	for (i = 0; i < psMaterials->apcMaterials.NumElements(); i++)
	{
		if (*psMaterials->apcMaterials.Get(i) == pcMaterial)
		{
			return psMaterials->aszNames.Get(i);
		}
	}

	szName.Init(pcMaterial->mszName.Empty() ? "Material" : pcMaterial->mszName.Text());
	for (i = 0; i < szName.Length(); i++)
	{
		if (strchr(" \t\r\n\\/:*?\"<>|#", szName.GetChar(i)) != NULL)
		{
			szName.SetChar(i, '_');
		}
	}
	szTry.Init(szName.Text());
	for (iNumber = 2; psMaterials->aszNames.ContainsIgnoreCase(szTry.Text()); iNumber++)
	{
		szTry.Set(szName.Text());
		szTry.Append("_");
		szTry.Append(iNumber);
	}
	szName.Kill();
	psMaterials->apcMaterials.Add(&pcMaterial);
	psMaterials->aszNames.Add(szTry.Text());
	psMaterials->aszImages.Add("");
	szTry.Kill();
	return psMaterials->aszNames.Tail();
}


//Faces with no material have none from here on: a name the MTL doesn't have.
static void AddOBJUseMaterial(CMaterial* pcMaterial, SOBJMaterials* psMaterials, CLargeChars* psz)
{
	psz->Append("usemtl ");
	psz->Append((pcMaterial == NULL) ? "None" : NameOBJMaterial(pcMaterial, psMaterials)->Text());
	psz->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// The faces' lines, the indices counting on from psWritten.  With
// psMaterials, pcMesh's materials are named before the lines that have them.
//
//////////////////////////////////////////////////////////////////////////
static void AddOBJFaces(SOBJFaces* psFaces, SOBJWritten* psWritten, bool bReversed, CInstanceMesh* pcMesh, SOBJMaterials* psMaterials, CLargeChars* psz)
{
	size	i;
	size	uiNumLines;
	size	uiCorner;
	int		iLineSize;
	int		iSlot;
	int		iLastSlot;
	int		j;
	bool	bTriangles;

	bTriangles = true;
	uiCorner = 0;
	iLastSlot = OBJ_NO_MATERIAL;
	uiNumLines = psFaces->aiLineSizes.NumElements();
	for (i = 0; i < uiNumLines; i++)
	{
		iLineSize = psFaces->aiLineSizes.GetValue(i);
		bTriangles &= iLineSize == NUM_FACE_CORNERS;

		if (psMaterials != NULL)
		{
			iSlot = GetOBJSlot(psFaces->pcMesh, psFaces->aiLineFaces.GetValue(i));
			if ((iSlot != iLastSlot) || (i == 0))
			{
				AddOBJUseMaterial(GetOBJMaterial(pcMesh, psFaces->pcMesh, iSlot), psMaterials, psz);
				iLastSlot = iSlot;
			}
		}
		psz->Append("f  ");
		for (j = 0; j < iLineSize; j++)
		{
			if (j > 0)
			{
				psz->Append(" ");
			}
			AddOBJFaceCorner(psz, psFaces->asCorners.Get(uiCorner + (bReversed ? iLineSize - 1 - j : j)), psWritten);
		}
		uiCorner += (size)iLineSize;
		psz->AppendNewLine();
	}

	psz->Append("# ");
	psz->Append(uiNumLines);
	psz->Append(bTriangles ? " triangles\n" : " polygons\n");
	psz->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// The mesh's first UV layer, and its normals if it has them.
//
//////////////////////////////////////////////////////////////////////////
void SOBJFaces::Init(CMesh* pcMesh)
{
	this->pcMesh = pcMesh;
	pcUVLayer = NULL;
	if (pcMesh->mcUVs.InUse() && (pcMesh->mcUVs.mcLayers.NumElements() > 0) && (pcMesh->mcUVs.mcLayers.Get(0)->mcUVs.NumElements() > 0))
	{
		pcUVLayer = pcMesh->mcUVs.mcLayers.Get(0);
	}
	bNormals = pcMesh->mcNormals.InUse();
	bMaterials = false;
	asCorners.Init();
	aiLineSizes.Init();
	aiLineFaces.Init();
}


void SOBJFaces::Kill(void)
{
	aiLineFaces.Kill();
	aiLineSizes.Kill();
	asCorners.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SaveOBJFaces(CMesh* pcMesh, CMeshPolygons* pcPolygons, const char* szFilename)
{
	CTextFile	cTextFile;
	SOBJFaces	sFaces;
	SOBJWritten	sWritten;
	bool		bResult;

	sFaces.Init(pcMesh);
	AddOBJLines(&sFaces, pcPolygons);
	memset(&sWritten, 0, sizeof(sWritten));

	cTextFile.Init();
	AddOBJHeading(&cTextFile.mcText);
	AddOBJName(pcMesh, &cTextFile.mcText);
	AddOBJVertices(pcMesh, NULL, &cTextFile.mcText);
	AddOBJNormals(&sFaces, NULL, &cTextFile.mcText);
	AddOBJTextureCoords(sFaces.pcUVLayer, false, &cTextFile.mcText);
	AddOBJFaces(&sFaces, &sWritten, false, NULL, NULL, &cTextFile.mcText);

	bResult = cTextFile.Write(szFilename);

	cTextFile.Kill();
	sFaces.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SaveOBJ(CMesh* pcMesh, const char* szFilename)
{
	return SaveOBJFaces(pcMesh, NULL, szFilename);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SaveOBJ(CMeshEditor* pcEditor, const char* szFilename)
{
	return SaveOBJFaces(&pcEditor->mpMesh, &pcEditor->mpMesh->mcPolygons, szFilename);
}


//////////////////////////////////////////////////////////////////////////
//
// One of the scene's meshes, where it stands.  One posed by a skeleton has
// no normals, as they're the unposed mesh's.  Nothing for one with no
// connection to stand at.
//
//////////////////////////////////////////////////////////////////////////
static void AddOBJInstanceMesh(CInstance* pcInstance, CInstanceMesh* pcInstanceMesh, SOBJWritten* psWritten, SOBJMaterials* psMaterials, CLargeChars* psz)
{
	SOBJFaces	sFaces;
	SOBJPlace	sPlace;
	SFloat4x4	sInverse;
	CMesh*		pcMesh;
	float32		fDeterminant;
	int			iNumNormals;

	sPlace.asPositions.Init();
	if (pcInstanceMesh->Pose(&sPlace.asPositions) && (pcInstanceMesh->mpEditor->GetOutput() == pcInstanceMesh->mpEditor->mpMesh))
	{
		pcMesh = &pcInstanceMesh->mpEditor->mpMesh;
		sFaces.Init(pcMesh);
		sFaces.bMaterials = true;
		sPlace.sWorld.Identity();
		sPlace.bMirrored = false;
		if (pcInstanceMesh->IsSkinned())
		{
			sFaces.bNormals = false;
		}
		else
		{
			sPlace.sWorld = pcInstanceMesh->mapConnections.Get(0)->msWorldMatrix;
			fDeterminant = 0.0f;
			Float4x4Inverse(&sInverse, &fDeterminant, &sPlace.sWorld);
			sPlace.bMirrored = (fDeterminant < 0.0f);
		}
		AddOBJLines(&sFaces, &pcMesh->mcPolygons);

		psz->Append("o ");
		psz->Append(pcInstance->mszName.Empty() ? "Object" : pcInstance->mszName.Text());
		psz->AppendNewLine();
		AddOBJVertices(pcMesh, &sPlace, psz);
		AddOBJTextureCoords(sFaces.pcUVLayer, true, psz);
		iNumNormals = AddOBJNormals(&sFaces, &sPlace, psz);
		AddOBJFaces(&sFaces, psWritten, sPlace.bMirrored, pcInstanceMesh, psMaterials, psz);
		psWritten->iNormals += iNumNormals;
		psWritten->iPositions += pcMesh->NumCorners();
		psWritten->iUVs += (sFaces.pcUVLayer != NULL) ? (int)sFaces.pcUVLayer->mcUVs.NumElements() : 0;
		sFaces.Kill();
	}
	sPlace.asPositions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The materials' file and their images.  An image two materials have is
// written once.  What's written is added to paszFiles, as is what couldn't
// be, a part of it perhaps being there.
//
//////////////////////////////////////////////////////////////////////////
static bool SaveOBJMaterials(SOBJMaterials* psMaterials, const char* szStem, CArrayChars* paszFiles)
{
	CTextFile			cTextFile;
	CMaterial*			pcMaterial;
	CImageColourARGB*	pcDiffuse;
	Ptr<CImage>			pImage;
	CChars				szFile;
	bool				bResult;
	size				i;
	size				j;

	cTextFile.Init();
	AddOBJHeading(&cTextFile.mcText);
	bResult = true;
	for (i = 0; bResult && (i < psMaterials->apcMaterials.NumElements()); i++)
	{
		pcMaterial = *psMaterials->apcMaterials.Get(i);
		pcDiffuse = &pcMaterial->msProperties.mcDiffuseColour;
		cTextFile.mcText.Append("newmtl ");
		cTextFile.mcText.Append(psMaterials->aszNames.Get(i)->Text());
		cTextFile.mcText.Append("\nKd ");
		AddOBJNumber(&cTextFile.mcText, pcDiffuse->mfRed);
		cTextFile.mcText.Append(" ");
		AddOBJNumber(&cTextFile.mcText, pcDiffuse->mfGreen);
		cTextFile.mcText.Append(" ");
		AddOBJNumber(&cTextFile.mcText, pcDiffuse->mfBlue);
		cTextFile.mcText.Append("\n");

		pImage = pcMaterial->GetImage(MI_Diffuse)->mpImage;
		if (pImage.IsNotNull())
		{
			for (j = 0; (j < i) && ((*psMaterials->apcMaterials.Get(j))->GetImage(MI_Diffuse)->mpImage != pImage); j++)
			{
			}
			if (j < i)
			{
				psMaterials->aszImages.Get(i)->Set(psMaterials->aszImages.Get(j)->Text());
			}
			else
			{
				szFile.Init(szStem);
				szFile.Append("_");
				szFile.Append(psMaterials->aszNames.Get(i)->Text());
				szFile.Append(".png");
				paszFiles->Add(szFile.Text());
				bResult = SavePNG(pImage, szFile.Text());
				psMaterials->aszImages.Get(i)->Set(FindPathFileName(szFile.Text()));
				szFile.Kill();
			}
			cTextFile.mcText.Append("map_Kd ");
			cTextFile.mcText.Append(psMaterials->aszImages.Get(i)->Text());
			cTextFile.mcText.Append("\n");
		}
		cTextFile.mcText.AppendNewLine();
	}

	if (bResult)
	{
		szFile.Init(szStem);
		szFile.Append(".mtl");
		paszFiles->Add(szFile.Text());
		bResult = cTextFile.Write(szFile.Text());
		szFile.Kill();
	}
	cTextFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SaveOBJ(CScene* pcScene, const char* szFilename)
{
	CTextFile		cTextFile;
	CFileUtil		cFileUtil;
	SOBJMaterials	sMaterials;
	SOBJWritten		sWritten;
	CInstance*		pcInstance;
	CArrayChars		aszFiles;
	CChars			szStem;
	bool			bResult;
	size			i;
	size			j;

	pcScene->UpdateConnections();
	sMaterials.apcMaterials.Init();
	sMaterials.aszNames.Init();
	sMaterials.aszImages.Init();
	memset(&sWritten, 0, sizeof(sWritten));
	aszFiles.Init();
	szStem.Init(szFilename, 0, (size)(FindPathStemEnd(szFilename) - szFilename));

	cTextFile.Init();
	AddOBJHeading(&cTextFile.mcText);
	cTextFile.mcText.Append("mtllib ");
	cTextFile.mcText.Append(FindPathFileName(szStem.Text()));
	cTextFile.mcText.Append(".mtl\n\n");
	for (i = 0; i < pcScene->mapInstances.NumElements(); i++)
	{
		pcInstance = &pcScene->mapInstances.Get(i);
		for (j = 0; j < pcInstance->mapMeshes.NumElements(); j++)
		{
			AddOBJInstanceMesh(pcInstance, &pcInstance->mapMeshes.Get(j), &sWritten, &sMaterials, &cTextFile.mcText);
		}
	}

	bResult = SaveOBJMaterials(&sMaterials, szStem.Text(), &aszFiles);
	if (bResult)
	{
		aszFiles.Add(szFilename);
		bResult = cTextFile.Write(szFilename);
	}
	for (i = 0; !bResult && (i < aszFiles.NumElements()); i++)
	{
		cFileUtil.Delete(aszFiles.Get(i)->Text());
	}

	cTextFile.Kill();
	szStem.Kill();
	aszFiles.Kill();
	sMaterials.aszImages.Kill();
	sMaterials.aszNames.Kill();
	sMaterials.apcMaterials.Kill();
	return bResult;
}

