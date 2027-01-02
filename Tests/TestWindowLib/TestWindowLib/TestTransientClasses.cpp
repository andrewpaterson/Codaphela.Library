#include "BaseLib/Chars.h"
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
#include "WindowLib/SoundGroup.h"
#include "WindowLib/SoundMixer.h"
#include "WindowLib/SoundCelVoice.h"
#include "WindowLib/TextAreaLayout.h"
#include "WindowLib/TextAreaTiles.h"
#include "WindowLib/ToolTips.h"
#include "WindowLib/WindowInputSource.h"
#include "WindowLib/WindowTheme.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertTransient.h"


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
	CheckTransientClass<CButtonImages>("CButtonImages", &szWrong);
	CheckTransientClass<CClearCanvasDraw>("CClearCanvasDraw", &szWrong);  //CCanvasDraw is abstract.
	CheckTransientClass<CCheckBoxImages>("CCheckBoxImages", &szWrong);
	CheckTransientClass<CChooserPopup>("CChooserPopup", &szWrong);
	CheckTransientClass<CClipboard>("CClipboard", &szWrong);
	CheckTransientClass<CClipboardHistory>("CClipboardHistory", &szWrong);
	CheckTransientClass<CCommand>("CCommand", &szWrong);
	CheckTransientClass<CCommandSet>("CCommandSet", &szWrong);
	CheckTransientClass<CComponent>("CComponent", &szWrong);
	CheckTransientClass<CContextMenu>("CContextMenu", &szWrong);
	CheckTransientClass<CDialog>("CDialog", &szWrong);
	CheckTransientClass<CDockDrag>("CDockDrag", &szWrong);
	CheckTransientClass<CDockFloatingWindow>("CDockFloatingWindow", &szWrong);
	CheckTransientClass<CDockFocus>("CDockFocus", &szWrong);
	CheckTransientClass<CDockManager>("CDockManager", &szWrong);
	CheckTransientClass<CDockPane>("CDockPane", &szWrong);
	CheckTransientClass<CDockState>("CDockState", &szWrong);
	CheckTransientClass<CEditCommands>("CEditCommands", &szWrong);
	CheckTransientClass<CFileChooser>("CFileChooser", &szWrong);
	CheckTransientClass<CFindInFilesDialog>("CFindInFilesDialog", &szWrong);
	CheckTransientClass<CFocus>("CFocus", &szWrong);
	CheckTransientClass<CGoToDialog>("CGoToDialog", &szWrong);
	CheckTransientClass<CInfoPopup>("CInfoPopup", &szWrong);
	CheckTransientClass<CInputAction>("CInputAction", &szWrong);
	CheckTransientClass<CKeyCaptureDialog>("CKeyCaptureDialog", &szWrong);
	CheckTransientClass<CLineZones>("CLineZones", &szWrong);
	CheckTransientClass<CMenuStyle>("CMenuStyle", &szWrong);
	CheckTransientClass<CMessageDialog>("CMessageDialog", &szWrong);
	CheckTransientClass<CTestTransientSoundFactory>("CTestTransientSoundFactory", &szWrong);  //CNativeSoundFactory is abstract.
	CheckTransientClass<CWinRefWindowFactory>("CWinRefWindowFactory", &szWrong);  //CNativeWindowFactory is abstract.
	CheckTransientClass<CPasteHistoryDialog>("CPasteHistoryDialog", &szWrong);
	CheckTransientClass<CProgressDialog>("CProgressDialog", &szWrong);
	CheckTransientClass<CPromptPopup>("CPromptPopup", &szWrong);
	CheckTransientClass<CScrollBarImages>("CScrollBarImages", &szWrong);
	CheckTransientClass<CSettingsDialog>("CSettingsDialog", &szWrong);
	CheckTransientClass<CSettingsPage>("CSettingsPage", &szWrong);
	CheckTransientClass<CSoundGroup>("CSoundGroup", &szWrong);
	CheckTransientClass<CSoundMixer>("CSoundMixer", &szWrong);
	CheckTransientClass<CSoundCelVoice>("CSoundCelVoice", &szWrong);  //CSoundVoice is abstract.
	CheckTransientClass<CTextAreaLayout>("CTextAreaLayout", &szWrong);
	CheckTransientClass<CTextAreaTiles>("CTextAreaTiles", &szWrong);
	CheckTransientClass<CToolTips>("CToolTips", &szWrong);
	CheckTransientClass<CWindowInputSource>("CWindowInputSource", &szWrong);
	CheckTransientClass<CWindowTheme>("CWindowTheme", &szWrong);
	CheckTransientClass<CDialogTick>("CDialogTick", &szWrong);  //CWindowTick is abstract.
	AssertString("", szWrong.Text());
	szWrong.Kill();

	ObjectsKill();
	TestStatistics();
}
