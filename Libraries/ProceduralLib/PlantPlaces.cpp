/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/StringHelper.h"
#include "TreeSpecies.h"
#include "PlantPlaces.h"


//139 species in 187 street, 282 park, 224 garden and 438 reserve trees.  Not those known by their genus alone.
static const SPlacePlant gasJohannesburgPlants[] =
{
	{ "Celtis africana",					{  5,  5,  8, 55 } },
	{ "Jacaranda mimosifolia",				{ 61,  5,  5,  0 } },
	{ "Senegalia caffra",					{  5,  2,  0, 51 } },
	{ "Celtis sinensis",					{  6, 25,  8,  5 } },
	{ "Olea europaea subsp. cuspidata",		{  0, 10,  3, 24 } },
	{ "Pinus canariensis",					{  0, 30,  0,  0 } },
	{ "Vachellia robusta",					{  0,  0,  5, 25 } },
	{ "Eucalyptus sideroxylon",				{  0,  6,  0, 23 } },
	{ "Searsia lancea",						{ 11,  9,  1,  6 } },
	{ "Platanus x hispanica",				{ 23,  1,  0,  0 } },
	{ "Afrocanthium gilfillanii",			{  0,  0,  0, 22 } },
	{ "Searsia pyroides",					{  0,  1,  3, 15 } },
	{ "Combretum erythrophyllum",			{  2,  2,  0, 14 } },
	{ "Searsia leptodictya",				{  0,  1,  0, 17 } },
	{ "Vachellia karroo",					{  0,  0,  1, 17 } },
	{ "Viburnum odoratissimum",				{  0,  4, 14,  0 } },
	{ "Ziziphus mucronata",					{  0,  0,  0, 18 } },
	{ "Eucalyptus camaldulensis",			{  0,  3,  0, 14 } },
	{ "Ligustrum lucidum",					{  0, 11,  6,  0 } },
	{ "Dais cotinifolia",					{  0,  0,  1, 15 } },
	{ "Diospyros lycioides",				{  0,  0,  0, 14 } },
	{ "Brachylaena rotundata",				{  0,  0,  0, 13 } },
	{ "Casuarina cunninghamiana",			{  0, 13,  0,  0 } },
	{ "Syzygium paniculatum",				{  0,  0, 13,  0 } },
	{ "Laurus nobilis",						{  0,  0, 12,  0 } },
	{ "Pinus palustris",					{  5,  7,  0,  0 } },
	{ "Robinia pseudoacacia",				{  0, 12,  0,  0 } },
	{ "Vachellia sieberiana",				{  1,  6,  3,  2 } },
	{ "Brachychiton discolor",				{ 11,  0,  0,  0 } },
	{ "Acer buergerianum",					{  3,  5,  2,  0 } },
	{ "Cedrus deodara",						{  1,  7,  2,  0 } },
	{ "Podocarpus falcatus",				{  0,  0,  1,  8 } },
	{ "Taxodium distichum",					{  0,  9,  0,  0 } },
	{ "Acacia decurrens",					{  0,  0,  0,  8 } },
	{ "Brachychiton acerifolius",			{  5,  0,  3,  0 } },
	{ "Chamaecyparis lawsoniana",			{  1,  0,  7,  0 } },
	{ "Eucalyptus saligna",					{  0,  6,  0,  2 } },
	{ "Euclea crispa",						{  0,  0,  0,  8 } },
	{ "Mundulea sericea",					{  0,  0,  0,  8 } },
	{ "Pittosporum tenuifolium",			{  1,  0,  7,  0 } },
	{ "Quercus suber",						{  0,  8,  0,  0 } },
	{ "Celtis australis",					{  0,  7,  0,  0 } },
	{ "Combretum kraussii",					{  0,  7,  0,  0 } },
	{ "Ficus carica",						{  0,  0,  7,  0 } },
	{ "Fraxinus angustifolia",				{  7,  0,  0,  0 } },
	{ "Platycladus orientalis",				{  0,  5,  2,  0 } },
	{ "Podocarpus henkelii",				{  0,  0,  4,  3 } },
	{ "Prunus laurocerasus",				{  0,  0,  7,  0 } },
	{ "Quercus palustris",					{  6,  1,  0,  0 } },
	{ "Quercus robur",						{  1,  6,  0,  0 } },
	{ "Afrocanthium mundianum",				{  0,  0,  0,  6 } },
	{ "Callistemon viminalis",				{  0,  2,  4,  0 } },
	{ "Casuarina equisetifolia",			{  0,  6,  0,  0 } },
	{ "Duranta erecta",						{  0,  0,  6,  0 } },
	{ "Ehretia rigida",						{  0,  0,  0,  6 } },
	{ "Eucalyptus globulus",				{  0,  1,  0,  5 } },
	{ "Indigofera jucunda",					{  0,  0,  6,  0 } },
	{ "Lycianthes rantonnetii",				{  0,  0,  6,  0 } },
	{ "Nuxia floribunda",					{  0,  0,  6,  0 } },
	{ "Quercus acutissima",					{  0,  6,  0,  0 } },
	{ "Vachellia xanthophloea",				{  0,  0,  6,  0 } },
	{ "Citrus limon",						{  0,  0,  5,  0 } },
	{ "Cupressus sempervirens",				{  0,  5,  0,  0 } },
	{ "Lagerstroemia indica",				{  3,  0,  2,  0 } },
	{ "Liquidambar styraciflua",			{  3,  0,  2,  0 } },
	{ "Pinus pinaster",						{  0,  5,  0,  0 } },
	{ "Protea caffra",						{  0,  0,  0,  5 } },
	{ "Prunus domestica",					{  0,  0,  5,  0 } },
	{ "Quercus rugosa",						{  0,  5,  0,  0 } },
	{ "Sequoia sempervirens",				{  0,  5,  0,  0 } },
	{ "Ulmus minor",						{  0,  4,  1,  0 } },
	{ "Arbutus unedo",						{  0,  4,  0,  0 } },
	{ "Grewia occidentalis",				{  0,  0,  0,  4 } },
	{ "Podocarpus latifolius",				{  0,  0,  0,  4 } },
	{ "Populus deltoides",					{  0,  0,  4,  0 } },
	{ "Roystonea regia",					{  3,  0,  1,  0 } },
	{ "Trachycarpus fortunei",				{  4,  0,  0,  0 } },
	{ "Vangueria infausta",					{  0,  0,  0,  4 } },
	{ "Viburnum tinus",						{  0,  0,  4,  0 } },
	{ "Brunfelsia pauciflora",				{  0,  0,  3,  0 } },
	{ "Camellia japonica",					{  0,  0,  3,  0 } },
	{ "Ceratonia siliqua",					{  0,  0,  3,  0 } },
	{ "Cinnamomum camphora",				{  0,  2,  1,  0 } },
	{ "Cupressus funebris",					{  0,  1,  2,  0 } },
	{ "Cussonia spicata",					{  3,  0,  0,  0 } },
	{ "Dombeya rotundifolia",				{  0,  0,  0,  3 } },
	{ "Leucosidea sericea",					{  0,  0,  0,  3 } },
	{ "Ligustrum ovalifolium",				{  0,  0,  3,  0 } },
	{ "Tilia x europaea",					{  0,  3,  0,  0 } },
	{ "Ulmus parvifolia",					{  0,  3,  0,  0 } },
	{ "Ulmus procera",						{  0,  3,  0,  0 } },
	{ "Vepris reflexa",						{  0,  0,  0,  3 } },
	{ "Yucca aloifolia",					{  1,  0,  2,  0 } },
	{ "Aloidendron barberae",				{  1,  0,  0,  1 } },
	{ "Buddleja davidii",					{  0,  0,  2,  0 } },
	{ "Corymbia ficifolia",					{  2,  0,  0,  0 } },
	{ "Cupressus arizonica",				{  1,  1,  0,  0 } },
	{ "Dovyalis zeyheri",					{  0,  0,  0,  2 } },
	{ "Euonymus japonicus",					{  0,  0,  2,  0 } },
	{ "Grevillea robusta",					{  2,  0,  0,  0 } },
	{ "Harpephyllum caffrum",				{  0,  0,  2,  0 } },
	{ "Melia azedarach",					{  0,  2,  0,  0 } },
	{ "Morus alba",							{  1,  0,  1,  0 } },
	{ "Prunus serotina",					{  0,  0,  1,  1 } },
	{ "Quercus cerris",						{  0,  2,  0,  0 } },
	{ "Vachellia gerrardii",				{  0,  2,  0,  0 } },
	{ "Washingtonia filifera",				{  1,  0,  1,  0 } },
	{ "Ailanthus altissima",				{  1,  0,  0,  0 } },
	{ "Bougainvillea spectabilis",			{  0,  0,  1,  0 } },
	{ "Brachychiton populneus",				{  0,  0,  1,  0 } },
	{ "Callistemon citrinus",				{  0,  0,  1,  0 } },
	{ "Calodendrum capense",				{  1,  0,  0,  0 } },
	{ "Ceiba speciosa",						{  1,  0,  0,  0 } },
	{ "Chamaecyparis obtusa",				{  0,  0,  1,  0 } },
	{ "Combretum apiculatum",				{  0,  0,  0,  1 } },
	{ "Combretum hereroense",				{  0,  0,  0,  1 } },
	{ "Cussonia paniculata",				{  0,  0,  0,  1 } },
	{ "Erythrina caffra",					{  1,  0,  0,  0 } },
	{ "Ginkgo biloba",						{  0,  0,  1,  0 } },
	{ "Hibiscus rosa-sinensis",				{  0,  0,  1,  0 } },
	{ "Magnolia denudata",					{  0,  0,  1,  0 } },
	{ "Magnolia figo",						{  0,  0,  1,  0 } },
	{ "Magnolia grandiflora",				{  0,  0,  1,  0 } },
	{ "Magnolia x soulangeana",				{  0,  0,  1,  0 } },
	{ "Melaleuca bracteata",				{  1,  0,  0,  0 } },
	{ "Morus nigra",						{  0,  1,  0,  0 } },
	{ "Nerium oleander",					{  0,  0,  1,  0 } },
	{ "Olea europaea",						{  0,  1,  0,  0 } },
	{ "Persea americana",					{  1,  0,  0,  0 } },
	{ "Pinus engelmannii",					{  0,  1,  0,  0 } },
	{ "Prunus cerasifera",					{  0,  0,  1,  0 } },
	{ "Prunus persica",						{  0,  0,  1,  0 } },
	{ "Prunus serrulata",					{  0,  0,  1,  0 } },
	{ "Quercus ilex",						{  0,  1,  0,  0 } },
	{ "Schinus terebinthifolia",			{  1,  0,  0,  0 } },
	{ "Searsia pendulina",					{  0,  0,  1,  0 } },
	{ "Styphnolobium japonicum",			{  0,  1,  0,  0 } },
	{ "Vachellia erioloba",					{  0,  0,  0,  1 } },
	{ "Zelkova carpinifolia",				{  0,  1,  0,  0 } },
};


