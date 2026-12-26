#include "BaseLib/GlobalMemoryAllocator.h"
#include "BaseLib/StringHelper.h"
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

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 600, (char*)NULL);
		pWindow = OTMallocHeldByRoot<CWindow>("Modifier Stack Panel", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CJewelTheme::CreateDarkTheme(pWindow, ReadTrueTypeFont(TEST_MODIFIER_STACK_PANEL_FONT, "Inter 13px", 13.0f, pWindow->GetColourOrder()));
		sLook.Init(&pTheme, &pTheme->GetFont());
		pPanel = OTMalloc<CModifierStackPanel>(pWindow, &sLook);
		pGrid = OTMalloc<CGridContainer>(pWindow);
		pGrid->AddComponent(pPanel, 0, 0, 1, 1, 1, 1);
		pWindow->SetContainer(pGrid);
		pWindow->SetWindowSize(300, 600);
		pWindow->Layout();

		pEditors = OPMallocHeldByRoot<CArray<CMeshEditor>>();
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
		pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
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
		cWindow.pPanel->SetAddable(false);
		AssertFalse(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Quantise")));
		cWindow.pPanel->SetAddable(true);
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
// Stacks that start with Quantise and end with Edge collapse, both the
// program's own: Quantise is the base row, named as the program says, its
// parameters its rollout's; Edge collapse isn't shown and is always shown
// in the stacks.  What's added goes between them and doesn't move past
// either; Show end result off with the base row selected shows Quantise
// and still runs Edge collapse.
//
//////////////////////////////////////////////////////////////////////////
void TestModifierStackPanelFixed(void)
{
	ObjectsInit();
	{
		CTestModifierStackPanelWindow	cWindow;
		Ptr<CMeshEditor>				pEditor;
		Ptr<CMeshModifier>				pQuantise;
		Ptr<CMeshModifier>				pCollapse;
		Ptr<CNumberField>				pField;
		Ptr<CMenuContainer>				pMenu;
		size							i;
		size							uiFaces;
		int32							iQuantiseParameters;

		cWindow.Init(1);
		for (i = 0; i < cWindow.pEditors->NumElements(); i++)
		{
			pEditor = cWindow.Editor(i);
			pEditor->mcModifiers.InsertModifier(0, MakeListedMeshModifier(LT_Persistent, TestModifierStackPanelListed("Quantise"), 1));
			pCollapse = MakeListedMeshModifier(LT_Persistent, TestModifierStackPanelListed("Edge collapse"), 1);
			pCollapse->SetParameterValue(0, 0.5);  //A flat box collapses to its corners.
			pEditor->mcModifiers.InsertModifier(1, pCollapse);
		}
		pEditor = cWindow.Editor(1);
		pQuantise = cWindow.Editor(0)->mcModifiers.GetModifier(0);
		iQuantiseParameters = pQuantise->NumParameters();
		uiFaces = pEditor->mcModifiers.GetSource()->NumFaces();

		AssertString("Mesh", cWindow.pPanel->GetBaseName());
		cWindow.pPanel->SetFixed(1, 1);
		cWindow.pPanel->SetBaseName("Box");
		AssertString("Box", cWindow.pPanel->GetBaseName());
		cWindow.pPanel->SetEditors(&cWindow.pEditors, 1);
		AssertInt(0, cWindow.pPanel->NumModifiers());
		AssertInt(-1, cWindow.pPanel->GetSelected());
		AssertTrue(cWindow.pPanel->GetEnabledBox(0).IsNull());
		AssertFalse(pEditor->mcModifiers.IsAlwaysShown(0));
		AssertTrue(pEditor->mcModifiers.IsAlwaysShown(1));
		AssertTrue((size)pEditor->GetOutput()->NumFaces() < uiFaces);

		//The base row's rollout is Quantise's; it can't be removed or moved.
		AssertTrue(cWindow.pPanel->GetParameterField(0).IsNotNull());
		AssertTrue(cWindow.pPanel->GetParameterField(iQuantiseParameters - 1).IsNotNull());
		AssertTrue(cWindow.pPanel->GetParameterField(iQuantiseParameters).IsNull());
		cWindow.pPanel->SetParameter(2, 1);  //Round positions.
		AssertDouble(1.0, pQuantise->GetParameterValue(2), 6);
		cWindow.pPanel->SetParameter(iQuantiseParameters, 1);  //Nothing.

		//A note over them leaves them as they are.
		AssertString("", cWindow.pPanel->GetBaseNote());
		cWindow.pPanel->SetBaseNote("Quantised,\nfor one.");
		AssertString("Quantised,\nfor one.", cWindow.pPanel->GetBaseNote());
		AssertTrue(cWindow.pPanel->GetParameterField(iQuantiseParameters - 1).IsNotNull());
		AssertTrue(cWindow.pPanel->GetParameterField(iQuantiseParameters).IsNull());
		cWindow.pPanel->SetBaseNote("");
		AssertString("", cWindow.pPanel->GetBaseNote());

		//Where the selected row is in the stack, over the base's, for what a program's menu does with it.
		AssertInt(-1, cWindow.pPanel->GetSelectedIn(0));
		AssertTrue(cWindow.pPanel->AddModifier(0));
		AssertInt(1, cWindow.pPanel->GetSelectedIn(0));
		AssertTrue(cWindow.pPanel->RemoveSelected());
		AssertInt(-1, cWindow.pPanel->GetSelectedIn(0));
		pMenu = cWindow.pPanel->CreateListMenu();
		AssertTrue(pMenu.IsNotNull());
		AssertTrue(pMenu->AddItem("Collapse").IsNotNull());

		AssertFalse(cWindow.pPanel->RemoveSelected());
		AssertFalse(cWindow.pPanel->MoveSelected(true));

		//Added between them, the base row's selected or the top one is.
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Smooth faces")));
		AssertInt(1, cWindow.pPanel->NumModifiers());
		AssertInt(3, pEditor->mcModifiers.NumModifiers());
		AssertTrue(&pEditor->mcModifiers.GetModifier(1) == &cWindow.pPanel->GetModifier(0));
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Flat faces")));
		AssertInt(4, pEditor->mcModifiers.NumModifiers());
		AssertTrue(&pEditor->mcModifiers.GetModifier(2) == &cWindow.pPanel->GetModifier(1));
		AssertString("CMeshEdgeCollapse", pEditor->mcModifiers.GetModifier(3)->ClassName());
		AssertTrue(pEditor->mcModifiers.IsAlwaysShown(3));
		AssertFalse(cWindow.pPanel->MoveSelected(true));
		AssertTrue(cWindow.pPanel->MoveSelected(false));
		AssertFalse(cWindow.pPanel->MoveSelected(false));
		AssertString("CMeshQuantise", pEditor->mcModifiers.GetModifier(0)->ClassName());
		AssertTrue(&pEditor->mcModifiers.GetModifier(1) == &cWindow.pPanel->GetModifier(0));

		//Show end result off: up to the selected row, and Edge collapse.
		cWindow.pPanel->Select(-1);
		cWindow.pPanel->SetShowEndResult(false);
		AssertInt(1, pEditor->mcModifiers.GetShown());
		AssertTrue((size)pEditor->GetOutput()->NumFaces() < uiFaces);
		pEditor->mcModifiers.SetEnabled(3, false);
		AssertSize(uiFaces, pEditor->GetOutput()->NumFaces());
		pEditor->mcModifiers.SetEnabled(3, true);
		cWindow.pPanel->Select(1);
		AssertInt(3, pEditor->mcModifiers.GetShown());

		//Distances shown as shares of a new size; the modifier's own kept.
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Edge collapse")));
		AssertDouble(0.01, cWindow.pPanel->GetModifier(2)->GetParameterValue(0), 6);
		cWindow.pPanel->SetSize(0.5);
		pField = cWindow.pPanel->GetParameterField(0);
		AssertDouble(2.0, pField->GetValue(), 6);
		AssertDouble(0.01, cWindow.pPanel->GetModifier(2)->GetParameterValue(0), 6);
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Edge collapse")));
		AssertDouble(0.005, cWindow.pPanel->GetModifier(3)->GetParameterValue(0), 6);
		AssertTrue(cWindow.pPanel->RemoveSelected());
		AssertTrue(cWindow.pPanel->RemoveSelected());

		//Removing the last of the panel's selects the base row.
		AssertTrue(cWindow.pPanel->RemoveSelected());
		AssertTrue(cWindow.pPanel->RemoveSelected());
		AssertInt(-1, cWindow.pPanel->GetSelected());
		AssertInt(2, pEditor->mcModifiers.NumModifiers());

		//Counts off: the outputs aren't asked for.
		cWindow.pWindow->RunPosted();
		cWindow.pPanel->SetCountsShown(false);
		pEditor->mcModifiers.Touch();
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Smooth faces")));
		AssertSize(0, cWindow.pWindow->NumPosted());
		cWindow.pPanel->SetCountsShown(true);
		cWindow.pPanel->SetShowEndResult(true);
		AssertSize(1, cWindow.pWindow->NumPosted());
		cWindow.pWindow->RunPosted();
		AssertTrue(StringStartsWith(cWindow.pPanel->GetCounts(), "Faces: "));

		pEditor = NULL;
		pQuantise = NULL;
		pCollapse = NULL;
		pField = NULL;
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

		pNone = OPMallocHeldByRoot<CArray<CMeshEditor>>();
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
// The program changes the stacks itself, as an undo: the rows follow,
// the selected row kept while there are as many and the top one
// selected if not, "Show end result" off still showing up to it, and no
// changed event.
//
//////////////////////////////////////////////////////////////////////////
void TestModifierStackPanelStacksChanged(void)
{
	ObjectsInit();
	{
		CTestModifierStackPanelWindow	cWindow;
		Ptr<CMeshModifier>				pQuantise;
		Ptr<CMeshEditor>				pEditor;
		size							i;
		int32							iChanges;

		cWindow.Init(1);
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Flat faces")));
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Smooth faces")));
		cWindow.pPanel->Select(0);
		cWindow.pPanel->SetShowEndResult(false);
		AssertInt(1, cWindow.Editor(0)->mcModifiers.GetShown());
		iChanges = cWindow.sChanges.iChanges;

		//One taken away under the panel: the top one is selected.
		for (i = 0; i < cWindow.pEditors->NumElements(); i++)
		{
			AssertTrue(cWindow.Editor(i)->mcModifiers.RemoveModifier(1));
		}
		cWindow.pPanel->StacksChanged();
		AssertInt(1, cWindow.pPanel->NumModifiers());
		AssertInt(0, cWindow.pPanel->GetSelected());
		AssertTrue(cWindow.StacksArePanels());
		AssertInt(iChanges, cWindow.sChanges.iChanges);

		//One put below it: the top one, and shown up to it.
		pQuantise = MakeListedMeshModifier(LT_Persistent, TestModifierStackPanelListed("Quantise"), 1);
		for (i = 0; i < cWindow.pEditors->NumElements(); i++)
		{
			pEditor = cWindow.Editor(i);
			AssertTrue(pEditor->mcModifiers.InsertModifier(0, pQuantise));
			pEditor->mcModifiers.SetShown(MESH_MODIFIER_STACK_ALL);
		}
		cWindow.pPanel->StacksChanged();
		AssertInt(2, cWindow.pPanel->NumModifiers());
		AssertInt(1, cWindow.pPanel->GetSelected());
		AssertTrue(&cWindow.pPanel->GetModifier(0) == &pQuantise);
		AssertTrue(cWindow.StacksArePanels());
		AssertInt(2, cWindow.Editor(1)->mcModifiers.GetShown());

		//As many, one swapped for another: the same row, its rollout the new one's.
		cWindow.pPanel->Select(0);
		for (i = 0; i < cWindow.pEditors->NumElements(); i++)
		{
			pEditor = cWindow.Editor(i);
			AssertTrue(pEditor->mcModifiers.RemoveModifier(0));
			AssertTrue(pEditor->mcModifiers.InsertModifier(0, pQuantise));
		}
		cWindow.pPanel->StacksChanged();
		AssertInt(0, cWindow.pPanel->GetSelected());
		AssertTrue(cWindow.pPanel->GetParameterField(0).IsNotNull());  //Quantise's rollout.
		AssertInt(1, cWindow.Editor(1)->mcModifiers.GetShown());
		iChanges = cWindow.sChanges.iChanges;

		//All taken away: the base row is selected.
		for (i = 0; i < cWindow.pEditors->NumElements(); i++)
		{
			cWindow.Editor(i)->mcModifiers.ReInit();
		}
		cWindow.pPanel->Select(1);
		cWindow.pPanel->StacksChanged();
		AssertInt(0, cWindow.pPanel->NumModifiers());
		AssertInt(-1, cWindow.pPanel->GetSelected());
		AssertInt(0, cWindow.Editor(0)->mcModifiers.GetShown());
		AssertInt(iChanges + 1, cWindow.sChanges.iChanges);  //Select's own.

		pQuantise = NULL;
		pEditor = NULL;
		cWindow.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


static const SMeshModifierParameter gasTestSeededParameters[] =
{
	{ "Amount",	MMPK_Float,	MMPU_None,	0.0,	1.0,	0.5,	NULL,	0,	true },
	{ "Seed",	MMPK_Whole,	MMPU_Seed,	2.0,	7.0,	5.0,	NULL,	0 },
};


//A modifier with a seed, which does nothing.  Its amount is advanced.
class CTestSeededModifier : public CMeshModifier
{
CONSTRUCTABLE(CTestSeededModifier);
DESTRUCTABLE(CTestSeededModifier);
public:
	float64	mafValues[2];

	void		Init(void)
	{
		PreInit();
		CMeshModifier::Init();
		SetParameterDefaults(1.0);
		PostInit();
	}
	void		Class(void) override
	{
		CMeshModifier::Class();
		U_Float64Array(mafValues, 2);
	}
	Ptr<CMesh>	Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override { return pMesh; }

protected:
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override
	{
		*piNumParameters = 2;
		return gasTestSeededParameters;
	}
	float64		ReadParameter(int32 iIndex) override { return mafValues[iIndex]; }
	void		WriteParameter(int32 iIndex, float64 fValue) override { mafValues[iIndex] = fValue; }
};


//////////////////////////////////////////////////////////////////////////
//
// A base that is a primitive: its lengths are shown as they are, whatever
// the size, and dragged with no greatest value.  The rows in a form of
// their own, with no stack, show what's set elsewhere, and a seed's
// button takes another.
//
//////////////////////////////////////////////////////////////////////////
void TestModifierStackPanelLengths(void)
{
	ObjectsInit();
	{
		CTestModifierStackPanelWindow	cWindow;
		CArray<CMeshEditor>				apEditors;
		Ptr<CMeshEditor>				pEditor;
		Ptr<CNumberField>				pField;
		Ptr<CMeshModifier>				pBox;
		Ptr<CForm>						pForm;
		Ptr<CModifierParameterRows>		pRows;
		Ptr<CTestSeededModifier>		pSeeded;
		SFloat32Vec3					sX;
		SFloat32Vec3					sY;
		SFloat32Vec3					sZ;
		SFloat32Vec3					sStart;

		cWindow.Init(4);
		sX.Init(200, 0, 0);
		sY.Init(0, 2, 0);
		sZ.Init(0, 0, 2);
		sStart.Init(0, 0, 0);
		pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
		pBox = pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 1, 1, 1);
		apEditors.Init();
		apEditors.Add(pEditor);
		cWindow.pPanel->SetFixed(1, 0);
		cWindow.pPanel->SetEditors(&apEditors, 4);
		AssertInt(0, cWindow.pPanel->NumModifiers());
		pField = cWindow.pPanel->GetParameterField(1);
		AssertDouble(200, pField->GetValue(), 6);
		AssertTrue(cWindow.pPanel->GetParameterField(5).IsNotNull());
		AssertTrue(cWindow.pPanel->GetParameterField(6).IsNull());
		cWindow.sChanges.iChanges = 0;
		pField->ActivateComponent(0, 5);
		pField->ContDragSelect(10, 5);
		pField->StopDragSelect(10, 5);
		AssertDouble(220, pBox->GetParameterValue(1), 6);
		AssertInt(1, cWindow.sChanges.iChanges);
		cWindow.pPanel->SetSize(110);  //As its page would now: the field is still the one there was.
		AssertPointer(&pField, &cWindow.pPanel->GetParameterField(1));

		pForm = OTMallocHeldByRoot<CForm>(cWindow.pWindow, &cWindow.sLook);
		pRows = OTMallocHeldByRoot<CModifierParameterRows>(pForm, &cWindow.pTheme);
		pRows->Add(pBox);
		AssertSize(6, pRows->NumFields());
		pField = pRows->GetField(1);
		AssertDouble(220, pField->GetValue(), 6);
		pBox->SetParameterValue(1, 50);
		pRows->ShowValues();
		AssertDouble(50, pField->GetValue(), 6);
		AssertTrue(pRows->GetChanged().IsNull());
		pField->ActivateComponent(0, 5);
		pField->ContDragSelect(10, 5);
		pField->StopDragSelect(10, 5);
		AssertDouble(55, pBox->GetParameterValue(1), 6);
		AssertPointer(&pBox, &pRows->GetChanged());

		//A row for one of them sets that one.
		pForm->RemoveAllRows();
		pRows->Forget();
		pRows->AddParameter(pBox, 2);
		AssertSize(1, pRows->NumFields());
		pField = pRows->GetField(0);
		AssertDouble(pBox->GetParameterValue(2), pField->GetValue(), 6);
		pBox->SetParameterValue(2, 100);
		pRows->ShowValues();
		pField->ActivateComponent(0, 5);
		pField->ContDragSelect(10, 5);
		pField->StopDragSelect(10, 5);
		AssertDouble(110, pBox->GetParameterValue(2), 6);
		AssertDouble(55, pBox->GetParameterValue(1), 6);
		AssertTrue(pRows->GetSeedButton(0).IsNull());

		//A seed's button takes the next, and its least after its greatest.
		pForm->RemoveAllRows();
		pRows->Forget();
		pSeeded = OPMalloc<CTestSeededModifier>();
		pRows->Add(pSeeded);
		AssertSize(2, pRows->NumFields());
		AssertTrue(pRows->GetSeedButton(0).IsNull());
		pField = pRows->GetField(1);
		AssertDouble(5, pField->GetValue(), 6);
		pRows->GetSeedButton(1)->Click();
		AssertDouble(6, pField->GetValue(), 6);
		AssertDouble(6, pSeeded->GetParameterValue(1), 6);
		AssertPointer(&pSeeded, &pRows->GetChanged());
		AssertInt(1, pRows->GetChangedParameter());
		pSeeded->SetParameterValue(1, 7);
		pRows->ShowValues();
		pRows->GetSeedButton(1)->Click();
		AssertDouble(2, pField->GetValue(), 6);
		AssertDouble(2, pSeeded->GetParameterValue(1), 6);

		//The advanced one is under the seed, in a section that's closed until it's clicked, and then stays open when the rows are made again.
		AssertInt(1, pRows->GetAdvancedRow());
		AssertInt(3, pForm->NumRows());
		AssertFalse(pForm->IsSectionOpen(1));
		AssertTrue(pRows->GetField(0)->GetParent().IsNull());
		AssertTrue(pField->GetParent().IsNotNull());
		pForm->GetSectionButton(1)->Click();
		AssertTrue(pRows->GetField(0)->GetParent().IsNotNull());
		pForm->RemoveAllRows();
		pRows->Forget();
		AssertInt(-1, pRows->GetAdvancedRow());
		pRows->Add(pBox);
		AssertInt(-1, pRows->GetAdvancedRow());
		pForm->RemoveAllRows();
		pRows->Forget();
		pRows->Add(pSeeded);
		AssertTrue(pForm->IsSectionOpen(1));
		pField = pRows->GetField(0);
		AssertDouble(0.5, pField->GetValue(), 6);
		AssertTrue(pField->GetParent().IsNotNull());
		pSeeded = NULL;

		pField = NULL;
		ORoot()->Remove(pRows);
		ORoot()->Remove(pForm);
		pRows = NULL;
		pForm = NULL;
		pBox = NULL;
		pEditor = NULL;
		apEditors.Kill();
		cWindow.Kill();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The names of an editor's stack's modifiers, the first at the bottom.
//
//////////////////////////////////////////////////////////////////////////
static void TestModifierStackPanelStack(const char* szExpected, Ptr<CMeshEditor> pEditor)
{
	CChars	szNames;
	int		i;

	szNames.Init();
	for (i = 0; i < pEditor->mcModifiers.NumModifiers(); i++)
	{
		if (i != 0)
		{
			szNames.Append(",");
		}
		szNames.Append(GetMeshModifierName(&pEditor->mcModifiers.GetModifier(i)));
	}
	AssertString(szExpected, szNames.Text());
	szNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestModifierStackPanelGive(Ptr<CMeshEditor> pEditor, const char* szName)
{
	pEditor->mcModifiers.AddModifier(MakeListedMeshModifier(LT_Persistent, TestModifierStackPanelListed(szName), 1));
}


//////////////////////////////////////////////////////////////////////////
//
// Editors whose stacks differ, each with modifiers of its own: the rows
// are what they all have, and a change to one is made in each stack.
//
//////////////////////////////////////////////////////////////////////////
void TestModifierStackPanelInCommon(void)
{
	ObjectsInit();
	{
		CTestModifierStackPanelWindow	cWindow;
		CChars							szNames;
		Ptr<CMeshEditor>				pFirst;
		Ptr<CMeshEditor>				pSecond;
		float64							fOther;

		szNames.Init();
		cWindow.Init(1);
		pFirst = cWindow.Editor(0);
		pSecond = cWindow.Editor(1);
		TestModifierStackPanelGive(pFirst, "Flat faces");
		TestModifierStackPanelGive(pFirst, "Quantise");
		TestModifierStackPanelGive(pFirst, "Edge collapse");
		TestModifierStackPanelGive(pSecond, "Quantise");
		TestModifierStackPanelGive(pSecond, "Smooth faces");
		TestModifierStackPanelGive(pSecond, "Edge collapse");
		pSecond->mcModifiers.GetModifier(2)->SetParameterValue(0, 0.25);
		cWindow.pPanel->SetInstanced(false);
		cWindow.pPanel->SetEditors(&cWindow.pEditors, 1);
		cWindow.Names(&szNames);
		AssertString("Quantise,Edge collapse", szNames.Text());
		AssertInt(1, cWindow.pPanel->GetSelected());
		AssertTrue(&cWindow.pPanel->GetModifier(1) == &pFirst->mcModifiers.GetModifier(2));

		//A parameter changed is that one's in both, whatever it was, and no other's.
		fOther = pSecond->mcModifiers.GetModifier(2)->GetParameterValue(1);
		pFirst->mcModifiers.GetModifier(2)->SetParameterValue(1, fOther + 1.0);
		cWindow.pPanel->SetParameter(0, 0.125);
		AssertDouble(0.125, pFirst->mcModifiers.GetModifier(2)->GetParameterValue(0), 4);
		AssertDouble(0.125, pSecond->mcModifiers.GetModifier(2)->GetParameterValue(0), 4);
		AssertDouble(fOther, pSecond->mcModifiers.GetModifier(2)->GetParameterValue(1), 4);

		//Off and on in both, and shown up to where each has it.
		cWindow.pPanel->SetModifierEnabled(0, false);
		AssertFalse(pFirst->mcModifiers.IsEnabled(1));
		AssertFalse(pSecond->mcModifiers.IsEnabled(0));
		AssertTrue(pFirst->mcModifiers.IsEnabled(0));
		cWindow.pPanel->SetModifierEnabled(0, true);
		cWindow.pPanel->Select(0);
		cWindow.pPanel->SetShowEndResult(false);
		AssertInt(2, pFirst->mcModifiers.GetShown());
		AssertInt(1, pSecond->mcModifiers.GetShown());
		cWindow.pPanel->SetShowEndResult(true);

		//Added above the one selected in each, an object of each stack's own.
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Flat faces")));
		TestModifierStackPanelStack("Flat faces,Quantise,Flat faces,Edge collapse", pFirst);
		TestModifierStackPanelStack("Quantise,Flat faces,Smooth faces,Edge collapse", pSecond);
		AssertFalse(&pFirst->mcModifiers.GetModifier(2) == &pSecond->mcModifiers.GetModifier(1));

		//Moved past the row above, over what only the second has, and removed from both.
		AssertTrue(cWindow.pPanel->MoveSelected(true));
		TestModifierStackPanelStack("Flat faces,Quantise,Edge collapse,Flat faces", pFirst);
		TestModifierStackPanelStack("Quantise,Smooth faces,Edge collapse,Flat faces", pSecond);
		AssertTrue(cWindow.pPanel->RemoveSelected());
		TestModifierStackPanelStack("Flat faces,Quantise,Edge collapse", pFirst);
		TestModifierStackPanelStack("Quantise,Smooth faces,Edge collapse", pSecond);

		//With nothing in common there's the base row alone, and one added goes on top of each.
		pFirst->mcModifiers.ReInit();
		TestModifierStackPanelGive(pFirst, "Flat faces");
		cWindow.pPanel->SetEditors(&cWindow.pEditors, 1);
		AssertInt(0, cWindow.pPanel->NumModifiers());
		AssertInt(-1, cWindow.pPanel->GetSelected());
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Quantise")));
		TestModifierStackPanelStack("Flat faces,Quantise", pFirst);
		TestModifierStackPanelStack("Quantise,Smooth faces,Edge collapse,Quantise", pSecond);

		//The one of a class nearest the top is the one they share.
		cWindow.pPanel->SetEditors(&cWindow.pEditors, 1);
		AssertInt(1, cWindow.pPanel->NumModifiers());
		AssertTrue(cWindow.pPanel->RemoveSelected());
		TestModifierStackPanelStack("Quantise,Smooth faces,Edge collapse", pSecond);

		pFirst = NULL;
		pSecond = NULL;
		szNames.Kill();
		cWindow.Kill();
	}
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The base rows of several: their parameters are set together if they're
// of the same classes, and there are none to set if not.
//
//////////////////////////////////////////////////////////////////////////
void TestModifierStackPanelInCommonBases(void)
{
	ObjectsInit();
	{
		CTestModifierStackPanelWindow	cWindow;
		Ptr<CMeshEditor>				pFirst;
		Ptr<CMeshEditor>				pSecond;

		cWindow.Init(1);
		pFirst = cWindow.Editor(0);
		pSecond = cWindow.Editor(1);
		TestModifierStackPanelGive(pFirst, "Edge collapse");
		TestModifierStackPanelGive(pSecond, "Edge collapse");
		cWindow.pPanel->SetFixed(1, 0);
		cWindow.pPanel->SetInstanced(false);
		cWindow.pPanel->SetEditors(&cWindow.pEditors, 1);
		AssertInt(0, cWindow.pPanel->NumModifiers());
		AssertTrue(cWindow.pPanel->GetParameterField(0).IsNotNull());
		cWindow.pPanel->SetParameter(0, 0.125);
		AssertDouble(0.125, pFirst->mcModifiers.GetModifier(0)->GetParameterValue(0), 4);
		AssertDouble(0.125, pSecond->mcModifiers.GetModifier(0)->GetParameterValue(0), 4);

		pSecond->mcModifiers.ReInit();
		TestModifierStackPanelGive(pSecond, "Quantise");
		cWindow.pPanel->StacksChanged();
		AssertTrue(cWindow.pPanel->GetParameterField(0).IsNull());
		cWindow.pPanel->SetParameter(0, 0.5);
		AssertDouble(0.125, pFirst->mcModifiers.GetModifier(0)->GetParameterValue(0), 4);

		//A modifier can still be added to them both, over their bases.
		AssertTrue(cWindow.pPanel->AddModifier(TestModifierStackPanelListed("Flat faces")));
		TestModifierStackPanelStack("Edge collapse,Flat faces", pFirst);
		TestModifierStackPanelStack("Quantise,Flat faces", pSecond);

		pFirst = NULL;
		pSecond = NULL;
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
	TestModifierStackPanelFixed();
	TestModifierStackPanelStacksChanged();
	TestModifierStackPanelLengths();
	TestModifierStackPanelInCommon();
	TestModifierStackPanelInCommonBases();

	TestStatistics();
}
