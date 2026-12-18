#include "BaseLib/GlobalMemoryAllocator.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshBoxEditor.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshModifierList.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/NumberField.h"
#include "WindowLib/Window.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "SceneViewLib/ModifierStackPanel.h"
#include "TestLib/Assert.h"


#define TEST_MODIFIER_STACK_PANEL_FONT	".." _FS_ ".." _FS_ "TestWindowLib" _FS_ "TestWindowLib" _FS_ "Input" _FS_ "TrueTypeFont" _FS_ "InterVariable.ttf"


//Counts the panel's change events.
struct STestModifierStackPanelChanges
{
	int32	iChanges;

	void Changed(CModifierStackPanel* pcPanel)
	{
		iChanges++;
	}
};


//A window holding a panel, in the dark Jewel theme, and two editors of boxes for it to act on.
class CTestModifierStackPanelWindow
{
public:
	Ptr<CWinRefWindowFactory>		pNativeFactory;
	Ptr<CWindow>					pWindow;
	Ptr<CWindowTheme>				pTheme;
	SDialogLook						sLook;
	Ptr<CModifierStackPanel>		pPanel;
	Ptr<CArray<CMeshEditor>>		pEditors;
	STestModifierStackPanelChanges	sChanges;

	void Init(float64 fSize)
	{
		Ptr<CGridContainer>	pGrid;
		CPointer			pNull;

		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 600, (char*)NULL);
		pWindow = OMallocHeldByRoot<CWindow>("Modifier Stack Panel", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CJewelTheme::CreateDarkTheme(pWindow, ReadTrueTypeFont(TEST_MODIFIER_STACK_PANEL_FONT, "Inter 13px", 13.0f, pWindow->GetColourOrder()));
		sLook.Init(&pTheme, &pTheme->GetFont());
		pPanel = OMalloc<CModifierStackPanel>(pWindow, &sLook);
		pGrid = OMalloc<CGridContainer>(pWindow);
		pGrid->AddComponent(pPanel, 0, 0, 1, 1, 1, 1);
		pWindow->SetContainer(pGrid);
		pWindow->SetWindowSize(300, 600);
		pWindow->Layout();

		pEditors = OMallocHeldByRoot<CArray<CMeshEditor>>();
		pEditors->Add(Box(1));
		pEditors->Add(Box(2));
		sChanges.iChanges = 0;
		pPanel->GetChangeEvent()->Add(&sChanges, &STestModifierStackPanelChanges::Changed);
		pPanel->SetEditors(&pEditors, fSize);
	}

	void Kill(void)
	{
		pPanel->GetChangeEvent()->Remove(&sChanges);
		pPanel = NULL;
		sLook.Kill();
		pTheme = NULL;
		ORoot()->Remove(pEditors);
		pEditors = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
		pNativeFactory = NULL;
	}

