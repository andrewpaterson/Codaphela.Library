## [`CCalcVariable`]

An expression that is a variable's name, evaluated through its definition.  [`CCalculatorParser::Identifier`] makes
one for each name it reads, and gives it the calculator's [`CCalculatorVariables`].  It holds the name only: each
time it is evaluated it looks the name up there and evaluates the definition's expression.  So a variable can be
used in an expression before its definition is added to the calculator, as long as it is added before the
expression is evaluated.

The name at the start of a definition ("x" in "x = 3 * 2") is one too, held by the [`CCalcVariableDefinition`].

GerberLib doesn't evaluate these: it reads the name (Get), "$" and a number, and looks it up among its macro's
variables.

### [`CCalcVariable::mszName`]

The variable's name, which Set copies.

### [`CCalcVariable::mpcVariableDefinitions`]

The calculator's expressions and definitions, where Evaluate looks the name up.  Set sets it; the variable doesn't
own it.

### [`CCalcVariable::Init`]

Initialises the variable with an empty name and nowhere to look it up, and keeps pcError.

### [`CCalcVariable::Kill`]

Frees the name.

### [`CCalcVariable::Set`]

Copies the name and keeps where to look it up.

- `pcVariableDefinitions`: the calculator's variables ([`CCalculator::GetVariables`]).

### [`CCalcVariable::Evaluate`]

Looks the name up ([`CCalculatorVariables::Get`]) and returns the value of its definition's expression, which it
evaluates each time.

If no definition has that name it sets the error "Variable [x] is not assigned." in the calculator, with the
variable's name, and returns not a number.  This is a bug: the not a number is made with [`CNumber::NotANumber`]
on a number never initialised, which sets the flag and leaves the number's digit counts as whatever was on the
stack ([`CCalculator::Eval`] says what follows).

A definition that uses its own variable, or two that use each other, is not caught: "x = x + 1" then "x + 0"
recurses until the stack overflows.

- Returns: the definition's value, or a number flagged not a number.

### [`CCalcVariable::IsVariable`]

Returns true.

### [`CCalcVariable::Print`]

Appends the name to psz.

### [`CCalcVariable::Get`]

Returns the variable's name.