//The widest first, and each after the one it's within.
static const SPlantPlace gasPlantPlaces[] =
{
	{ "Southern Africa",	PPK_Region,		-1,	NULL,	0,	NULL },
	{ "South Africa",		PPK_Country,	0,	NULL,	0,	NULL },
	{ "Gauteng",			PPK_Province,	1,	NULL,	0,	NULL },
	{ "Johannesburg",		PPK_City,		2,	gasJohannesburgPlants,	(int32)(sizeof(gasJohannesburgPlants) / sizeof(SPlacePlant)),
		"J. Freimond, Quantifying and Mapping Urban Ecosystem Services in Johannesburg, South Africa, University of the Witwatersrand, 2024, appendix F" },
};


int32 NumPlantPlaces(void) { return (int32)(sizeof(gasPlantPlaces) / sizeof(SPlantPlace)); }
const SPlantPlace* GetPlantPlace(int32 iPlace) { return ((iPlace >= 0) && (iPlace < NumPlantPlaces())) ? &gasPlantPlaces[iPlace] : NULL; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 FindPlantPlace(const char* szName)
{
	size	uiPlace;

	uiPlace = FindStringInTable(szName, &gasPlantPlaces[0].szName, sizeof(SPlantPlace), (size)NumPlantPlaces());
	return (uiPlace == ARRAY_ELEMENT_NOT_FOUND) ? -1 : (int32)uiPlace;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsPlaceWithin(int32 iPlace, int32 iWider)
{
	while ((iPlace != iWider) && (GetPlantPlace(iPlace) != NULL))
	{
		iPlace = GetPlantPlace(iPlace)->iWithin;
	}
	return GetPlantPlace(iPlace) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CanChoosePlace(int32 iPlace)
{
	int32	i;

	if ((GetPlantPlace(iPlace) == NULL) || (GetPlantPlace(iPlace)->eKind < PPK_Province))
	{
		return false;
	}
	for (i = 0; i < NumPlantPlaces(); i++)
	{
		if ((gasPlantPlaces[i].iNumPlants > 0) && IsPlaceWithin(i, iPlace))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CountPlaceSpecies(int32 iPlace, EPlantGround eGround, const char* szLatin)
{
	const SPlantPlace*	psPlace;
	int32				iCounted;
	int32				i;
	int32				j;

	iCounted = 0;
	for (i = 0; i < NumPlantPlaces(); i++)
	{
		psPlace = &gasPlantPlaces[i];
		for (j = 0; (j < psPlace->iNumPlants) && IsPlaceWithin(i, iPlace); j++)
		{
			if ((szLatin == NULL) || (StringCompare(psPlace->pasPlants[j].szLatin, szLatin) == 0))
			{
				iCounted += psPlace->pasPlants[j].aiCounted[eGround];
			}
		}
	}
	return iCounted;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CountPlaceTrees(int32 iPlace, EPlantGround eGround) { return CountPlaceSpecies(iPlace, eGround, NULL); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetPlaceTrees(int32 iPlace, EPlantGround eGround, SPlaceTree* pasTrees, int32 iMost)
{
	int32	iNumTrees;
	int32	iCounted;
	int32	i;

	iNumTrees = 0;
	for (i = 0; (i < NumTreeSpecies()) && (iNumTrees < iMost); i++)
	{
		iCounted = CountPlaceSpecies(iPlace, eGround, GetTreeSpecies(i)->szLatin);
		if (iCounted > 0)
		{
			pasTrees[iNumTrees].iSpecies = i;
			pasTrees[iNumTrees].iCounted = iCounted;
			iNumTrees++;
		}
	}
	return iNumTrees;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 PickPlaceTree(const SPlaceTree* pasTrees, int32 iNumTrees, uint32 uiChance)
{
	uint32	uiCounted;
	int32	i;

	uiCounted = 0;
	for (i = 0; i < iNumTrees; i++)
	{
		uiCounted += (uint32)pasTrees[i].iCounted;
	}
	if (uiCounted == 0)
	{
		return -1;
	}

	uiChance %= uiCounted;
	for (i = 0; uiChance >= (uint32)pasTrees[i].iCounted; i++)
	{
		uiChance -= (uint32)pasTrees[i].iCounted;
	}
	return pasTrees[i].iSpecies;
}

