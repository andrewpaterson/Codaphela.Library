## [`CCalcVariableDefinition`]

A variable's name and the expression it stands for, as x = 3 * 2.  [`CCalculatorParser::Parse`] returns one, in place
of an expression, for text that starts with a name and the assignment symbol.  Given to the calculator
([`CCalculator::Add`]) it is what a [`CCalcVariable`] of that name evaluates.

It keeps the expression, not its value: the expression is evaluated each time the variable is.  It is not an
expression itself, so it can't be evaluated, and [`CCalculator::Eval`] with no argument passes over it.

The parser makes it with [`NewMalloc`] and Set and never calls Init, so its mpcError is NULL; nothing in the class
uses it.

### [`CCalcVariableDefinition::mpcVariable`]

The variable being defined, which holds the name.  The definition owns it.

### [`CCalcVariableDefinition::mpcExpression`]

The expression the variable stands for, which the definition owns.

### [`CCalcVariableDefinition::mbPrintSpace`]

Whether Print puts a space on each side of the "=".  Set sets it, from whether the parser skips white space; Init
doesn't set it.

### [`CCalcVariableDefinition::Init`]

Initialises the definition with no variable and no expression, and keeps pcError.

### [`CCalcVariableDefinition::Kill`]

Kills and frees the variable and the expression.

### [`CCalcVariableDefinition::Set`]

Gives the definition its variable and its expression, which it owns from then on, and sets how it prints.

- `bPrintSpace`: true for Print to put a space on each side of the "=".

### [`CCalcVariableDefinition::Print`]

Appends the variable's name, "=" and the expression to psz, with a space on each side of the "=" if mbPrintSpace is
set: "x = (3 * 2)".  It always prints "=", whatever the calculator's assignment symbol is.

### [`CCalcVariableDefinition::GetName`]

Returns the variable's name, which [`CCalculatorVariables::Add`] keeps the definition under.

### [`CCalcVariableDefinition::GetExpression`]

Returns the expression the variable stands for.

### [`CCalcVariableDefinition::IsExpression`]

Returns false.

### [`CCalcVariableDefinition::IsOperator`]

Returns false.

### [`CCalcVariableDefinition::IsVariableDefinition`]

Returns true.
