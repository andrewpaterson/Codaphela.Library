#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "StandardLib/Root.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "SceneViewLib/SceneViews.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowInputSource.h"
#include "WindowLib/WindowTick.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TestSceneViewKeyboard.h"


#define TEST_SCENE_VIEWS_WIDTH	400
#define TEST_SCENE_VIEWS_HEIGHT	300
#define TEST_SCENE_VIEWS_FONT	".." _FS_ ".." _FS_ "TestWindowLib" _FS_ "TestWindowLib" _FS_ "Input" _FS_ "TrueTypeFont" _FS_ "InterVariable.ttf"


Ptr<CScene>	TestSceneViewBox(void);


class CTestSceneViewsTick : public CWindowTick
{
CONSTRUCTABLE(CTestSceneViewsTick);
DESTRUCTABLE(CTestSceneViewsTick);
public:
	void Init(void)
	{
		PreInit();
		CWindowTick::Init();
		PostInit();
	}

	void Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override
	{
	}
};


//What a view's last frame took, and when it was done, as a test has them.
class CTestSceneViewsDraw : public CSceneCanvasDraw
{
public:
	static void Set(Ptr<CSceneView> pView, float64 fMilliseconds, int64 iLastDrawn)
	{
		CSceneCanvasDraw*	pcDraw;

		pcDraw = &pView->GetDraw();
		pcDraw->*(&CTestSceneViewsDraw::mfDrawMilliseconds) = fMilliseconds;
		pcDraw->*(&CTestSceneViewsDraw::miLastDrawn) = iLastDrawn;
	}
};


//Counts the active view's changes.
struct STestSceneViewsActivated
{
	int32	iTimes;
	size	uiActive;

	void Activated(CSceneViews* pcViews)
	{
		iTimes++;
		uiActive = pcViews->GetActiveIndex();
	}
};


//A window of four views of the box, drawn by the rasteriser, with a keyboard and a mouse.
struct STestSceneViews
{
	Ptr<CWinRefWindowFactory>	pFactory;
	Ptr<CWindow>				pWindow;
	Ptr<CWindowTheme>			pTheme;
	Ptr<CLabel>					pStatus;
	Ptr<CSceneViews>			pViews;
	Ptr<CWindowInputSource>		pInputSource;
	CTestSceneViewKeyboard		cKeyboard;
	CComponentInput				cInput;
	STestSceneViewsActivated	sActivated;

