#include "GerberCommandApertureMacro.h"
#include "BaseLib/CalculatorSymbols.h"


#define ADD_PRIMITIVE(type) 	type*	pcPrimitive;\
pcPrimitive = (type*)macPrimitives.Add(sizeof(type)); \
New<type>(pcPrimitive);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGerberCommandApertureMacro::Init(size iNameLength)
{
	CGerberCommand::Init(GC_AM);
	szName.InitLength(iNameLength);
	macPrimitives.Init();
	return szName.Length() == iNameLength;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGerberCommandApertureMacro::Kill(void)
{
	size					i;
	size					uiNumElements;
	CGerberApertureMacro*	pcCommand;


	uiNumElements = macPrimitives.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcCommand = (CGerberApertureMacro*)macPrimitives.Get(i);
		pcCommand->Kill();
	}
	macPrimitives.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CGerberCommandApertureMacro::NameText(void)
{
	return szName.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGerberCommandApertureMacro::SetName(const char* szNewName)
{
	szName.Kill();
	szName.Init(szNewName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGerberApertureMacroComment* CGerberCommandApertureMacro::AddComment(size uiLength)
{
	CGerberApertureMacroComment*	pcPrimitive;

	pcPrimitive = (CGerberApertureMacroComment*)macPrimitives.Add(sizeof(CGerberApertureMacroComment));
	if (pcPrimitive == NULL)
	{
		return NULL;
	}
	New<CGerberApertureMacroComment>(pcPrimitive);
	if (!pcPrimitive->Init(uiLength))
	{
		pcPrimitive->Kill();
		macPrimitives.RemoveAt(macPrimitives.NumElements() - 1);
		return NULL;
	}
	return pcPrimitive;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGerberApertureMacroCircle* CGerberCommandApertureMacro::AddCircle(CCalculatorSymbols* pcSymbols, bool bSkipWhitespace)
{
	ADD_PRIMITIVE(CGerberApertureMacroCircle);
	pcPrimitive->Init(pcSymbols, bSkipWhitespace, false);
	return pcPrimitive;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGerberApertureMacroCenterLine* CGerberCommandApertureMacro::AddCenterLine(CCalculatorSymbols* pcSymbols, bool bSkipWhitespace)
{
	ADD_PRIMITIVE(CGerberApertureMacroCenterLine);
	pcPrimitive->Init(pcSymbols, bSkipWhitespace, false);
	return pcPrimitive;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGerberApertureMacroOutline* CGerberCommandApertureMacro::AddOutline(CCalculatorSymbols* pcSymbols, bool bSkipWhitespace)
{
	ADD_PRIMITIVE(CGerberApertureMacroOutline);
	pcPrimitive->Init(pcSymbols, bSkipWhitespace, false);
	return pcPrimitive;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGerberApertureMacroPolygon* CGerberCommandApertureMacro::AddPolygon(CCalculatorSymbols* pcSymbols, bool bSkipWhitespace)
{
	ADD_PRIMITIVE(CGerberApertureMacroPolygon);
	pcPrimitive->Init(pcSymbols, bSkipWhitespace, false);
	return pcPrimitive;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGerberApertureMacroVectorLine* CGerberCommandApertureMacro::AddVectorLine(CCalculatorSymbols* pcSymbols, bool bSkipWhitespace)
{
	ADD_PRIMITIVE(CGerberApertureMacroVectorLine);
	pcPrimitive->Init(pcSymbols, bSkipWhitespace, false);
	return pcPrimitive;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGerberApertureMacroThermal* CGerberCommandApertureMacro::AddThermal(CCalculatorSymbols* pcSymbols, bool bSkipWhitespace)
{
	ADD_PRIMITIVE(CGerberApertureMacroThermal);
	pcPrimitive->Init(pcSymbols, bSkipWhitespace, false);
	return pcPrimitive;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGerberApertureMacroVariableDefinition* CGerberCommandApertureMacro::AddVariableDefinition(uint32 uiVariable, CCalculatorSymbols* pcSymbols, bool bSkipWhitespace)
{
	ADD_PRIMITIVE(CGerberApertureMacroVariableDefinition);
	pcPrimitive->Init(uiVariable, pcSymbols, bSkipWhitespace, false);
	return pcPrimitive;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGerberCommandApertureMacro::IsApertureMacro(void) const
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CGerberCommandApertureMacro::NumPrimitives(void) const
{
	return macPrimitives.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGerberApertureMacro* CGerberCommandApertureMacro::GetPrimitive(size uiIndex)
{
	return (CGerberApertureMacro*)macPrimitives.Get(uiIndex);
}

