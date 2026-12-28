# Logic Simulation

MicroprocessorLib has a C++ port of Logicim's simulation domain (Logicim is the author's Java circuit simulator,
`net.logicim.domain`): a timeline of events; voltages and logic families; analog traces and the ports on them; and
chips and the circuits they make.  The processors of [Processor Simulators](simulators.md) can be chips in these
circuits, so a program runs with real propagation times.  It was ported on 2026-10-23, class by class, and checked
against every Java class and method.  It is the simulation only: drawing and editing circuits belong to LogiCim.

Each class says in its header which Logicim class it is, and where it does something different and why.

## Time and the timeline

Time is an [`int64`] of 1/1024ths of a nanosecond, as Logicim's `#!text LongTime`, so a clock's half periods add up
exactly ([`LongTime.h`]: [`NanosecondsToTime`], [`FrequencyToTime`], [`AppendNanoseconds`]).

A [`CEvent`] happens at a time.  [`CTimeline`] keeps the events at each time in a [`CSimultaneousEvents`], in the
order they were added, which is the order they run in, and keeps those in BaseLib's red-black tree keyed by time.
Running moves time on to the earliest events and executes them; an executing event can add events, but only later
ones.
An event holds its own links to the others at its time, and a port's event its links to the port's others
([`SEventNode`]), so adding one to either list allocates nothing.

The timeline owns what is added to it: an event is killed and freed once it has executed or been removed.  An owner
that keeps pointers to its events (a chip its pending events, a port its slews) drops them in
[`CEvent::RemoveFromOwner`], called on both.  If adding fails the caller still owns the event;
[`CTimeline::AddNewFutureEvent`] frees it for the caller instead.  An event removed
while its own time's events are executing isn't executed and is freed after them.  Where Logicim throws (an event
in the past), the timeline logs an error and returns false.  Logicim's `#!text Simulation` is only the timeline's
context ([`CTimeline::GetContext`]), which is the [`CCircuitSimulation`].

## Voltages and logic families

A voltage is a [`float32`] in volts, NaN when nothing drives it ([`NoVoltage`], [`IsVoltage`]).

A [`CVoltageConfiguration`] is a logic family at one supply voltage: the input thresholds (low at or below, high at
or above, unsettled between); the output voltages; and the hold and slew times for each kind of change, an output
holding its old voltage for the hold time and then slewing over the slew time.  A [`CFamilyVoltageConfiguration`]
holds a family at each VCC it has data for and interpolates between them; below the lowest the voltages come from
zero, above the highest they scale with VCC, and with no VCC there is no power.  A part works from its family's
lowest VCC up ([`CVoltageConfigurationSource::IsPowered`]): a chip is powered while its GND is zero and its VCC is one
its family works at ([`CIntegratedCircuit::IsPowered`]); below it nothing it drives slews.
The family keeps what it interpolated at the last few VCCs it was asked for ([`CFamilyVoltageConfiguration::GetLevels`]),
as every read and write of a port asks again.  All the simulations that share a family must therefore run on one
thread.
[`CFixedVoltageConfiguration`] is one configuration at any VCC, for tests and simple circuits; both are a
[`CVoltageConfigurationSource`].

