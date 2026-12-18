/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __DIAGRAM_SVG_H__
#define __DIAGRAM_SVG_H__
#include "Diagram.h"
#include "DiagramFonts.h"
#include "SVGWriter.h"


//Design page: Docs/libraries/supportlib/diagrams.md
//A laid out diagram written as an SVG: its lines under its boxes, each made of vector paths (VectorShapes.h) the
//website colours by their CSS classes.  The SVG's root has the class "diagram"; a line is a group "diagram-line
//diagram-<style>" of its stroke ("diagram-stroke", dashed for uses), its arrowheads ("diagram-arrow", a hollow one's
//inside "diagram-hollow") and its label ("diagram-line-label"); a box is a group "diagram-box diagram-box-<style>" of
//its border ("diagram-border"), its inside ("diagram-fill"), its rules and its text, each line of it "diagram-<kind>"
//with "diagram-code" in the code font and "diagram-bold" in bold.  Text is placed for the fonts it was measured with.
void WriteDiagramSVG(CDiagram* pcDiagram, CDiagramFonts* pcFonts, const char* szTitle, CSVGWriter* pcWriter);


#endif // __DIAGRAM_SVG_H__