	void					Init(void);
	void					Kill(void);
	Ptr<CSceneCanvasDraw>	GetDraw(size uiView);
	void					PointAt(Ptr<CComponent> pComponent);
	void					Click(const char* szButton);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STestSceneViews::Init(void)
{
	CPointer	pNull;

	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEWS_WIDTH, TEST_SCENE_VIEWS_HEIGHT, (char*)NULL);
	pWindow = OTMalloc<CWindow>("Scene Views", &pFactory, OTMalloc<CTestSceneViewsTick>(), pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
	ORoot()->Add(pWindow);
	pTheme = CJewelTheme::CreateDarkTheme(pWindow, ReadTrueTypeFont(TEST_SCENE_VIEWS_FONT, "Inter 13px", 13.0f, pWindow->GetColourOrder()));
	pStatus = OTMalloc<CLabel>(pWindow, pTheme->GetFont(), "");
	pViews = OTMalloc<CSceneViews>(pWindow, pTheme, &pStatus);
	pViews->GetViewed()->UseVulkan(false);
	pViews->GetViewed()->SetScene(TestSceneViewBox(), "Box");
	pWindow->SetContainer(pViews);
	pWindow->Layout();

	cKeyboard.Init();
	pInputSource = OTMalloc<CWindowInputSource>(Ptr<CInput>(cKeyboard.mpcInput));
	cInput.Init(&pInputSource, &pWindow);
	cKeyboard.mpcComponentInput = &cInput;
	AssertTrue(cInput.AddKeyboard(cKeyboard.GetKeyboard()));
	AssertTrue(cInput.AddMouse(cKeyboard.GetMouse()));
	pWindow->SetComponentInput(&cInput);
	pWindow->SetCommands(OTMalloc<CCommandSet>());
	AssertTrue(pViews->AddCommands(pWindow->GetCommands()));
	AssertTrue(CSceneView::AddContexts(&cInput));
	AssertTrue(pWindow->GetCommands()->BindKeys(&cInput));
	pViews->GetActive()->FocusView();
	sActivated.iTimes = 0;
	sActivated.uiActive = SCENE_VIEWS_NUM;
	pViews->GetActivatedEvent()->Add(&sActivated, &STestSceneViewsActivated::Activated);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STestSceneViews::Kill(void)
{
	pViews->GetActivatedEvent()->Remove(&sActivated);
	pWindow->SetComponentInput(NULL);
	pViews = NULL;
	pStatus = NULL;
	pTheme = NULL;
	ORoot()->Remove(pWindow);
	pWindow = NULL;
	cInput.Kill();
	pInputSource = NULL;
	cKeyboard.Kill();
	AssertTrue(ORoot()->RemoveAll());
	pFactory = NULL;
}


Ptr<CSceneCanvasDraw> STestSceneViews::GetDraw(size uiView) { return pViews->GetView(uiView)->GetDraw(); }


void STestSceneViews::PointAt(Ptr<CComponent> pComponent)
{
	SInt32Vec2	sWhere;

	sWhere = pComponent->GetPosition();
	pWindow->PointerMoved(sWhere.x + pComponent->GetActualSize().x / 2, sWhere.y + pComponent->GetActualSize().y / 2);
}


void STestSceneViews::Click(const char* szButton)
{
	cKeyboard.PressButton(szButton);
	cKeyboard.ReleaseButton(szButton);
}


//////////////////////////////////////////////////////////////////////////
//
// The four are Max's, two by two, one scene's, under their names, which
// follow what kind each is however it comes to be another.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewsFour(void)
{
	STestSceneViews		s;
	const char*			aszNames[] = { "Top", "Front", "Left", "Perspective" };
	size				i;

	ObjectsInit();
	s.Init();
	AssertSize(SCENE_VIEWS_NUM, s.pViews->GetViewed()->NumViews());
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		AssertString(aszNames[i], s.pViews->GetCaption(i)->GetText());
		AssertBool(i != SCENE_VIEWS_PERSPECTIVE, s.GetDraw(i)->GetView().IsNamed());
		AssertPointer(&s.pViews->GetViewed(), &s.GetDraw(i)->GetViewed());
		AssertTrue(s.pViews->GetView(i)->GetActualSize().x > TEST_SCENE_VIEWS_WIDTH / 3);
		AssertTrue(s.pViews->GetView(i)->GetActualSize().y > TEST_SCENE_VIEWS_HEIGHT / 3);
		AssertInt(s.pViews->GetView(i % 2)->GetPosition().x, s.pViews->GetView(i)->GetPosition().x);
		AssertInt(s.pViews->GetView((i / 2) * 2)->GetPosition().y, s.pViews->GetView(i)->GetPosition().y);
	}
	AssertTrue(s.pViews->GetView(1)->GetPosition().x > s.pViews->GetView(0)->GetPosition().x);
	AssertTrue(s.pViews->GetView(2)->GetPosition().y > s.pViews->GetView(0)->GetPosition().y);

	s.GetDraw(0)->Orbit(5, 5);
	AssertString("Orthographic", s.pViews->GetCaption(0)->GetText());
	s.GetDraw(1)->SetKind(TTK_Back);
	AssertString("Back", s.pViews->GetCaption(1)->GetText());
	s.GetDraw(2)->KeepView();
	s.GetDraw(2)->SetKind(TTK_Perspective);
	AssertString("Perspective", s.pViews->GetCaption(2)->GetText());
	AssertTrue(s.GetDraw(2)->UndoView());
	AssertString("Left", s.pViews->GetCaption(2)->GetText());
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Any button pressed in a view, or on its caption, makes it the active one
// before the view tells of the press.  The commands, the keys, the help
// and the status are then its.  Walking in one ends as it's left.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewsActive(void)
{
	STestSceneViews	s;
	CChars			szHelp;
	CChars			szActiveHelp;

	ObjectsInit();
	s.Init();
	AssertSize(SCENE_VIEWS_PERSPECTIVE, s.pViews->GetActiveIndex());
	AssertTrue(StringCompare(s.pStatus->GetText(), "") != 0);

	s.PointAt(s.pViews->GetView(0));
	s.Click("Button 1");
	AssertInt(1, s.sActivated.iTimes);
	AssertSize(0, s.sActivated.uiActive);
	AssertPointer(&s.pViews->GetView(0), &s.pWindow->GetFocus()->GetFocussedComponent());
	s.Click("Button 1");
	AssertInt(1, s.sActivated.iTimes);
	s.PointAt(s.pViews->GetView(1));
	s.Click("Button 2");
	AssertSize(1, s.sActivated.uiActive);
	s.PointAt(s.pViews->GetView(2));
	s.Click("Button 3");
	AssertSize(2, s.sActivated.uiActive);
	s.PointAt(s.pViews->GetCaption(1));
	s.Click("Button 1");
	AssertSize(1, s.sActivated.uiActive);
	AssertPointer(&s.pViews->GetView(1), &s.pWindow->GetFocus()->GetFocussedComponent());
	s.PointAt(s.pViews->GetCaption(0));
	s.Click("Button 2");
	AssertSize(0, s.sActivated.uiActive);
	AssertInt(5, s.sActivated.iTimes);

	//The keys act on it alone.
	s.cKeyboard.Tap("G");
	AssertTrue(s.GetDraw(0)->IsGridShown());
	AssertFalse(s.GetDraw(1)->IsGridShown());
	AssertTrue(s.pWindow->GetCommands()->Find("View.Grid")->IsChecked());
	AssertFalse(s.pWindow->GetCommands()->Find("Walk.Start")->IsEnabled());
	s.pViews->SetActive(1);
	AssertFalse(s.pWindow->GetCommands()->Find("View.Grid")->IsChecked());
	s.cKeyboard.Tap("T");
	AssertString("Top", s.pViews->GetCaption(1)->GetText());
	AssertSize(1, s.GetDraw(1)->NumViewUndos());
	AssertSize(0, s.GetDraw(0)->NumViewUndos());

	szHelp.Init();
	szActiveHelp.Init();
	s.pViews->GetView(0)->AppendHelp(&szHelp);
	s.pViews->GetActive()->AppendHelp(&szActiveHelp);
	AssertString(szHelp.Text(), szActiveHelp.Text());
	AssertTrue(szActiveHelp.Contains("Z fits"));
	szActiveHelp.Kill();
	szHelp.Kill();

	//Walking, in the view in perspective.
	s.pViews->SetActive(SCENE_VIEWS_PERSPECTIVE);
	AssertTrue(s.pWindow->GetCommands()->Find("Walk.Start")->IsEnabled());
	s.cKeyboard.Tap("Cursor Up");
	AssertTrue(s.pViews->GetActive()->IsWalking());
	AssertFalse(s.pViews->GetView(0)->IsWalking());
	s.PointAt(s.pViews->GetView(0));
	s.Click("Button 1");
	AssertFalse(s.pViews->GetView(SCENE_VIEWS_PERSPECTIVE)->IsWalking());
	AssertPointer(&s.pViews->GetView(0), &s.pWindow->GetFocus()->GetFocussedComponent());
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Alt+W has the active view fill the room, wherever it is, and puts the
// others back as they were; Ctrl+Shift+Z is every view's Zoom Extents; one
// row's sash dragged is both rows'.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewsLayout(void)
{
	STestSceneViews			s;
	Ptr<CSplitContainer>	pTop;
	Ptr<CSplitContainer>	pBottom;
	SInt32Vec2				asSizes[SCENE_VIEWS_NUM];
	SInt32Vec2				sSize;
	size					i;
	size					j;

	ObjectsInit();
	s.Init();
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		asSizes[i] = s.pViews->GetView(i)->GetActualSize();
	}
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		s.pViews->SetActive(i);
		s.pViews->GetActive()->FocusView();
		s.cKeyboard.With("Left Alt", "W");
		AssertTrue(s.pViews->IsOne());
		s.pWindow->Layout();
		for (j = 0; j < SCENE_VIEWS_NUM; j++)
		{
			sSize = s.pViews->GetView(j)->GetActualSize();
			AssertBool(i == j, sSize.x > TEST_SCENE_VIEWS_WIDTH - 10);
			AssertBool(i == j, sSize.y > TEST_SCENE_VIEWS_HEIGHT - 40);
		}
		s.cKeyboard.With("Left Alt", "W");
		AssertFalse(s.pViews->IsOne());
		s.pWindow->Layout();
		for (j = 0; j < SCENE_VIEWS_NUM; j++)
		{
			sSize = s.pViews->GetView(j)->GetActualSize();
			AssertInt(asSizes[j].x, sSize.x);
			AssertInt(asSizes[j].y, sSize.y);
		}
	}

	//Another made active while one fills the room fills it instead.
	s.pViews->SetOne(true);
	s.pViews->SetActive(0);
	s.pWindow->Layout();
	AssertTrue(s.pViews->GetView(0)->GetActualSize().x > TEST_SCENE_VIEWS_WIDTH - 10);
	s.pViews->SetOne(false);
	s.pWindow->Layout();

	s.cKeyboard.Press("Left Control");
	s.cKeyboard.With("Left Shift", "Z");
	s.cKeyboard.Release("Left Control");
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		AssertSize(1, s.GetDraw(i)->NumViewUndos());
	}

