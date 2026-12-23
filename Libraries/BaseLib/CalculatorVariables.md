## [`CCalculatorVariables`]

The expressions and variable definitions a calculator has been given.  A [`CCalculator`] has one (mcVariables) and
[`CCalculator::Add`] adds to it.  It keeps everything in the order added, which is the order [`CCalculator::Print`]
prints, and owns it all: Kill kills and frees each one.  It also keeps the definitions by name, which is how a
[`CCalcVariable`] finds its definition when it is evaluated.

The header also names the map's type, a [`CMapStringTemplate`] of definition pointers, [`CCalcVariablesMap`].

### [`CCalculatorVariables::mapcExpressionDefintions`]

Every expression and definition added, in the order added.  Kill kills and frees them.

### [`CCalculatorVariables::mmszpcVariables`]

The definitions by variable name.  Names are case sensitive, and a name already in the map isn't replaced.  It holds
pointers to definitions that mapcExpressionDefintions owns.

### [`CCalculatorVariables::Init`]

Initialises the list and the map empty.

### [`CCalculatorVariables::Kill`]

Frees the map, then kills and frees every expression and definition added, then frees the list.

### [`CCalculatorVariables::ReInit`]

Kills and initialises again, leaving nothing added.  Nothing calls it.

### [`CCalculatorVariables::Add`]

Adds to the list.  Add(pcVariableDefinition) also puts the definition in the map under its variable's name;
Add(pcExpression) only adds to the list.

A second definition of a name is added to the list, so it is printed and freed, but the map keeps the first:
[`CMapBlock::Put`] logs "Key already exists" and the variable keeps its first value.  After "x = 1" and "x = 2",
"x + 10" is 11.

### [`CCalculatorVariables::Get`]

Returns the definition of the variable named szName, or NULL if none has been added.

### [`CCalculatorVariables::GetExpression`]

Returns an expression by its place among the expressions added, the definitions not counted.
[`CCalculator::Eval`] asks for the last one.

- `uiIndex`: 0 for the first expression added.
- Returns: NULL if there are fewer expressions than that.

### [`CCalculatorVariables::NumExpressions`]

How many expressions have been added, the definitions not counted.

### [`CCalculatorVariables::Print`]

Appends the text of everything added to psz, in the order added, each followed by a new line.