[`CFamilyVoltageConfigurationStore`] loads the families from a CSV file, Logicim's
`Documents/Propagation Times (541).csv` (a copy is the test's [`TestMicroprocessorLib/Input/PropagationTimes.csv`]).
The caller owns the store, where Logicim has a static one; the default family is LVC.  A logic level (TTL or CMOS)
in the file applies to its own VCC only; Logicim carried it to the family's later VCCs, so LVT's TTL configuration
became 3.3V.

A Schmitt trigger part (a 74LVC14, a 74LVC1G17, a 74VHCT14) switches rising at VT+ and falling at VT-.  An input's
unsettled band already ignores a slow input until it passes the threshold on its way, so such a part is its family with
VT- as VIL and VT+ as VIH ([`CFamilyVoltageConfigurationStore::GetPart`]), from its datasheet's figures
([`SchmittThresholds.h`]).  A part whose levels aren't its family's has rows of its own in the file, its part type in
their Part column: a 74LVC4245's and a 74ALVC164245's inputs are TTL at 5V.  Any other part is its family.

## Traces and ports

A [`CTrace`] is an analog wire.  Its voltage is the average of what the ports on it drive strongly, NaN when nothing
does.  A port drives weakly through a resistance ([`CPort::GetDrive`]): a pull ([`CPull`], its [`CPullPort`]) or an
open drain output's pull-up ([`CLogicPort::SetPullUp`]).  Weak drives count only while nothing drives the trace
strongly, and then share by conductance, as a divider does.
A supply holds its trace whatever else drives it.  An output wired to one moves nothing: the inputs on the trace aren't
told of its slews, and it only widens the trace's short voltage ([`CTrace::GetShortVoltage`]).
A [`CPort`] joins a [`CPortHolder`] (a chip's pins or a passive) to a trace:

| Port | Is |
|---|---|
| [`CPowerInPort`] | a chip's VCC or GND, reading its trace |
| [`CPowerOutPort`] | a power supply, driving its trace with its voltage, see Supplies below |
| [`CTracePort`] | a passive connection, a wire's or a splitter's end, that neither drives nor reads |
| [`CLogicPort`] | a chip's input or output |
| [`CPullPort`] | a pull's end on the trace it pulls, driving its supply's voltage weakly |

Writing a logic port schedules a [`CSlewEvent`] after the family's hold time.  When it executes the port slews its
trace to the new voltage and schedules a [`CDriveEvent`] at the end of the slew, and every other logic port on the
trace schedules a [`CTransitionEvent`] for when the voltage crosses its input threshold.  The transition tells the
chip that an input changed.  A port keeps a copy of what it is driving ([`CPortOutput`]), because the timeline
frees the event that set it.  [`CLogicPortBus`] is a logic port per bit, least significant first.

Most of the simulation's time goes on working out what traces are at, so a trace asks as few ports as it can:

- It keeps those of its ports that can drive it apart from those that only read ([`CPort::CanDrive`],
  [`CTrace::GetDriver`]), and its supplies apart from both.  A trace with a supply that has a voltage asks only its
  supplies ([`CTrace::GetSupplyVoltage`]).
- Once strong drives hold it still it keeps its voltage, until one of them changes.  While one output slews it alone it
  asks that port and no other.  It does neither while it is joined to another trace, nor for a trace only weak drives
  hold, whose pulls' supplies can move.
- A port tells its trace whenever its output is replaced ([`CLogicPort::OutputChanged`], [`CTrace::DriveChanged`]).
  Code that changes what [`CLogicPort::GetOutput`] returns, as loading a saved simulation does, must call it too.

Driving and undriving are changes the ports must see:

- An undriven trace being driven takes the new level at once, and its other ports see a transition on the next tick
  ([`CSlewEvent::Update`]).  Logicim slews it up from the low output voltage, so driving low from undriven went
  unseen and driving high read low for a moment.
- [`CPort::ConnectLive`] wires a port while the simulation runs, as an editor does: the port sees the trace's
  level, and if it drives an undriven trace the trace's other ports see the new level too.  A trace that was
  already driven leaves them alone, so connecting makes no false clock edges.  It tells the ports what changed
  rather than firing every connection event, as `#!text FireConnectionEvents`, which it replaced, did.  Plain
  `Connect` is for building a circuit before it runs.
- [`CPort::Disconnect`] is the reverse: the port sees undriven, and if the trace is left undriven so do its other
  ports ([`CTrace::NotifyUndriven`]).  A drive of NaN, and a slew from a chip without power, notify the same way.
- Two strong drivers on a trace hold it at their average, which an input may read as neither level.  When one lets go
  the other ports are told of the level the other driver leaves it at, and so is the port that let go if it is
  bidirectional ([`CLogicPort::NotifyTraceChange`]).  Without this, a bus handed over while both drove left its inputs
  at what they had read before.
- A strong driver letting go of a pulled trace, or its pulls' level moving, sends it along an RC curve to its pulls'
  voltage, R their resistance in parallel and C the trace's capacitance (3pF unless set, [`CTrace::SetCapacitance`]; a
  pull given its net's capacitance, [`CPull::SetCapacitance`], sets it), and its logic ports are told as of a slew
  ([`CTrace::NotifyVoltageChanged`]): a 10k pull on 10pF crosses VIH 87ns after it is let go.  A driver taking a
  pulled trace slews from where the curve has got to, and ends it.  An input held only by supplies and pulls is read
  as its chip starts ([`CIntegratedCircuit::Reset`]): no slew will tell it.
  A chip that starts, or whose VCC steps, while an input is on such a curve works out again when it crosses
  ([`CLogicPort::FollowWeakCurve`]), as its thresholds have moved.
- [`CLogicPort::WriteImpedance`] drops the port's pending slews and drives after it, so the last write wins;
  Logicim lets an earlier write's slew drive the trace again.
- A chip whose input isn't known writes an output it can't work out with [`CLogicPort::WriteUnknown`].  The trace is as if
  undriven, but the port hasn't let go of it, which matters to a signal watch ([Signal watch](#signal-watch)).  A buffer
  passes an input on, or its inverse, with [`CLogicPort::WriteThrough`], which does so.
- An output can have a resistor in series ([`CLogicPort::SetSeriesResistance`]), and then drives its trace weakly through
  it.  It loses to an output on the trace itself, and drives the trace along an RC curve once that lets go.  Changed
  while the trace is still on a curve, it takes the trace back from where that has got to.
- A chip with no power slews forever (its slew time is the largest [`int64`]); such a slew drives nothing and its
  transition isn't worked out, where Logicim would never finish working it out.

### Switched traces

A bus switch joins two traces while it is on ([`CPort::Join`], from its port on one to its port on the other), and each
is then driven by what drives either.  Nothing is copied from one to the other: a trace asked for its voltage finds
every trace it is joined to, through any number of switches ([`CTrace::GetReached`]), and adds up the drives on all of
them ([`CTraceDrives`]).  So two traces can't hold each other at a level once what drove them has let go, and switches
joined in a ring are no special case.

A switch has two voltages.  It passes no more than one of them, whatever the far side is driven to: that is what an
input on 3.3V sees of a 5V signal.  Below the other it holds, and the far drive is as good as one on the trace itself.
From there up it only lifts the trace to what it passes, so a pull-up can take the trace higher.  Of several ways to a
trace the one that passes the most counts.  A trace on a supply is always at its supply's voltage, and passes nothing
on from the traces joined to it.

A port on any of them slewing, letting go or being connected, or a switch turning on or off, can move them all.  A
[`CTraceChange`] has each one's voltage from before the change, and tells the ports on those it moved.

## Signal watch

[`CSignalWatch`] watches a circuit as it runs for what its chips don't show and a real one suffers.  The timeline has it
([`CTimeline::SetSignalWatch`]), and the ports tell it as their outputs change and as their chips see their inputs do.

- Two outputs that drive a trace, or two traces joined by a switch, to levels more than 0.5V apart fight
  ([`SSignalFight`]).  How long is kept, however short, as a bus always changes hands within a fraction of a nanosecond
  of being let go of.  A fight that ends as a port lets go whose time to is only assumed is kept apart
  ([`CLogicPort::SetLetGoAssumed`]).
- A control that nothing drives or pulls for longer than its trace holds its level floats ([`SSignalFloat`]).  So does an
  input that nothing drives as its clock takes it in.  A chip says which of its pins are which
  ([`CIntegratedCircuit::GetChipInputs`], [`CChipInputs`]).

An input floats only if every output wired to it has let go of it.  One that drives but to what isn't known hasn't, nor
has one whose chip's enable isn't known.  An input with no output wired to it isn't told of: it does nothing else, so it
shows in the wiring.

Once a circuit has settled nothing more happens however long it is left, so what is still so then lasts
([`CSignalWatch::Settled`]).  What drives the circuit from outside is left out ([`CSignalWatch::LeaveOut`]).

### Setup, hold and pulse widths

The watch also tells of a chip's inputs that come too close together ([`SSignalTiming`]).  The simulation takes them in
all the same, where a real chip might not.

| Timing | Is |
|---|---|
| Setup | an input that changed too soon before its clock took it in, or a reset that ended too soon before a clock |
| Hold | an input that changes too soon after its clock took it in |
| Steady | an SRAM's address that changes during a write |
| Pulse | a clock, latch enable, reset or write that lasts for too short a time |

A chip says what it needs ([`CIntegratedCircuit::GetChipTimes`]), from the least times in its part's datasheet
([`FindPartTimes`]).  They are those from -40 to 85 degrees at the supply it has.  The view that makes a chip gives it
its part number ([`CIntegratedCircuit::SetPartNumber`]).  A memory has its own ([`SMemoryWriteTimes`]), as an LTC6903
does.  A time that was measured comes before a datasheet's, and only the W65C816S has any.  A chip whose part has no
times is listed ([`CSignalWatch::GetUntimed`]), not guessed at.

Changes are measured at the chip's pins, as it sees them.  Every delay on the way is the one the simulation has, a typical
one, where a real board's vary: a circuit that only just passes here may fail there.  An input that changes with its clock
is taken as changing after it.  One let go of keeps its level for the 10ns its trace holds it, and is there again once
something drives it.

What a circuit had settled to has been so for long enough for anything.  When a test drives several of the circuit's
inputs at once ([`CSignalWatch::Driven`]) how far apart they really come isn't known, so what is only too close then
is kept apart.

A chip none of whose outputs changed ([`CSignalWatch::HasSwitched`]) wasn't checked for much.

A 74HCT193's clocks must also be 20ns apart, which isn't checked.

## Supplies

A supply ([`CPowerSource`], its [`CPowerOutPort`]) is switched on and off ([`CPowerSource::Switch`]).  Switched on, it
rises from where it is to its voltage over its rise time, and switched off it falls to 0V the same way: a regulator
charging the rail's capacitors and the load discharging them.  It moves in steps of 0.1V ([`POWER_STEP_VOLTAGE`]),
each a [`CPowerStepEvent`] that tells the ports on its trace ([`CPort::TraceVoltageChanged`]): a chip's power port
tells the chip, which starts, writes again at its new VCC or stops; and a logic port tied to the rail tells its chip
when it reads another level.  Its voltage at a time is worked out from when it was last switched and the voltage it
had then.  With no rise time it switches at once, the next tick, and when the simulation starts it is on at its
voltage, as Logicim's was.  With a rise time it starts at 0V and rises, or stays off if it isn't on at start.

A supply fed by another, a regulator ([`CPowerSource::SetFeed`]), has two power in ports, In on its feed's rail and
GND on its ground's: it is on while its GND is at 0V and its In is at its voltage plus its dropout or above, and off
otherwise, so a regulator with nothing on its In or GND stays off.

A component still coming up from power on (a supply ramping, or a supervisor holding its power-on reset) says so
([`CCircuitComponent::IsPoweringUp`]), so an application can run the simulation flat out until nothing is
([`CCircuitSimulation::IsPoweringUp`]).

## Ideal and analog signals

The processors' pins don't hold traces: they hold a [`CLogicSignal`] for each signal and a [`CLogicBus`] for each
bus.  [`CMetaTrace`] and [`CMetaBus8`], [`CMetaBus16`] and [`CMetaBus32`] are ideal ones (a write is seen at once,
the timeline is ignored); [`CLogicPort`] and [`CLogicPortBus`] are analog.  So a processor runs the same code under
a meta processor and as a chip.  Pins that may be unconnected use the `#!text SafeWriteSignal` and
`#!text SafeReadSignal` macros ([`LogicSignal.h`]): an unconnected pin reads undriven.  The signal
classes have no W65 prefix: they belong to no processor.

## Circuits

A [`CCircuitSimulation`] is a circuit and the timeline it runs on, Logicim's `#!text CircuitSimulation` with its
`#!text Simulation` folded in.  It owns the [`CCircuit`], the [`CTimeline`], its [`CSubcircuitTopSimulation`] and a
[`CSubcircuitInstanceSimulation`] for each placed subcircuit.  [`CSubcircuitSimulations`] lists each circuit
simulation's subcircuit simulations without owning them.

The circuit holds its components and owns its traces.  A component ([`CCircuitComponent`]) is made in a
[`CSubcircuitSimulation`], through which it reaches the circuit and timeline:

- a chip, [`CIntegratedCircuit`], with its [`CPins`] (always VCC and GND, then its logic ports);
- a passive, [`CPassive`], which holds its own ports and does nothing while the simulation runs: [`CPowerSource`],
  [`CPull`] (a pull-up or pull-down), [`CPin`] (a circuit's input or output, a trace port per bit), [`CSplitter`] and
  [`CSubcircuitInstance`] (a subcircuit placed in a circuit, a list of trace ports per pin).

Circuits, components and pins are StandardLib objects, made with [`OTMalloc`] and kept by [`Ptr`]s: the circuit
simulation is kept under the root, the circuit by the simulation, the components by the circuit and the pins by
their chip.  They are transient ([`CCircuitSimulation`], [`CCircuit`], [`CCircuitComponent`] and [`CPins`] call
[`CBaseObject::Transient`] in their `Class`), so they are never saved as objects: a simulation is built again from
its circuit each run, and LogiCim saves a running simulation's state as XML.

Components are freed in batches in no particular order, so a component's `Free` only lets go of what it holds
itself; freeing a chip takes its events off the timeline and freeing its pins disconnects their ports.
The circuit is therefore freed before its simulation, which needs the timeline to outlive it.  To take a component
out of a running simulation, disconnect it and its ports ([`CCircuitComponent::DisconnectPorts`]) first, so the
ports on its traces see them go, then remove it from the circuit.

Things returned by pointer are allocated one by one ([`CArrayTemplatePtr`] and [`NewMalloc`]), never pointers into a
by-value array, which move on the next add: a test found such a pointer dangling.

## Chips

A chip responds to its inputs in `InputTransition`, schedules [`CTickEvent`]s for itself if it is clocked, and
keeps what it remembers in its own fields (Logicim keeps that in a separate state object).  A chip whose outputs
come from what it remembers drives them from it as soon as it starts, as a real part does from power up
([`CIntegratedCircuit::WriteOutputs`]); Logicim's only drive them when what they remember changes, so a flip-flop
fed back to itself never started.

A chip starts when its power comes and stops when it goes ([`CIntegratedCircuit::PowerChanged`]), however that
happens.  When the simulation starts only the powered chips start (the circuit resets its passives, the supplies among
them, first).  A VCC or GND wire connected or cut while it runs, or a supply switched or ramping, starts a chip (it
resets, then reads the inputs already at a level, [`CLogicPort::ReadTraceLevel`]) or stops it (its events dropped and
its outputs undriven).  When only its VCC moves, its ports write what they were told to write again at the new VCC and
read their traces at its new thresholds ([`CLogicPort::VccChanged`]).  An instrument, the oscilloscope, needs no power
([`CIntegratedCircuit::NeedsPower`]).  A chip with two supplies, a transceiver translating between 5V and 3.3V, has a
second VCC ([`CPins::AddSecondVcc`]) that powers the ports of its B side ([`CLogicPort::SetSupply`],
[`CGroupPins::UseSecondVcc`]): each side reads and drives at its own VCC, and the chip is powered only while both
are.  The controls are the first's, a 74LVC4245's VCC(A).  Logicim's power was there from the moment a supply was connected and no chip was
told it came or went: only its clock looked.

What a chip remembers as its power comes (a flip-flop's bit, a counter's count, a register, an SRAM) is the simulation's
power-up state ([`EPowerUpState`], [`CCircuitSimulation::SetPowerUpState`]): Zero, every bit low, as Logicim's (the
default); Random, each bit from the simulation's seed ([`CCircuitSimulation::SetPowerUpSeed`]), drawn again from it
each time the simulation starts so a run repeats; RandomInverted, each of those the other way round, so that between
the two every bit has come up both ways; or HalfSupply, not known, the chip's outputs at VCC/2
([`CLogicPort::WriteHalf`]), which reads as neither high nor low, until it is set, reset, loaded or clocked.  An input
reads VCC/2 as unsettled, so a flip-flop fed back to itself never starts with HalfSupply.  A chip that remembers
something saves it as XML with a saved simulation ([`CIntegratedCircuit::SaveXML`]).

Inputs that nothing drives are unknown.  A gate whose output an unknown input could decide stops driving, and the
unknown spreads; an input that already decides the output (a low into an AND or NAND, a high into an OR or NOR)
still drives it, and unsettled inputs, slewing between levels, are ignored ([`CAndLogic`]).  Logicim ignores
undriven inputs and keeps the output.  There is no per-family rule that a floating TTL input reads high.

| Chips | Are |
|---|---|
| [`CAndGate`], [`CNandGate`], [`COrGate`], [`CNorGate`], [`CXorGate`], [`CXnorGate`], [`CBuffer`], [`CInverter`] | Logicim's gates |
| [`CConstant`], [`CProbe`], [`CClockOscillator`], [`COscilloscope`] | a fixed value, inputs read from outside the simulation, a clock, sampled traces |
| [`CDTypeFlipFlop`], [`CCounter`] | Logicim's flip-flop and counter (a 74161, optionally with its synchronous load and, a 74163, its synchronous reset) |
| [`CGateArray`], [`CBusBuffer`], [`CBusTransceiver`], [`CLatchedTransceiver`], [`CRegister`], [`CFlipFlopArray`], [`CDecoder`], [`CMultiplexer`], [`CAdder`], [`CComparator`] | generic 74 series parts, groups of bits whose pins are a [`CGroupPins`] (a 74LVC16373 is two groups of an 8 bit latch; a 74LVC273 is a register with a master reset in place of its output enable; a 74LVC543 is a latched transceiver, a latch each way between two buses) |
| [`CUpDownCounter`], [`CRippleCounter`], [`CStorageRegister`], [`CFifo`] | a 74HCT193, a 74HCT4040, a 74HC590 or a 74LVC595, and a 74HCT40105 ([Counters and shift registers](#counters-and-shift-registers)) |
| [`CBusSwitch`] | field effect transistors that join traces both ways, a 74CBT3244 or a multiplexer of them ([Bus switches](#bus-switches)) |
| [`CContactSwitch`], [`CSwitchDebouncer`] | push buttons, power switches and DIP switches, and a MAX6816 ([Mechanical switches](#mechanical-switches)) |
| [`CPowerSwitch`], [`CSegmentDisplay`] | a BV1LB150FJ low side switch, and digits of seven or fourteen segments ([Displays](#displays)) |
| [`CMemoryChip`] | an SRAM or a flash of bytes, any size up to 24 address bits, with its datasheet's access and disable times ([Memories](#memories)) |
| [`CLTC6903`] | an oscillator whose frequency is set over its serial pins ([Oscillators](#oscillators)) |
| [`CSynchronousDRAM`] | an AS4C32M8SA, a synchronous DRAM of four banks ([Memories](#memories)) |
| [`CSDCard`] | an SD card on its SD bus, or its empty socket ([Memories](#memories)) |
| [`CProgrammableLogic`] | an ATF16V8, a GAL programmed from its JEDEC file ([Programmable logic](#programmable-logic)) |
| [`CW65C22Chip`], [`CTL16C550Chip`], [`CRealTimeClock`], [`CLineTransceiver`] | a W65C22S, a TL16C550D, a BQ4802LY and a MAX232E ([Peripherals](#peripherals)) |
| [`CResetSupervisor`] | a power-on reset supervisor, a DS1813: reset low while VCC is under its trip voltage and for its reset time after, or after a button pulls it low; its open drain reset has its own levels and pull-up ([`CResetSupervisorPins`]) |
| [`CW65C816Chip`], [`C65C64Chip`] | the processors |

### Counters and shift registers

These remember their bits as known or not ([`SKnownBits`]), so one bit of a shift register may be unknown and the next
known.  What isn't known is driven at VCC/2.  Counting an unknown count leaves it unknown: only a clear or a load ends
that.  A clock's first level is no edge ([`CClockEdge`]), so a counter whose clocks idle high doesn't count as it gets
power.

A clock can be told of twice in one rise, as when the inputs of the gate that drives it change one just after the other.
A chip that takes something in on a clock's edge asks a [`CClockEdge`], which gives the rise once, and never whether the
clock is high.

A [`CUpDownCounter`] is a 74HCT193, with a clock for each direction.  Each counts only while the other is high.  Its
carry and borrow are low for the low half of the last clock, so they clock the next counter.

A [`CRippleCounter`] is a 74HCT4040, each bit clocked by the one below falling, 8ns after it.  A count passes through
others on its way, 7 to 8 through 6, 4 and 0, and a gate that decodes the count sees them.  With 12 bits it isn't
settled for 88ns after the first changes.

A [`CStorageRegister`] is a 74LVC595 or a 74HC590: a shift register or a counter, and a register that stores its bits for
the outputs.  With the two clocks rising together, what's stored is what was there before them, as both datasheets say.

A [`CFifo`] is a 74HCT40105, sixteen words of four bits.  Each word moves on through empty places to the last, 24ns a
place.  Its datasheet gives only the greatest time for a word to cross an empty one, 400ns at 4.5V, and for a space to
cross a full one, 500ns; 24ns a place is 360ns, within both.  Two in a row need no other parts, each one's ready pins
the other's shift pins.

A real chip has a delay for each path, and here it has one ([Voltages and logic
families](#voltages-and-logic-families)): from the clock to the outputs, except the FIFO's, which is to its ready pins.
The 74HCT40105's outputs, 35ns after SO falls, are at 18ns.  How close its inputs come changes
nothing: the [signal watch](#setup-hold-and-pulse-widths) checks that.

### Bus switches

A [`CBusSwitch`] is groups of switches with an enable each or one for them all, joining A pins to B pins (a 74CBT3244), or
with a select, joining one pin to the one of several it chooses (a 74CBT3257, a PI3B3251, a QS3253): see
[Switched traces](#switched-traces).  It turns on, off and to another input at its datasheet's times.  An enable or a
select that nothing drives, or no power, is off.

What it passes is its family's VOH in PropagationTimes.csv, and it holds below that.  A level translator (an LSF0204)
lets go at its VIH instead, a high on one side leaving the other to its pull-up, which is how it translates to the
higher supply.  Two things a real one does aren't simulated: the 0.25ns or so its resistance takes to charge the far
side, and the voltage across that resistance when much current flows.

### Mechanical switches

A [`CContactSwitch`] is a push button, a power switch or a DIP switch: contacts that each join two traces while they
are closed, at any voltage and either way, as a bus switch does ([Switched traces](#switched-traces)).  Nothing in the
circuit works it.  A test, or someone using LogiCim, calls [`CContactSwitch::SetClosed`].  Its contacts don't bounce.

A [`CSwitchDebouncer`] is a MAX6816.  Its output is its input once that has been the same for the debounce time, 50ms,
which can be set shorter for a simulation.  It has an internal pull-up, so an open switch is high.  Under its lockout
voltage its output follows its input, so it comes up as the switch is.

### Displays

A [`CSegmentDisplay`] is digits of seven or fourteen segments, each a light emitting diode, with a common cathode or a
common anode.  A segment is lit while its diode has 1.5V or more the right way round.  The current and the brightness
aren't worked out.  A display wired for the other polarity shows nothing.

A [`CPowerSwitch`] is a BV1LB150FJ, the transistor that switches a display's common cathode to ground.  It joins its
drain to its source while its input is high, 80us after the input changes, the datasheet's longest.  It has no
supply.  An input that nothing drives is low, as the part has a pull-down.

### Oscillators

A [`CClockOscillator`] may have an enable, high to run, which reads as high when nothing drives it, as an oscillator's
own pull-up makes it.  Disabled, its outputs are high impedance and it ticks on, so it is in step when it's enabled again.
An LFSPXO020733's datasheet says it is high impedance.  For the XLH it is an assumption, as its datasheet says only that
the output is disabled.

An [`CLTC6903`] is an LTC6903: sixteen bits shifted in while SEN is low set its frequency, 1kHz to 68MHz, and which of
CLK and its opposite run.  It powers up at 1.039kHz with both running.  A new frequency starts at once, where a real
one takes up to 100us to settle.  Neither oscillator takes any time to start with its supply.

### Memories

A [`CMemoryChip`] is an address, active low chip, output and write enables, and eight data pins that go both ways.  It
drives the byte at its address while the chip and output enables are low and the write enable isn't.  A family's one
enable time can't say when: a memory's data is valid at the latest of the address access, chip enable access and output
enable access times, each from its own pin's last change ([`SMemoryChipTimes`]).  So the chip works that out at each
change and schedules one tick for it, less what its outputs take to drive.  A change before then moves the tick, so an
address held for less than the access time never gives its data; until the tick the old data stays, which is longer than
a real part holds it.  Letting go is the same with the disable times, the first of them to be up.

A transition that leaves a role's pins at the levels they had isn't a change, and no time is counted from it
([`CMemoryChip::InputTransition`]).  A slew that another replaced still gives its transition, so a bus that is let go
and driven again at the same levels has them long after; counted, they started an access again in its middle.

An SRAM takes the data on its bus for as long as the chip and write enables are low, so an address that moves in the
middle of a write is written at each address on the way.  It powers up as the simulation says ([Chips](#chips));
random bytes all come from one 32 bit draw, so a saved simulation needs only that seed and the bytes written since.  A
flash keeps its contents, `#!text $FF` where it was given none.  Programming and erasing aren't simulated: a write to a
flash changes nothing and is counted ([`CMemoryChip::GetIgnoredWrites`]).  What a write needs
([`SMemoryWriteTimes`]) changes nothing either; the [signal watch](#setup-hold-and-pulse-widths) checks it.

A [`CSynchronousDRAM`] takes a command at each rise of its clock, and gives what it reads its CAS latency's clocks later.
It enforces what a controller must do: its mode set before anything is read or written, a row activated first, one row
open in a bank, and the least times between commands.  A command that breaks one of these does nothing and is counted
([`CSynchronousDRAM::GetIgnoredCommands`]), where a real one may do anything.  Only rows that have been written take
memory; the rest are worked out from one power-up draw.  Its rows never fade, so refreshing them changes nothing.

A [`CSDCard`] is a socket, empty until it's given a card's bytes ([`CSDCard::SetContents`]).  It answers what a host
needs to find a high capacity card, choose it, and read and write its sectors on one data line or four, with the CRCs
each needs.  Its SPI bus and high speed aren't modelled.  How many clocks it takes to answer or to find a sector is only the model's,
where a real card's differ.  Its command and data pins go both ways, so the
[signal watch](#setup-hold-and-pulse-widths) checks an input's times only while its chip isn't driving it.

### Programmable logic

A [`CProgrammableLogic`] is a 16V8: eight cells, each the or of up to eight products.  Its program is a JEDEC file
([`CJedecFile`]), whose fuse count and checksum are checked, and whose last fuses choose what its cells are: outputs
that always drive, outputs with an enable product each, or registers.  Its CUPL source isn't needed.  Without a program it
drives nothing.  The ATF16V8BQL-15's times come from its datasheet, but for its outputs' time to let go, taken as the time
they take to drive.

### Peripherals

These have their datasheets' times at the outputs, not their family's ([`CGroupPins::SetOutputDelay`]).

| Chip | Has | Hasn't |
|---|---|---|
| [`CW65C22Chip`] | both ports with their latches and handshakes, both timers, the shift register's seven modes, an IRQ that always drives | |
| [`CTL16C550Chip`] | both FIFOs, each bit sent and received on its pins, parity, framing, break and overrun errors, the time out, automatic flow control, loop back, both ready pins | the crystal oscillator; XIN needs a clock |
| [`CRealTimeClock`] | the registers, the time with its alarm and periodic interrupts, the write protection after power up | the watchdog, daylight saving, the power fail interrupt, the battery |
| [`CLineTransceiver`] | lines of +7V and -7V that slew as slowly as a loaded one, receivers with their own thresholds and a 5k resistor to ground | the charge pump and its capacitors |

A W65C22S's pins have bus holders, not pull-ups: a pin that nothing drives reads as it last was.  A timer's flag shows as
PHI2 rises, 1.5 cycles after the count that a write starts.

A BQ4802LY ignores writes for 330ms after its supply is good, its datasheet's typical time.  A simulation of a board can
give it a shorter one ([`CRealTimeClock::SetProtectTime`]).  Its crystal is taken as running, with no part for it.  It
starts at midnight on Saturday 1 January 2000, and counts a tick each second.

### Processors as chips

[`CW65C816Chip`] and [`C65C64Chip`] own the processor and the pins it drives ([`CW65C816Pins`], [`C65C64Pins`]),
wired to the chip's [`CLogicPort`]s and [`CLogicPortBus`]es, and pass every input transition to the processor,
which acts on PHI2's edges as it does under a meta processor.  The chip's pin names are the simulator's signals,
not the 65C64 spreadsheet's pinout.  On analog traces the processors must let go of the data bus, which ideal
traces never needed ([`CW65CPins::ReleaseData`], [`C65C64Pins::ReleaseData`]): the W65C816S when PHI2 rises in a
read cycle, as the bank address was on the data pins while PHI2 was low, and the 65C64 when PHI2 falls after a
write.

The W65C816S's outputs have times of their own ([`CLogicPort::SetOutputDelay`]), as its datasheet's are very
conservative: it gives 30ns at 5V for an address that was measured at 10ns.  Its family's rows give its levels, and an
LVC output's slew.

| W65C816S | 5V | 3.3V |
|---|---|---|
| Address and control outputs, from PHI2 falling | 10ns, measured | 40ns |
| Bank on the data pins, from PHI2 falling | 12ns, measured | 40ns |
| Write data, from PHI2 rising | 12ns, taken as the bank's | 40ns |
| The bank let go in a read, from PHI2 rising | 12ns, taken as the bank's | 40ns, taken as the bank's |
| Address, data and RWB on or off, from BE | about 1ns, measured | 30ns |
| Read data's setup, before PHI2 falls | none, measured | none |
| Read data's hold, after PHI2 falls | about 1ns, measured, checked by the signal watch | not known |

Data that is let go as PHI2 falls, by the edge itself, is still read: a trace's capacitance holds what it was at, for
10ns here ([`CTrace::GetHeldVoltage`], [`CLogicPortBus::ReadHeld`]).  What a register, counter, flip-flop, latch or
memory takes at its clock or at the end of a write is read the same way ([`CGroupPins::ReadHeldBits`],
[`CGroupPins::ReadKnownBits`]).  Every other input, clocks and enables among them, reads undriven at once.

The 5V times are used from 4.5V up.  The 3.3V ones are the datasheet's greatest, not measured.  BE's time is hard to
measure: a fairly strong pull resistor moves the voltage as soon as the processor lets go.

BE low turns the address, data and RWB pins off, whatever PHI2 does, and high turns them on again with what the cycle
has on them by then ([`CW65CCore::BusEnableChanged`]).  The other outputs always drive.  Turned on just after PHI2 falls,
the address is out when it would have been without BE, and nothing is driven before it, where a real one drives the last
address.  A BE that nothing drives changes nothing.  The 65C64 has its family's times.

Stopped by STP, a W65C816S keeps its last cycle on the bus with the data pins let go, as its datasheet says, until it's
reset.  Waiting in WAI it goes on putting the bank on the data pins while PHI2 is low, and lets go of them while it's
high ([`CW65CCore::MultiplexData`]).

## Datasheets

[`FindPartDatasheet`] gives what a part's datasheet says of it, by the start of its part number: its pins by number, and
the voltages it works at ([`SPartVoltages`]).  The table is for checking schematics, so each row was read from the
datasheet in `HCP65/Datasheets` and none from a symbol.  A part whose datasheet isn't there has no row.  A pin that the
datasheet only numbers has its number for a name.

The simulation's chips don't use it.  Their pins have roles, not numbers, and their levels are their family's
([Voltages and logic families](#voltages-and-logic-families)), as are those of a 74 series part here.

## LogiCim

LogiCim (a separate repository) is the C++ version of Logicim's application.  Its LogicimLib draws and edits
circuits on SupportLib's geometry maps and makes these classes from its views: each view makes its component in a
circuit simulation, a whole 74 series part is simulated as one generic chip, and a running simulation's state (the
timeline's times, each chip's state and its pending events) is saved and loaded as XML.  Interface code belongs
there, not here: MicroprocessorLib depends only on BaseLib and StandardLib.

## RC curves, RC elements and comparators

A slew can be an RC curve rather than a straight line ([`CPortOutput`], [`CLogicPort::WriteCurve`]): a capacitor
charging towards its end voltage, V(t) = Vend + (Vstart - Vend) e^(-t / RC).  It never quite arrives, so it slews for
five time constants and the drive at its end takes it the last step.  An input on its trace crosses its threshold at
t = RC ln((Vstart - Vend) / (Vthreshold - Vend)) ([`CPortOutput::CalculateTimeAtVoltage`]).  A new curve starts from
where the last one has got to, so a pulse shorter than the time to an input's threshold turns the curve back before it
gets there: the transition pending for the first curve then reads the level the input still has, and nothing changes.
That is the glitch filtering of the boards' RC filters.

- An RC element ([`CRCFilter`]) is a resistor from its input to its output and a capacitor from its output to ground.
  Its input follows the voltage the driving trace is going to ([`CAnalogInPort`]: a slew is told half way along it),
  and its output curves towards it, at a rising and a falling time constant (a diode across the resistor makes one of
  them short).  With its input undriven its output holds.  It is passive: it needs no power.
- An analog comparator ([`CAnalogComparator`], a MAX9010) drives its output high while IN+ is above IN-.  Its inputs
  read voltages, not levels ([`CAnalogComparatorInPort`]): a slewing input is a transition where it passes the other
  input's voltage, by the MAX9010's 1mV offset.  The other input moving at the same time isn't followed.  Its output
  is the MAX9010's: 0.3V and 3.3V, 5ns.

## Tests

| Test | Covers |
|---|---|
| [`TestMicroprocessorLib/TestTimeline.cpp`] | adding, ordering, removing during a run, ownership, a thousand event stress with the tree checked |
| [`TestMicroprocessorLib/TestVoltageConfiguration.cpp`] | configurations, families and interpolation, loading the CSV |
| [`TestMicroprocessorLib/TestLogicPort.cpp`] | slews, drives and transitions with times worked out by hand |
| [`TestMicroprocessorLib/TestPassive.cpp`] | power sources, pins, splitters, subcircuit instances and simulations |
| [`TestMicroprocessorLib/TestStandardIntegratedCircuits.cpp`] | truth tables, gates made of NANDs, a 4 bit ripple adder over all 256 sums, latches, flip-flops and counters on LVC at 3.3V, live wiring |
| [`TestMicroprocessorLib/TestGroupIntegratedCircuits.cpp`] | the generic 74 series parts |
| [`TestMicroprocessorLib/TestBusSwitch.cpp`] | a switch driven from each side, the most it passes, against pulls, its times, a multiplexer, switches in a ring, a translator, its power, its saved state |
| [`TestMicroprocessorLib/TestContactSwitch.cpp`] | contacts closing and opening against pulls and a supply, their saved state, a debouncer's time and a bounce, a power switch's time, displays with each polarity |
| [`TestMicroprocessorLib/TestClockedChips.cpp`] | the 74HCT193's datasheet's sequence, the 74HCT4040's counts on its way from 7 to 8, storing with clocks apart and tied, bits not known, a FIFO filled, emptied, reset and two in a row, saved states, the parts' delays |
| [`TestMicroprocessorLib/TestMemoryChip.cpp`] | a flash's contents and ignored writes, each access and disable time measured from its pin, a transition that changes no level, an SRAM's writes, its power-up states, its saved state |
| [`TestMicroprocessorLib/TestLTC6903.cpp`] | its register shifted in, its frequencies against its datasheet's formula, its outputs' choices and enable, its saved state |
| [`TestMicroprocessorLib/TestProgrammableLogic.cpp`] | JEDEC files read and refused, the LED displays' own program over its sixteen digits, enable products, registers that count |
| [`TestMicroprocessorLib/TestLineTransceiver.cpp`] | the lines' voltages, a receiver with nothing on it, two joined line to line |
| [`TestMicroprocessorLib/TestRealTimeClock.cpp`] | the write protection, access times, a century's end in 12 and 24 hours, leap years, both interrupts, its saved state |
| [`TestMicroprocessorLib/TestW65C22Chip.cpp`] | its ports held and driven, its times, both timers to the cycle, both handshakes, bytes shifted out and in, its saved state |
| [`TestMicroprocessorLib/TestTL16C550Chip.cpp`] | its registers after reset, its baud rate, a frame bit by bit, sixteen characters sent to itself, each error, flow control, loop back, its saved state |
| [`TestMicroprocessorLib/TestSynchronousDRAM.cpp`] | bursts at both latencies, masks, a stopped clock, each command it isn't ready for, its saved state |
| [`TestMicroprocessorLib/TestPartDatasheets.cpp`] | parts found by their numbers, and not by the start of a longer one; every pinout has as many pins as a package has; levels that are a fraction of the supply |
| [`TestMicroprocessorLib/TestPower.cpp`] | supplies switching and ramping, regulators, chips starting and stopping with their power, the power-up states, the DS1813, a supply's trace that outputs fight |
| [`TestMicroprocessorLib/TestPull.cpp`] | pulls holding, dividing and losing to a strong driver, an open drain's pull-up, a pull on a ramping rail, a released line's curve crossing VIH at the time worked out by hand |
| [`TestMicroprocessorLib/TestRCFilter.cpp`] | RC curves crossing thresholds at times worked out by hand, a short pulse filtered out, the diode's fast direction, holding, the comparator against a fixed voltage, a Schmitt part's thresholds |
| [`TestMicroprocessorLib/TestSignalWatch.cpp`] | outputs that fight, for how long, through a switch, a resistor and with a supply; controls and taken inputs that float, and those that only aren't known; what lasts once a circuit has settled |
| [`TestMicroprocessorLib/TestProcessorChips.cpp`] | the same program on a meta processor and on a chip with a test RAM: registers and memory must match (the W65C816S's fails without releasing the data bus); the W65C816S's times at 5V and 3.3V, BE, and data let go as it's read |

The test circuits are built on a board in [`TestMicroprocessorLib/TestCircuitBoard.h`].

## Not done

- Logicim's user interface parts (voltage colours, oscilloscope colours, the bidirectional port map, the editor's
  ports and traces, checking subcircuit simulations against the editor's views), which are LogiCim's if anywhere.
- A pulled trace's curve in progress isn't in the state LogiCim saves as XML: loaded, the trace is at its pulls'
  voltage at once, though its readers' pending transitions still come.
- A W65C02S chip.
