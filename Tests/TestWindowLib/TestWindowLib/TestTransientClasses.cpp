#include <string.h>
#include "BaseLib/Chars.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "StandardLib/Objects.h"
#include "WindowLib/ButtonImages.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/CheckBoxImages.h"
#include "WindowLib/ChooserPopup.h"
#include "WindowLib/Clipboard.h"
#include "WindowLib/ClipboardHistory.h"
#include "WindowLib/Command.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/Component.h"
#include "WindowLib/ContextMenu.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/DockDrag.h"
#include "WindowLib/DockFloatingWindow.h"
#include "WindowLib/DockFocus.h"
#include "WindowLib/DockManager.h"
#include "WindowLib/DockPane.h"
#include "WindowLib/DockState.h"
#include "WindowLib/EditCommands.h"
#include "WindowLib/FileChooser.h"
#include "WindowLib/FindInFilesDialog.h"
#include "WindowLib/Focus.h"
#include "WindowLib/GoToDialog.h"
#include "WindowLib/InfoPopup.h"
#include "WindowLib/InputAction.h"
#include "WindowLib/KeymapPage.h"
#include "WindowLib/LineZones.h"
#include "WindowLib/MenuStyle.h"
#include "WindowLib/MessageDialog.h"
#include "WindowLib/NativeSoundFactory.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "WindowLib/PasteHistoryDialog.h"
#include "WindowLib/ProgressDialog.h"
#include "WindowLib/PromptPopup.h"
#include "WindowLib/ScrollBarImages.h"
#include "WindowLib/SettingsDialog.h"
#include "WindowLib/SoundMixer.h"
#include "WindowLib/SoundCelVoice.h"
#include "WindowLib/TextAreaLayout.h"
#include "WindowLib/TextAreaTiles.h"
#include "WindowLib/ToolTips.h"
#include "WindowLib/WindowInputSource.h"
#include "WindowLib/WindowTheme.h"
#include "TestLib/Assert.h"


