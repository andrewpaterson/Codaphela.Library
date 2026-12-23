## [`CCalcVariableDefinition`]

A variable's name and the expression it stands for, as x = 3 * 2.  [`CCalculatorParser::Parse`] returns one, in place
of an expression, for text that starts with a name and the assignment symbol.  Given to the calculator
([`CCalculator::Add`]) it is what a [`CCalcVariable`] of that name evaluates.

It keeps the expression, not its value: the expression is evaluated each time the variable is.  It is not an
expression itself, so it can't be evaluated, and [`CCalculator::Eval`] with no argument passes over it.

The parser makes it with [`NewMalloc`], Init and Set.  Nothing in the class uses its mpcError.

### [`CCalcVariableDefinition::mpcVariable`]

The variable being defined, which holds the name.  The definition owns it.

### [`CCalcVariableDefinition::mpcExpression`]

The expression the variable stands for, which the definition owns.

### [`CCalcVariableDefinition::mbPrintSpace`]

Whether Print puts a space on each side of the "=".  Set sets it, from whether the parser skips white space; Init
sets it to false.

### [`CCalcVariableDefinition::mbEvaluating`]

Whether Evaluate is working out the expression now.  It is how a definition that uses its own variable is found.

### [`CCalcVariableDefinition::Init`]

Initialises the definition with no variable, no expression and its two flags false, and keeps pcError.

### [`CCalcVariableDefinition::Kill`]

Kills and frees the variable and the expression.

### [`CCalcVariableDefinition::Set`]

Gives the definition its variable and its expression, which it owns from then on, and sets how it prints.

- `bPrintSpace`: true for Print to put a space on each side of the "=".

### [`CCalcVariableDefinition::Evaluate`]

Works out the expression's value into pcAnswer.  If it is called again while it does, the expression uses the variable
it defines, itself or through others: it returns false then and leaves pcAnswer alone.  [`CCalcVariable::Evaluate`]
calls it.

- Returns: false if the variable is defined by itself.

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
