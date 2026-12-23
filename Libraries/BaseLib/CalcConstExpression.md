## [`CCalcConstExpression`]

An expression that is a number.  [`CCalculatorParser::Value`] makes one for each number it reads, decimal or
hexadecimal.  GerberLib reads a parameter that is a plain number straight from one (GetNumber) without evaluating.

### [`CCalcConstExpression::mcValue`]

The number, a [`CNumber`] of the default precision.

### [`CCalcConstExpression::Init`]

Initialises the number to zero and keeps pcError.

### [`CCalcConstExpression::Kill`]

Does nothing: the number is held in the object.

### [`CCalcConstExpression::Evaluate`]

Returns a copy of the number.

### [`CCalcConstExpression::SetValue`]

Copies pcNumber into the number, at the default precision ([`CNumber::Init(CNumber*)`]).

### [`CCalcConstExpression::Print`]

Appends the number to psz ([`CNumber::Print`]).

### [`CCalcConstExpression::IsConstExpression`]

Returns true.

### [`CCalcConstExpression::GetNumber`]

Returns a pointer to the number held, not a copy.
