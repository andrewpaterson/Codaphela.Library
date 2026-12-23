/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela WindowLib

Codaphela WindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela WindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela WindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __THEME_IMAGE_H__
#define __THEME_IMAGE_H__


//The icons a window theme keeps (CWindowTheme::GetImage), each set by whoever makes the theme (CJewelTheme).
enum EThemeImage
{
	TI_Chevron,				//Pointing right: a menu item's submenu, a collapsed tree node.
	TI_DownChevron,			//An expanded tree node, a combo box, a tool window's menu.
	TI_Pin,					//A tool window pinned open.
	TI_Unpin,				//A tool window that hides itself.
	TI_Close,				//A tool window's close cross.
	TI_TabClose,			//A tab's close cross.
	TI_TabCloseHover,		//A tab's close cross under the pointer.
	TI_PreviousArrow,		//Up: the previous difference.
	TI_NextArrow,			//Down: the next difference.
	TI_Back,				//Left: back to the folder a file chooser showed before.
	TI_ParentFolder,		//Up a folder, a file chooser's Up One Level.
	TI_Home,				//A file chooser's home folder.
	TI_NewFolder,			//A file chooser's New Folder.
	TI_Desktop,				//A file chooser's desktop folder.
	TI_Delete,				//Delete what's selected.
	TI_Refresh,				//Read again what's shown.
	TI_ShowHidden,			//Show hidden files and folders.
	TI_MoreRight,			//A double chevron pointing right: a toolbar's commands that don't fit.
	TI_MoreDown,			//A double chevron pointing down: a vertical toolbar's commands that don't fit.
	TI_Tick,				//A menu item with no icon whose command is on.
	TI_Folder,				//A folder, as a file chooser lists it.
	TI_File,				//A file, as a file chooser lists it.
	TI_Lock,				//A closed padlock: a tool window locked in its place.
	TI_Unlock,				//An open padlock: a tool window that can be pulled out.

	TI_NumImages,
};


#endif // __THEME_IMAGE_H__