	//An editor of a box, uiSegments a side, with no modifiers.
	Ptr<CMeshEditor> Box(uint16 uiSegments)
	{
		Ptr<CMeshEditor>	pEditor;
		SFloat32Vec3		sX;
		SFloat32Vec3		sY;
		SFloat32Vec3		sZ;
		SFloat32Vec3		sStart;

		sX.Init(2, 0, 0);
		sY.Init(0, 2, 0);
		sZ.Init(0, 0, 2);
		sStart.Init(-1, -1, -1);
		pEditor = OMalloc<CMeshEditor>(OMalloc<CMesh>());
		pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, uiSegments, uiSegments, uiSegments);
		pEditor->Collapse();
		return pEditor;
	}

	Ptr<CMeshEditor> Editor(size uiIndex)
	{
		return pEditors->Get(uiIndex);
	}

	//Whether each editor's stack is the panel's modifiers, in its order.
	bool StacksArePanels(void)
	{
		Ptr<CMeshEditor>	pEditor;
		size				i;
		int32				j;

		for (i = 0; i < pEditors->NumElements(); i++)
		{
			pEditor = pEditors->Get(i);
			if (pEditor->mcModifiers.NumModifiers() != pPanel->NumModifiers())
			{
				return false;
			}
			for (j = 0; j < pPanel->NumModifiers(); j++)
			{
				if (&pEditor->mcModifiers.GetModifier(j) != &pPanel->GetModifier(j))
				{
					return false;
				}
			}
		}
		return true;
	}

	//The panel's modifiers' names, bottom of the stack first, comma separated.
	void Names(CChars* psz)
	{
		int32	i;

		psz->Clear();
		for (i = 0; i < pPanel->NumModifiers(); i++)
		{
			if (i != 0)
			{
				psz->Append(",");
			}
			psz->Append(GetMeshModifierName(&pPanel->GetModifier(i)));
		}
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The index of a modifier in the panel's Modifier list.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestModifierStackPanelListed(const char* szName)
{
	int32	i;

	for (i = 0; i < NumListedMeshModifiers(); i++)
	{
		if (StringCompare(GetListedMeshModifier(i)->szName, szName) == 0)
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A modifier is added above the one selected (at the bottom with the mesh
// selected), the same object in every editor's stack, then selected;
// removing one selects the one under it; moving one swaps it with the
// next in every stack.
//
//////////////////////////////////////////////////////////////////////////
void TestModifierStackPanelAddRemoveMove(void)
{
	ObjectsInit();
	{
		CTestModifierStackPanelWindow	cWindow;
		CChars							szNames;

		szNames.Init();
		cWindow.Init(1);
		AssertInt(0, cWindow.pPanel->NumModifiers());
		AssertInt(-1, cWindow.pPanel->GetSelected());
		AssertTrue(cWindow.pPanel->GetModifier(0).IsNull());

		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Edge collapse")));
		AssertInt(1, cWindow.pPanel->NumModifiers());
		AssertInt(0, cWindow.pPanel->GetSelected());
		AssertTrue(cWindow.StacksArePanels());
		AssertInt(1, cWindow.sChanges.iChanges - 1);  //SetEditors was one.

		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Quantise")));
		AssertInt(1, cWindow.pPanel->GetSelected());
		cWindow.pPanel->Select(-1);
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Smooth faces")));
		AssertInt(0, cWindow.pPanel->GetSelected());
		cWindow.Names(&szNames);
		AssertString("Smooth faces,Edge collapse,Quantise", szNames.Text());
		AssertTrue(cWindow.StacksArePanels());

		AssertFalse(cWindow.pPanel->AddModifier(-1));
		AssertFalse(cWindow.pPanel->AddModifier(NumListedMeshModifiers()));
		AssertInt(3, cWindow.pPanel->NumModifiers());

		//Moved up the list, later in the stacks; not past either end.
		AssertFalse(cWindow.pPanel->MoveSelected(false));
		AssertTrue(cWindow.pPanel->MoveSelected(true));
		AssertInt(1, cWindow.pPanel->GetSelected());
		cWindow.Names(&szNames);
		AssertString("Edge collapse,Smooth faces,Quantise", szNames.Text());
		AssertTrue(cWindow.StacksArePanels());
		AssertTrue(cWindow.pPanel->MoveSelected(true));
		AssertFalse(cWindow.pPanel->MoveSelected(true));
		AssertTrue(cWindow.pPanel->MoveSelected(false));
		cWindow.Names(&szNames);
		AssertString("Edge collapse,Smooth faces,Quantise", szNames.Text());

		//Removing selects the one under it, then the mesh, which can't be removed.
		AssertTrue(cWindow.pPanel->RemoveSelected());
		AssertInt(0, cWindow.pPanel->GetSelected());
		cWindow.Names(&szNames);
		AssertString("Edge collapse,Quantise", szNames.Text());
		AssertTrue(cWindow.StacksArePanels());
		AssertTrue(cWindow.pPanel->RemoveSelected());
		AssertInt(-1, cWindow.pPanel->GetSelected());
		AssertFalse(cWindow.pPanel->RemoveSelected());
		cWindow.Names(&szNames);
		AssertString("Quantise", szNames.Text());
		AssertTrue(cWindow.StacksArePanels());

		szNames.Kill();
		cWindow.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Off is set in every stack, and the outputs pass the modifier over; Show
// end result off makes each output up to the selected modifier, none for
// the mesh.
//
//////////////////////////////////////////////////////////////////////////
void TestModifierStackPanelEnabledShown(void)
{
	ObjectsInit();
	{
		CTestModifierStackPanelWindow	cWindow;
		size							uiFaces;
		size							uiCollapsed;

		cWindow.Init(1);
		uiFaces = cWindow.Editor(1)->GetOutput()->NumFaces();
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Quantise")));
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Edge collapse")));
		cWindow.pPanel->SetParameter(0, 0.5);  //A flat box collapses to its corners.
		uiCollapsed = cWindow.Editor(1)->GetOutput()->NumFaces();
		AssertTrue(uiCollapsed < uiFaces);

		cWindow.pPanel->SetModifierEnabled(1, false);
		AssertFalse(cWindow.pPanel->IsModifierEnabled(1));
		AssertTrue(cWindow.pPanel->IsModifierEnabled(0));
		AssertFalse(cWindow.pPanel->GetEnabledBox(1)->IsTicked());
		AssertFalse(cWindow.Editor(0)->mcModifiers.IsEnabled(1));
		AssertFalse(cWindow.Editor(1)->mcModifiers.IsEnabled(1));
		AssertTrue(cWindow.Editor(1)->mcModifiers.IsEnabled(0));
		AssertSize(uiFaces, cWindow.Editor(1)->GetOutput()->NumFaces());
		cWindow.pPanel->SetModifierEnabled(1, true);
		AssertTrue(cWindow.pPanel->GetEnabledBox(1)->IsTicked());
		AssertTrue(cWindow.Editor(1)->mcModifiers.IsEnabled(1));
		AssertSize(uiCollapsed, cWindow.Editor(1)->GetOutput()->NumFaces());

		cWindow.pPanel->SetShowEndResult(false);
		AssertInt(2, cWindow.Editor(0)->mcModifiers.GetShown());
		cWindow.pPanel->Select(0);
		AssertInt(1, cWindow.Editor(0)->mcModifiers.GetShown());
		AssertInt(1, cWindow.Editor(1)->mcModifiers.GetShown());
		AssertSize(uiFaces, cWindow.Editor(1)->GetOutput()->NumFaces());
		cWindow.pPanel->Select(-1);
		AssertInt(0, cWindow.Editor(1)->mcModifiers.GetShown());
		cWindow.pPanel->SetShowEndResult(true);
		AssertInt(MESH_MODIFIER_STACK_ALL, cWindow.Editor(0)->mcModifiers.GetShown());
		AssertInt(MESH_MODIFIER_STACK_ALL, cWindow.Editor(1)->mcModifiers.GetShown());
		AssertSize(uiCollapsed, cWindow.Editor(1)->GetOutput()->NumFaces());

		cWindow.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each modifier's row has its on/off box, the mesh's none.  A click on a
// box turns its modifier off in every stack and leaves the selection; a
// click beside it selects the row.
//
//////////////////////////////////////////////////////////////////////////
void TestModifierStackPanelRowBoxes(void)
{
	ObjectsInit();
	{
		CTestModifierStackPanelWindow	cWindow;
		Ptr<CCheckBox>					pBox;
		SInt32Vec2						sAt;

		cWindow.Init(1);
		AssertTrue(cWindow.pPanel->GetEnabledBox(0).IsNull());
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Flat faces")));
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Smooth faces")));
		AssertTrue(cWindow.pPanel->GetEnabledBox(0)->IsTicked());
		AssertTrue(cWindow.pPanel->GetEnabledBox(1)->IsTicked());
		AssertTrue(cWindow.pPanel->GetEnabledBox(2).IsNull());
		AssertTrue(cWindow.pPanel->GetEnabledBox(-1).IsNull());
		AssertInt(1, cWindow.pPanel->GetSelected());

		//Flat faces, modifier 0, is the row under Smooth faces; a click a quarter of the way into its box.
		cWindow.pWindow->Layout();
		pBox = cWindow.pPanel->GetEnabledBox(0);
		sAt = pBox->GetPosition();
		sAt.x += pBox->GetActualSize().x / 4;
		sAt.y += pBox->GetActualSize().y / 2;
		AssertTrue(cWindow.pWindow->FindComponentAt(sAt.x, sAt.y) == pBox);
		cWindow.pWindow->PointerMoved(sAt.x, sAt.y);
		cWindow.pWindow->InputCommand(CIC_ActivateComponent, true);
		cWindow.pWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertFalse(pBox->IsTicked());
		AssertFalse(cWindow.pPanel->IsModifierEnabled(0));
		AssertFalse(cWindow.Editor(0)->mcModifiers.IsEnabled(0));
		AssertFalse(cWindow.Editor(1)->mcModifiers.IsEnabled(0));
		AssertTrue(cWindow.Editor(1)->mcModifiers.IsEnabled(1));
		AssertInt(1, cWindow.pPanel->GetSelected());

		//Beside the box, the row is selected.
		sAt.x = pBox->GetPosition().x + pBox->GetActualSize().x + 40;
		cWindow.pWindow->PointerMoved(sAt.x, sAt.y);
		cWindow.pWindow->InputCommand(CIC_ActivateComponent, true);
		cWindow.pWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertInt(0, cWindow.pPanel->GetSelected());
		AssertFalse(cWindow.pPanel->IsModifierEnabled(0));

		//The box's own toggle turns it back on; a list rebuilt keeps it.
		cWindow.pPanel->GetEnabledBox(0)->Toggle();
		AssertTrue(cWindow.pPanel->IsModifierEnabled(0));
		cWindow.pPanel->SetModifierEnabled(1, false);
		AssertTrue(cWindow.pPanel->MoveSelected(true));
		AssertFalse(cWindow.pPanel->GetEnabledBox(0)->IsTicked());
		AssertTrue(cWindow.pPanel->GetEnabledBox(1)->IsTicked());
		AssertFalse(cWindow.pPanel->IsModifierEnabled(0));

		pBox = NULL;
		cWindow.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A distance's default is a share of the size the panel was given, and
// its field shows it as a percentage of that size; a field's change sets
// the shared modifier and touches each stack.  The counts at the foot are
// made once for changes that come together.
//
//////////////////////////////////////////////////////////////////////////
void TestModifierStackPanelParameters(void)
{
	ObjectsInit();
	{
		CTestModifierStackPanelWindow	cWindow;
		Ptr<CMeshModifier>				pModifier;
		Ptr<CNumberField>				pError;
		Ptr<CCheckBox>					pRound;
		Ptr<CComboBox>					pGroups;
		size							uiChanges;

		cWindow.Init(10);
		AssertString("No meshes.", cWindow.pPanel->GetCounts());  //Not yet: posted.
		cWindow.pWindow->RunPosted();
		AssertTrue(StringStartsWith(cWindow.pPanel->GetCounts(), "Faces: 60 -> 60 in "));
		AssertTrue(cWindow.pPanel->GetParameterField(0).IsNull());  //The mesh is selected.

		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Edge collapse")));
		pModifier = cWindow.pPanel->GetModifier(0);
		AssertDouble(0.1, pModifier->GetParameterValue(0), 6);  //A hundredth of 10.
		pError = cWindow.pPanel->GetParameterField(0);
		AssertTrue(pError.IsNotNull());
		AssertDouble(1.0, pError->GetValue(), 6);  //1% of 10.
		AssertTrue(cWindow.pPanel->GetParameterField(pModifier->NumParameters()).IsNull());

		uiChanges = cWindow.Editor(0)->NumModifierChanges();
		pError->SetValue(5.0);
		pError->GetChangeEvent()->Call(&pError);
		AssertDouble(0.5, pModifier->GetParameterValue(0), 6);
		AssertTrue(cWindow.Editor(0)->NumModifierChanges() > uiChanges);
		AssertTrue(cWindow.Editor(1)->NumModifierChanges() > uiChanges);

		cWindow.pWindow->RunPosted();
		AssertSize(0, cWindow.pWindow->NumPosted());
		AssertTrue(StringStartsWith(cWindow.pPanel->GetCounts(), "Faces: 60 -> "));

		//A bool's check box and a choice's combo box.
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Quantise")));
		pRound = cWindow.pPanel->GetParameterField(2);  //Round positions, off by default.
		AssertFalse(pRound->IsTicked());
		pRound->Toggle();
		AssertDouble(1.0, cWindow.pPanel->GetModifier(1)->GetParameterValue(2), 6);

		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Smooth groups")));
		pGroups = cWindow.pPanel->GetParameterField(0);
		AssertSize(3, pGroups->NumItems());
		AssertInt(0, pGroups->GetSelected());
		pGroups->Select(2);
		pGroups->GetSelectionEvent()->Call(&pGroups);
		AssertDouble(2.0, cWindow.pPanel->GetModifier(2)->GetParameterValue(0), 6);

		//Selecting another modifier shows its fields.
		cWindow.pPanel->Select(0);
		pError = cWindow.pPanel->GetParameterField(0);
		AssertDouble(5.0, pError->GetValue(), 6);

		pError = NULL;
		pRound = NULL;
		pGroups = NULL;
		pModifier = NULL;
		cWindow.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Given editors that have modifiers, the panel's are the first editor's,
// the top one selected; given none, it has none and adds none.
//
//////////////////////////////////////////////////////////////////////////
void TestModifierStackPanelSetEditors(void)
{
	ObjectsInit();
	{
		CTestModifierStackPanelWindow	cWindow;
		Ptr<CArray<CMeshEditor>>		pNone;

		cWindow.Init(1);
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Flat faces")));
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Smooth faces")));
		cWindow.pPanel->Select(0);
		cWindow.pPanel->SetEditors(&cWindow.pEditors, 1);
		AssertInt(2, cWindow.pPanel->NumModifiers());
		AssertInt(1, cWindow.pPanel->GetSelected());
		AssertTrue(cWindow.StacksArePanels());

		pNone = OMallocHeldByRoot<CArray<CMeshEditor>>();
		cWindow.pPanel->SetEditors(&pNone, 1);
		AssertInt(0, cWindow.pPanel->NumModifiers());
		AssertInt(-1, cWindow.pPanel->GetSelected());
		cWindow.pWindow->RunPosted();
		AssertString("No meshes.", cWindow.pPanel->GetCounts());
		AssertFalse(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Flat faces")));
		AssertInt(0, cWindow.pPanel->NumModifiers());
		ORoot()->Remove(pNone);
		pNone = NULL;

		cWindow.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestModifierStackPanel(void)
{
	BeginTests();

	TestModifierStackPanelAddRemoveMove();
	TestModifierStackPanelEnabledShown();
	TestModifierStackPanelRowBoxes();
	TestModifierStackPanelParameters();
	TestModifierStackPanelSetEditors();

	TestStatistics();
}