	pTop = s.pViews->GetFirst();
	pBottom = s.pViews->GetSecond();
	pTop->SashMoved(40);
	s.pWindow->Layout();
	sSize = s.pViews->GetView(0)->GetActualSize();
	AssertTrue(sSize.x > asSizes[0].x + 35);  //A share is out of SPLIT_CONTAINER_WHOLE, so a pixel or so off.
	AssertInt(sSize.x, s.pViews->GetView(2)->GetActualSize().x);
	pBottom->SashMoved(-40);
	s.pWindow->Layout();
	AssertTrue(s.pViews->GetView(0)->GetActualSize().x < sSize.x - 35);
	AssertInt(s.pViews->GetView(1)->GetActualSize().x, s.pViews->GetView(3)->GetActualSize().x);
	pTop = NULL;
	pBottom = NULL;
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The scene changed: the active view is drawn again at once and the others
// wait.  Quick ones are drawn together.  One that takes long waits until
// the active one is still, or it has waited its longest, and is drawn
// alone.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewsTurns(void)
{
	STestSceneViews	s;
	int64			iNow;
	size			i;

	ObjectsInit();
	s.Init();
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		AssertTrue(s.GetDraw(i)->Draw(s.pViews->GetView(i)));
	}

	iNow = GetDebugTickCount();
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		CTestSceneViewsDraw::Set(s.pViews->GetView(i), 5.0, iNow);
	}
	s.pViews->GetViewed()->SceneChanged(NULL);
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		AssertBool(i != SCENE_VIEWS_PERSPECTIVE, s.pViews->IsWaiting(i));
	}
	s.pViews->GiveTurnsAt(iNow);
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		AssertFalse(s.pViews->IsWaiting(i));
	}

	//Slow ones, with the active one drawn just now: none, then after a pause one a look.
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		CTestSceneViewsDraw::Set(s.pViews->GetView(i), 200.0, iNow);
	}
	s.pViews->GetViewed()->SceneChanged(NULL);
	s.pViews->GiveTurnsAt(iNow + SCENE_VIEWS_QUIET / 2);
	AssertTrue(s.pViews->IsWaiting(0) && s.pViews->IsWaiting(1) && s.pViews->IsWaiting(2));
	s.pViews->GiveTurnsAt(iNow + SCENE_VIEWS_QUIET);
	AssertTrue(!s.pViews->IsWaiting(0) && s.pViews->IsWaiting(1) && s.pViews->IsWaiting(2));
	s.pViews->GiveTurnsAt(iNow + SCENE_VIEWS_QUIET);
	AssertTrue(!s.pViews->IsWaiting(1) && s.pViews->IsWaiting(2));

	//The active one drawn all the while: the last has its turn once it has waited long enough.
	iNow = GetDebugTickCount();
	CTestSceneViewsDraw::Set(s.pViews->GetActive(), 200.0, iNow + SCENE_VIEWS_LONGEST);
	s.pViews->GiveTurnsAt(iNow + SCENE_VIEWS_LONGEST / 2);
	AssertTrue(s.pViews->IsWaiting(2));
	s.pViews->GiveTurnsAt(iNow + SCENE_VIEWS_LONGEST);
	AssertFalse(s.pViews->IsWaiting(2));

	//Made active, or hidden, it doesn't wait.
	s.pViews->GetViewed()->SceneChanged(NULL);
	AssertTrue(s.pViews->IsWaiting(0));
	s.pViews->SetActive(0);
	AssertFalse(s.pViews->IsWaiting(0));
	s.pViews->SetOne(true);
	s.pViews->GiveTurnsAt(GetDebugTickCount() + SCENE_VIEWS_LONGEST);
	s.pViews->GetViewed()->SceneChanged(NULL);
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		AssertFalse(s.pViews->IsWaiting(i));
	}
	s.Kill();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSceneViews(void)
{
	BeginTests();
	TestSceneViewsFour();
	TestSceneViewsActive();
	TestSceneViewsLayout();
	TestSceneViewsTurns();
	TestStatistics();
}

