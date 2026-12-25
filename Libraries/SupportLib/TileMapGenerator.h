#ifndef __TILE_MAP_GENERATOR_H__
#define __TILE_MAP_GENERATOR_H__
#include "BaseLib/StdRandom.h"
#include "BaseLib/ArrayChars.h"
#include "TileCelBrush.h"
#include "TileMapPattern.h"
#include "TileCelType.h"
#include "TileCelColourSource.h"
#include "TileCelCharSource.h"
#include "TileGridSource.h"
#include "TileGridImageSource.h"
#include "TileGridStringSource.h"
#include "TileCelGenerator.h"
#include "TileMap.h"


class CRandom;
class CImageAccessor;
class CTileMapGenerator : public CObject
{
CONSTRUCTABLE(CTileMapGenerator);
DESTRUCTABLE(CTileMapGenerator);
protected:
	CArrayTileMapPattern		macTileMapPatterns;
	CArray<CTileCelBrush>		maTileCelBrushes;
	CArrayChars					maszPatternNames;
	CArrayChars					maszSourceNames;
	CArrayTileCelType			macTileCelTypes;
	CArray<CTileGridSource>		maTileGridSources;
	CLinkedListBlock			mllcTileSources;
	CArray<CTileCelGenerator>	maTileCelGenerators;
	Ptr<CTileMap>				mpMap;
	SSizeVec2					msCelSize;
	CTileCelSource*				mpcEdgeSource;

	CRandom						mcRandom;
	CRandom*					mpcRandom;

public:
	void					Init(ELifetime eMapLifetime);
	void					Init(ELifetime eMapLifetime, CRandom* pcRandom);  //eMapLifetime: the map it generates.
	void					Free(void) override;
	void					Class(void) override;

	bool					AddTileGenerator(char* szTileGridSource, int iMapLayer, int iCelType, CTileCelSource* pcSource);

	bool					AddPattern(char* szTileGridSource, int iCelType, char* szPatternName, char* szPatternChars);
	CTileMapPattern*		GetPattern(int iCelType, char* szPatternName);

	bool					AddTileGridSource(char* szSourceName, Ptr<CImage> pSourceImage);
	bool					AddTileGridSource(char* szSourceName, CArrayChars* pszSourceString);
	Ptr<CTileGridSource>	GetSource(char* szSourceName);
	void					SetEdgeSource(CTileCelSource* pcSource);

	bool					AddTileBrush(Ptr<CArrayImageCel> pCels, size iCelIndex, int iCelType, char* szPatternName, size iWeight = 1, int iOffsetX = 0, int iOffsetY = 0);

	bool					AddCelType(char cPatternChar, int iCelType);
	bool					AddCelType(char cPatternChar, int iCelType1, int iCelType2);
	bool					AddNegativeCelType(char cPatternChar, int iCelType);
	bool					AddNegativeCelType(char cPatternChar, int iCelType1, int iCelType2);

	CTileCelType*			GetPatternCelType(char cPatternChar);

	CTileCelColourSource*	AddColourSource(uint8 uiRed, uint8 uiGreen, uint8 uiBlue);
	CTileCelCharSource*		AddCharSource(char c);

	SSizeVec2				GetMapSize(void);
	SSizeVec2				GetCelSize(void) const;

	Ptr<CTileMap>			Generate(void);
	Ptr<CTileMap>			GetMap(void) const;
	Ptr<CTileCelBrush>		GetTileBrush(int iCelType, char* szPatternName);

protected:
	bool					GenerateCels(Ptr<CTileGridSource> pSource);
	bool					GenerateCels(char* szConstantSouceName, size x, size y);

	char*					AddPatternConstantName(char* szPatternName);
	CTileMapPattern*		GetPatternConstantName(int iCelType, char* szPatternConstantName);

	char*					AddSourceConstantName(char* szSourceName);
	char*					AddNewSourceConstantName(char* szSourceName);
	Ptr<CTileGridSource>	GetSourceConstantName(char* szSourceConstantName);

	Ptr<CTileLayer>			GetTileLayer(int iIdentifier);
	Ptr<CTileLayer>			AddTileLayer(CPointer pTileMap, const char* szTileType, int iIdentifier);

	CRandom*				GetRandom(void);

	bool					ValidatePatterns(void);
	Ptr<CTileCelBrush>		CalculateBrush(Ptr<CTileCelGenerator> pGenerator, int x, int y);
	Ptr<CTileCelBrush>		ChooseBrush(int iCelType, char* szPatternConstantName);
	bool					MatchPattern(CTileMapPattern* pcPattern, Ptr<CTileCelGenerator> pGenerator, int x, int y);
	bool					MatchCelType(CTileCelType* pcCelType, char* szSourceConstantName, int x, int y, bool bEdge);
	bool					MatchCelType(char* szSourceConstantName, int iCelType, int x, int y, bool bEdge);
};


#endif // __TILE_MAP_GENERATOR_H__

