#include "BaseLib/Chars.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "VulkanLib/VulkanDevice.h"
#include "VulkanLib/VulkanFrame.h"
#include "VulkanLib/VulkanRenderMesh.h"
#include "VulkanLib/VulkanRenderer.h"
#include "VulkanLib/VulkanTexture.h"
#include "VulkanLib/VulkanVirtual.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertTransient.h"


//////////////////////////////////////////////////////////////////////////
//
// Each class objects.md lists here ("The tools that are transient") is
// transient (its Class() calls Transient()), and an OP allocation of one
// is the logged error: VulkanLib's device, frames, textures and renderer.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientTools(void)
{
	CChars	szWrong;

	BeginTests();
	DataIOInit();
	ObjectsInit();

	szWrong.Init();
	CheckTransientClass<CVulkanDevice>("CVulkanDevice", &szWrong);
	CheckTransientClass<CVulkanFrame>("CVulkanFrame", &szWrong);
	CheckTransientClass<CVulkanTexture>("CVulkanTexture", &szWrong);
	CheckTransientClass<CVulkanVirtual>("CVulkanVirtual", &szWrong);
	CheckTransientClass<CVulkanRenderer>("CVulkanRenderer", &szWrong);
	CheckTransientClass<CVulkanRenderMesh>("CVulkanRenderMesh", &szWrong);
	AssertString("", szWrong.Text());
	szWrong.Kill();

	ObjectsKill();
	DataIOKill();
	TestStatistics();
}
