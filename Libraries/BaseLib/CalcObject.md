## [`CCalcObject`]

What a calculator's parser makes: an expression, an operator or a definition.  It is the base of the three kinds of
thing [`CCalculatorParser`] and [`CCalculator::BuildExpression`] make:

- a [`CCalcExpression`], a node of an expression tree, which is a number, a variable, a unary or binary operation, or
  parentheses;
- a [`CCalcOperator`], an operator read from the text, which ends up held by a unary or binary expression;
- a [`CCalcVariableDefinition`], a variable's name with the expression it stands for.

Each is made on the heap with [`NewMalloc`] and ended with [`SafeKill`], by whatever holds it: an object owns the
objects it points to and its Kill kills and frees them.  IsExpression, IsOperator and IsVariableDefinition say which
kind an object is, for code that holds one as a CCalcObject, such as a [`CCalcObjectArray`].

### [`CCalcObject::mpcError`]

The error text of the calculator the object was made for, which each derived Init sets.  Only
[`CCalcVariable::Evaluate`] uses it, to say a variable has no definition.

### [`CCalcObject::Init`]

Initialises the object with nothing in it and keeps pcError.  Each derived class has a function of its own (Set,
SetValue, SetExpression) that gives it what it holds afterwards.

- `pcError`: the calculator's error text ([`CCalculator::GetErrors`]).

### [`CCalcObject::Kill`]

Kills and frees the objects this one holds.  It doesn't free the object itself: [`SafeKill`] does both.

### [`CCalcObject::IsExpression`]

Whether the object is a [`CCalcExpression`].

### [`CCalcObject::IsOperator`]

Whether the object is a [`CCalcOperator`].

### [`CCalcObject::IsVariableDefinition`]

Whether the object is a [`CCalcVariableDefinition`].

### [`CCalcObject::Print`]

Appends the object's text to psz, as it would be written in an expression.

### [`CCalcObject::Dump`]

Writes the object's text, as Print makes it, to the debug output ([`CChars::Dump`]).  Nothing calls it: it is for
debugging.