//The sound factory's stand-in: no library TestWindowLib links has a concrete one.
class CTestTransientSoundFactory : public CNativeSoundFactory
{
CONSTRUCTABLE(CTestTransientSoundFactory);
public:
	CNativeSoundMixer* CreateNativeSoundMixer(CSoundMixer* pcMixer) override
	{
		return NULL;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// An object of class M made as persistent, but not initialised: it is
// transient all the same, as its class is, and the allocation is the
// logged error (CObjects::ValidateLifetime).  szClass appended to
// pszWrong if either isn't so.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
static void TestTransientClass(const char* szClass, CChars* pszWrong)
{
	Ptr<M>		pObject;
	SLogConfig	sLogConfig;
	CMemoryFile	cLog;
	CFileBasic	cBasicLog;
	char		szLog[1024];
	CChars		szError;

	memset(szLog, 0, 1024);
	sLogConfig = gcLogger.SetSilent();
	cLog.Init();
	gcLogger.AddOutput(&cLog);
	pObject = OPMallocNoI<M>();
	gcLogger.RemoveOutput(&cLog);
	gcLogger.SetConfig(&sLogConfig);
	cLog.Open(EFM_Read);
	cBasicLog.Init(&cLog);
	if (cBasicLog.Size() > 0)
	{
		cBasicLog.ReadStringChars(szLog, (size)((cBasicLog.Size() < 1023) ? cBasicLog.Size() : 1023));
	}
	cLog.Close();
	cLog.Kill();

	szError.Init("Object of transient class [");
	szError.Append(szClass);
	szError.Append("] allocated as persistent.");
	if (pObject.IsNull() || !pObject->IsTransient() || (strstr(szLog, szError.Text()) == NULL))
	{
		pszWrong->Append(" ");
		pszWrong->Append(szClass);
	}
	szError.Kill();
	pObject = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Every one of WindowLib's top classes is transient (its Class() calls
// Transient()), and so is every class deriving from them.  The list is
// kept by hand: the Analyse command's TransientMark check is what finds a
// new top class without the mark.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientClasses(void)
{
	CChars	szWrong;

	BeginTests();
	ObjectsInit();

	szWrong.Init();
	TestTransientClass<CButtonImages>("CButtonImages", &szWrong);
	TestTransientClass<CClearCanvasDraw>("CClearCanvasDraw", &szWrong);  //CCanvasDraw is abstract.
	TestTransientClass<CCheckBoxImages>("CCheckBoxImages", &szWrong);
	TestTransientClass<CChooserPopup>("CChooserPopup", &szWrong);
	TestTransientClass<CClipboard>("CClipboard", &szWrong);
	TestTransientClass<CClipboardHistory>("CClipboardHistory", &szWrong);
	TestTransientClass<CCommand>("CCommand", &szWrong);
	TestTransientClass<CCommandSet>("CCommandSet", &szWrong);
	TestTransientClass<CComponent>("CComponent", &szWrong);
	TestTransientClass<CContextMenu>("CContextMenu", &szWrong);
	TestTransientClass<CDialog>("CDialog", &szWrong);
	TestTransientClass<CDockDrag>("CDockDrag", &szWrong);
	TestTransientClass<CDockFloatingWindow>("CDockFloatingWindow", &szWrong);
	TestTransientClass<CDockFocus>("CDockFocus", &szWrong);
	TestTransientClass<CDockManager>("CDockManager", &szWrong);
	TestTransientClass<CDockPane>("CDockPane", &szWrong);
	TestTransientClass<CDockState>("CDockState", &szWrong);
	TestTransientClass<CEditCommands>("CEditCommands", &szWrong);
	TestTransientClass<CFileChooser>("CFileChooser", &szWrong);
	TestTransientClass<CFindInFilesDialog>("CFindInFilesDialog", &szWrong);
	TestTransientClass<CFocus>("CFocus", &szWrong);
	TestTransientClass<CGoToDialog>("CGoToDialog", &szWrong);
	TestTransientClass<CInfoPopup>("CInfoPopup", &szWrong);
	TestTransientClass<CInputAction>("CInputAction", &szWrong);
	TestTransientClass<CKeyCaptureDialog>("CKeyCaptureDialog", &szWrong);
	TestTransientClass<CLineZones>("CLineZones", &szWrong);
	TestTransientClass<CMenuStyle>("CMenuStyle", &szWrong);
	TestTransientClass<CMessageDialog>("CMessageDialog", &szWrong);
	TestTransientClass<CTestTransientSoundFactory>("CTestTransientSoundFactory", &szWrong);  //CNativeSoundFactory is abstract.
	TestTransientClass<CWinRefWindowFactory>("CWinRefWindowFactory", &szWrong);  //CNativeWindowFactory is abstract.
	TestTransientClass<CPasteHistoryDialog>("CPasteHistoryDialog", &szWrong);
	TestTransientClass<CProgressDialog>("CProgressDialog", &szWrong);
	TestTransientClass<CPromptPopup>("CPromptPopup", &szWrong);
	TestTransientClass<CScrollBarImages>("CScrollBarImages", &szWrong);
	TestTransientClass<CSettingsDialog>("CSettingsDialog", &szWrong);
	TestTransientClass<CSettingsPage>("CSettingsPage", &szWrong);
	TestTransientClass<CSoundMixer>("CSoundMixer", &szWrong);
	TestTransientClass<CSoundCelVoice>("CSoundCelVoice", &szWrong);  //CSoundVoice is abstract.
	TestTransientClass<CTextAreaLayout>("CTextAreaLayout", &szWrong);
	TestTransientClass<CTextAreaTiles>("CTextAreaTiles", &szWrong);
	TestTransientClass<CToolTips>("CToolTips", &szWrong);
	TestTransientClass<CWindowInputSource>("CWindowInputSource", &szWrong);
	TestTransientClass<CWindowTheme>("CWindowTheme", &szWrong);
	TestTransientClass<CDialogTick>("CDialogTick", &szWrong);  //CWindowTick is abstract.
	AssertString("", szWrong.Text());
	szWrong.Kill();

	ObjectsKill();
	TestStatistics();
}
