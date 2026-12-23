#include "BaseLib/Chars.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "RasterLib/RasterMesh.h"
#include "RasterLib/RasterTexture.h"
#include "RasterRenderLib/RasterFrame.h"
#include "RasterRenderLib/RasterRenderMesh.h"
#include "RasterRenderLib/RasterRenderer.h"
#include "RenderLib/CookedMesh.h"
#include "RenderLib/RenderMesh.h"
#include "RenderLib/RenderLines.h"
#include "RenderLib/RenderScene.h"
#include "RenderLib/Renderer.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertTransient.h"


//////////////////////////////////////////////////////////////////////////
//
// Each class objects.md lists here ("The tools that are transient") is
// transient (its Class() calls Transient()), and an OP allocation of one
// is the logged error: RenderLib's renderers and the raster renderer's.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientTools(void)
{
	CChars	szWrong;

	BeginTests();
	DataIOInit();
	ObjectsInit();

	szWrong.Init();
	CheckTransientClass<CRenderer>("CRenderer", &szWrong);
	CheckTransientClass<CRenderMesh>("CRenderMesh", &szWrong);
	CheckTransientClass<CRenderScene>("CRenderScene", &szWrong);
	CheckTransientClass<CRenderSceneMesh>("CRenderSceneMesh", &szWrong);
	CheckTransientClass<CRenderLines>("CRenderLines", &szWrong);
	CheckTransientClass<CCookedMesh>("CCookedMesh", &szWrong);
	CheckTransientClass<CRasterMesh>("CRasterMesh", &szWrong);
	CheckTransientClass<CRasterTexture>("CRasterTexture", &szWrong);
	CheckTransientClass<CRasterFrame>("CRasterFrame", &szWrong);
	CheckTransientClass<CRasterRenderer>("CRasterRenderer", &szWrong);
	CheckTransientClass<CRasterRenderMesh>("CRasterRenderMesh", &szWrong);
	AssertString("", szWrong.Text());
	szWrong.Kill();

	ObjectsKill();
	DataIOKill();
	TestStatistics();
}
