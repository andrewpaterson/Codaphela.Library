# Makes the extended modules that TestXMPlayer reads.  Run from this directory:
#
#   python3 MakeXM.py
#
# Every module (including the tune) is original and made here, so there is no
# licence to worry about.  The rows are documented with what the tests expect.
# Periods are linear unless noted: C-4 (note 49) is 4608, a semitone 64 and a
# 1xx or 2xx step 4.  44100 Hz at 125 BPM is 882 frames a tick.

import math
import random
import struct


NOTES = ['C-', 'C#', 'D-', 'D#', 'E-', 'F-', 'F#', 'G-', 'G#', 'A-', 'A#', 'B-']
OFF = 97


def note(name):
	"""'C-4' is 49, C-0 is 1."""
	return NOTES.index(name[0:2]) + 12 * int(name[2]) + 1


class Sample:
	def __init__(self, name, frames, bits=8, volume=64, finetune=0, pan=128, relative=0, loop=0, loopStart=0, loopLength=0, adpcm=False):
		self.name = name
		self.frames = list(frames)		# Signed values of the sample's width.
		self.bits = bits
		self.volume = volume
		self.finetune = finetune
		self.pan = pan
		self.relative = relative
		self.loop = loop				# 0 none, 1 forwards, 2 ping-pong.
		self.loopStart = loopStart		# Frames.
		self.loopLength = loopLength
		self.adpcm = adpcm

	def header(self):
		width = 2 if self.bits == 16 else 1
		kind = self.loop | (0x10 if self.bits == 16 else 0)
		return struct.pack('<IIIBbBBbB', len(self.frames) * width, self.loopStart * width, self.loopLength * width, self.volume,
						   self.finetune, kind, self.pan, self.relative, 0xAD if self.adpcm else 0) + self.name.encode('ascii')[:22].ljust(22, b'\0')

	def data(self):
		out = bytearray()
		if self.adpcm:
			# ModPlug's 4 bit ADPCM: a table of 16 deltas, then a nybble a frame, the low nybble first.
			table = [0, 1, 2, 4, 8, 16, 32, 64, -1, -2, -4, -8, -16, -32, -48, -64]
			out += bytes(t & 0xFF for t in table)
			value = 0
			nybbles = []
			for f in self.frames:
				best = min(range(16), key=lambda i: abs(((value + table[i] + 128) & 0xFF) - 128 - f))
				nybbles.append(best)
				value = ((value + table[best] + 128) & 0xFF) - 128
			if len(nybbles) % 2:
				nybbles.append(0)
			out += bytes(nybbles[i] | (nybbles[i + 1] << 4) for i in range(0, len(nybbles), 2))
			return bytes(out)
		previous = 0
		for f in self.frames:
			if self.bits == 16:
				out += struct.pack('<H', (f - previous) & 0xFFFF)
			else:
				out.append((f - previous) & 0xFF)
			previous = f
		return bytes(out)


class Envelope:
	def __init__(self, points=(), sustain=None, loop=None):
		self.points = list(points)		# (tick, value 0 to 64)
		self.sustain = sustain			# A point.
		self.loop = loop				# (first point, last point)

	def flags(self):
		if not self.points:
			return 0
		return 1 | (2 if self.sustain is not None else 0) | (4 if self.loop is not None else 0)


class Instrument:
	def __init__(self, name, samples=(), sampleMap=None, volume=None, pan=None, vibrato=(0, 0, 0, 0), fadeout=0):
		self.name = name
		self.samples = list(samples)
		self.sampleMap = sampleMap or [0] * 96
		self.volume = volume or Envelope()
		self.pan = pan or Envelope()
		self.vibrato = vibrato			# (type, sweep, depth, rate)
		self.fadeout = fadeout

	def write(self):
		if not self.samples:
			return struct.pack('<I', 29) + self.name.encode('ascii')[:22].ljust(22, b'\0') + struct.pack('<BH', 0, 0)
		out = struct.pack('<I', 263) + self.name.encode('ascii')[:22].ljust(22, b'\0') + struct.pack('<BHI', 0, len(self.samples), 40)
		out += bytes(self.sampleMap)
		for envelope in (self.volume, self.pan):
			points = envelope.points + [(0, 0)] * (12 - len(envelope.points))
			for tick, value in points:
				out += struct.pack('<HH', tick, value)
		out += bytes([len(self.volume.points), len(self.pan.points)])
		for envelope in (self.volume, self.pan):
			out += bytes([envelope.sustain or 0, (envelope.loop or (0, 0))[0], (envelope.loop or (0, 0))[1]])
		out += bytes([self.volume.flags(), self.pan.flags()])
		out += bytes(self.vibrato) + struct.pack('<H', self.fadeout) + bytes(22)
		for s in self.samples:
			out += s.header()
		for s in self.samples:
			out += s.data()
		return out


def cell(n=0, instrument=0, volume=0, effect=0, param=0):
	return (note(n) if isinstance(n, str) else n, instrument, volume, effect, param)


def pack(cells):
	"""FastTracker 2's packing: a cell with every field written plain, otherwise a byte of flags and the fields set."""
	out = bytearray()
	for c in cells:
		if all(c):
			out += bytes(c)
		else:
			flags = 0x80 | sum(1 << i for i in range(5) if c[i])
			out.append(flags)
			out += bytes(v for v in c if v)
	return bytes(out)


def module(title, instruments, orders, patterns, channels=2, linear=True, speed=6, tempo=125, restart=0, version=0x0104):
	"""patterns[p] is (rows, {row: {channel: cell}})."""
	out = b'Extended Module: ' + title.encode('ascii')[:20].ljust(20, b' ') + b'\x1a' + b'MakeXM.py'.ljust(20, b' ')
	out += struct.pack('<HIHHHHHHHH', version, 276, len(orders), restart, channels, len(patterns), len(instruments), 1 if linear else 0, speed, tempo)
	out += bytes(orders).ljust(256, b'\0')
	for rows, cells in patterns:
		data = pack([cells.get(r, {}).get(c, (0, 0, 0, 0, 0)) for r in range(rows) for c in range(channels)])
		if not cells:
			data = b''
		out += struct.pack('<IBHH', 9, 0, rows, len(data)) + data
	for i in instruments:
		out += i.write()
	return out


def write(name, data):
	with open(name, 'wb') as f:
		f.write(data)


def square(length, high=64):
	return [high if i < length // 2 else -high for i in range(length)]


def ramp(length, bits=8):
	top = 32768 if bits == 16 else 128
	return [i * 2 * top // length - top for i in range(length)]


def squareInstrument(name='Square', **kwargs):
	return Instrument(name, [Sample('Square', square(32), loop=1, loopStart=0, loopLength=32)], **kwargs)


# One looped square wave note on channel 0 at C-4, nothing else.  64 rows of 6 ticks.
def makeBasic():
	write('Basic.xm', module('Basic', [squareInstrument()], [0], [(64, {0: {0: cell('C-4', 1)}})]))
	write('Amiga.xm', module('Amiga', [squareInstrument()], [0], [(64, {0: {0: cell('C-4', 1)}})], linear=False))


# Effects on channel 0 (instrument 1 a looped square, 2 a 512 frame ramp) unless noted; speed 6 until row 20.
#   0  C-4 i1 v30		volume 32, period 4608
#   1  A04				volume slides down 4 a tick: 28 24 20 16 12
#   2  102				period down 8 a tick: 4600 ... 4568
#   3  203				period up 12 a tick: 4580 ... 4628
#   4  D-4 304			tone portamento to 4480 by 16: 4612 4596 4580 4564 4548
#   5  300				continues: 4532 4516 4500 4484 4480
#   6  047				arpeggio, FastTracker 2's order: tick 1 +7 semitones (4032), tick 2 +4 (4224), tick 3 4480 ...
#   7  E13				fine slide up 3 on tick 0: 4468
#   8  448				vibrato speed 4 depth 8: the period stays 4468
#   9  v1C 748			volume 12, tremolo
#  10  EC3				volume cut on tick 3
#  11  C-4 i1 ED2		the note, its volume (64) and period (4608) on tick 2
#  12  R03				the note again on ticks 3 (position back to 0)
#  13  C-4 i2 901		sample offset 256
#  14  F03, ch1 840		speed 3, channel 1 pan $40
#  15  FFA				tempo 250: 441 frames a tick
#  16  G20				global volume 32
#  17  H02				global volume slides down 2 a tick: 30 28
#  18  X12				extra fine slide up 2 on tick 0: 4606
#  19  v62				volume column slide down 2 a tick on 64: 62 60
#  20  v93, ch1 vE4		fine volume up 3 on tick 0 (63); channel 1 pan slides right 4 a tick: $44 $48
#  21  vC4				pan $40
#  22  EE2				pattern delay: the row lasts 3 x 3 ticks
#  23  E60				pattern loop start
#  24  E62				loop twice: rows 23 24 23 24 23 24
#  25  D05				break to the next order, row 5
# Pattern 1 (order 1), 64 rows:
#   5  B00				jump to order 0 row 0, which was played: the song ends
def makeEffects():
	instruments = [squareInstrument(), Instrument('Ramp', [Sample('Ramp', ramp(512))])]
	p0 = {
		0: {0: cell('C-4', 1, 0x30)},
		1: {0: cell(effect=0xA, param=0x04)},
		2: {0: cell(effect=0x1, param=0x02)},
		3: {0: cell(effect=0x2, param=0x03)},
		4: {0: cell('D-4', effect=0x3, param=0x04)},
		5: {0: cell(effect=0x3, param=0x00)},
		6: {0: cell(effect=0x0, param=0x47)},
		7: {0: cell(effect=0xE, param=0x13)},
		8: {0: cell(effect=0x4, param=0x48)},
		9: {0: cell(volume=0x1C, effect=0x7, param=0x48)},
		10: {0: cell(effect=0xE, param=0xC3)},
		11: {0: cell('C-4', 1, effect=0xE, param=0xD2)},
		12: {0: cell(effect=0x1B, param=0x03)},
		13: {0: cell('C-4', 2, effect=0x9, param=0x01)},
		14: {0: cell(effect=0xF, param=0x03), 1: cell(effect=0x8, param=0x40)},
		15: {0: cell(effect=0xF, param=0xFA)},
		16: {0: cell(effect=0x10, param=0x20)},
		17: {0: cell(effect=0x11, param=0x02)},
		18: {0: cell(effect=0x21, param=0x12)},
		19: {0: cell(volume=0x62)},
		20: {0: cell(volume=0x93), 1: cell(volume=0xE4)},
		21: {0: cell(volume=0xC4)},
		22: {0: cell(effect=0xE, param=0xE2)},
		23: {0: cell(effect=0xE, param=0x60)},
		24: {0: cell(effect=0xE, param=0x62)},
		25: {0: cell(effect=0xD, param=0x05)},
	}
	p1 = {5: {0: cell(effect=0xB, param=0x00)}}
	write('Effects.xm', module('Effects', instruments, [0, 1], [(64, p0), (64, p1)]))


# Instruments.  Instrument 1 has two samples: an 8 bit square for notes below C-4, a 16 bit ping-pong ramp from C-4 up.  Its
# volume envelope rises 0 to 64 over 4 ticks, falls to 32 at tick 8 (the sustain point, 2) and loops between ticks 8 and
# 16 (points 2 and 3) after a key off; its pan envelope swings right; fadeout 4096 (8 ticks); auto vibrato depth 8 rate 16.
# Instrument 2 is a 4 bit ADPCM square an octave up (relative note 12), finetune 16, panned left.
# Instrument 3 has no samples.  Pattern 1 (order 1, never reached) is empty, 32 rows.
#   0  C-3 i1			sample 0
#   2  C-5 i1			sample 1
#   4  ===				key off: the envelope leaves its sustain, the fadeout starts
#  12  C-4 i2			sample 2: C-5's period an eighth of a semitone up (3832), pan 0
#  13  C-4 i3			no sample: the note is cut
#  14  C-4 i1 L08		the volume envelope at tick 8 (on the sustain point)
#  15  K02				key off on tick 2
#  16  F00				the end
def makeInstruments():
	volume = Envelope([(0, 0), (4, 64), (8, 32), (16, 48)], sustain=2, loop=(2, 3))
	pan = Envelope([(0, 32), (10, 64)])
	sampleMap = [0] * 48 + [1] * 48
	one = Instrument('Two samples', [Sample('Square', square(32), loop=1, loopLength=32),
									 Sample('Ramp', ramp(256, 16), bits=16, loop=2, loopStart=128, loopLength=128)],
					 sampleMap, volume, pan, (0, 0, 8, 16), 4096)
	two = Instrument('ADPCM', [Sample('ADPCM', square(32, 60), finetune=16, pan=0, relative=12, loop=1, loopLength=32, adpcm=True)])
	three = Instrument('Empty')
	p0 = {
		0: {0: cell('C-3', 1)},
		2: {0: cell('C-5', 1)},
		4: {0: cell(OFF)},
		12: {0: cell('C-4', 2)},
		13: {0: cell('C-4', 3)},
		14: {0: cell('C-4', 1, effect=0x15, param=0x08)},
		15: {0: cell(effect=0x14, param=0x02)},
		16: {0: cell(effect=0xF, param=0x00)},
	}
	write('Instruments.xm', module('Instruments', [one, two, three], [0, 1], [(64, p0), (32, {})]))


def makeBad():
	good = module('Bad', [squareInstrument()], [0], [(64, {0: {0: cell('C-4', 1)}})])
	write('Truncated.xm', good[:300])
	write('Version.xm', module('Version', [squareInstrument()], [0], [(64, {})], version=0x0103))
	write('Garbage.xm', bytes(random.Random(1).randrange(256) for _ in range(3000)))


makeBasic()
makeEffects()
makeInstruments()
makeBad()


# An original tune: E minor, Em C D B7, 140 BPM, speed 6.  Channel 0 drums, 1 bass, 2 lead (an instrument with a volume
# envelope, a key off and fadeout, auto vibrato and portamento), 3 pad (a pan envelope loop, ping-pong 16 bit).
def synth(length, f, decay=None, bits=8):
	top = 32767 if bits == 16 else 127
	data = []
	for i in range(length):
		v = f(i)
		if decay:
			v *= math.exp(-i / decay)
		data.append(int(max(-top - 1, min(top, round(v * top)))))
	return data


def makeTune():
	rnd = random.Random(2003)
	rate = 8363.0
	kickPhase = [0.0]

	def kick(i):
		t = i / rate
		kickPhase[0] += 2 * math.pi * (45 + 120 * math.exp(-t * 28)) / rate
		return math.sin(kickPhase[0])

	drums = Instrument('Drums', [
		Sample('Kick', synth(2000, kick, decay=500)),
		Sample('Snare', synth(1800, lambda i: 0.7 * rnd.uniform(-1, 1) + 0.3 * math.sin(2 * math.pi * 180 * i / rate), decay=400), volume=50),
		Sample('Hat', synth(600, lambda i: rnd.uniform(-1, 1), decay=100), volume=28, pan=176)],
		[0] * 60 + [1] * 12 + [2] * 24)
	bass = Instrument('Bass', [Sample('Saw', synth(64, lambda i: 1.0 - 2.0 * i / 64), volume=52, loop=1, loopLength=64, relative=-12)],
					  volume=Envelope([(0, 64), (6, 44), (20, 36)], sustain=2), fadeout=2048)
	lead = Instrument('Lead', [Sample('Pulse', synth(32, lambda i: 0.7 if i < 10 else -0.7), volume=40, loop=1, loopLength=32)],
					  volume=Envelope([(0, 20), (3, 64), (10, 48), (30, 40)], sustain=3), vibrato=(0, 12, 6, 20), fadeout=1024)
	pad = Instrument('Pad', [Sample('Tri', synth(512, lambda i: 1.0 - 4.0 * abs(i / 512 - 0.5), bits=16), bits=16, volume=30,
							 loop=2, loopStart=0, loopLength=512, relative=-24)],
					 volume=Envelope([(0, 0), (24, 64)]), pan=Envelope([(0, 16), (32, 48), (64, 16)], loop=(0, 2)), fadeout=512)
	KICK, SNARE, HAT = 'C-4', 'C-5', 'C-6'
	chords = [('E-3', 'E-4', 0x37), ('C-3', 'C-4', 0x47), ('D-3', 'D-4', 0x47), ('B-2', 'B-3', 0x47)]

	def rhythm(p):
		for bar in range(4):
			b = bar * 16
			for r, s in ((0, KICK), (4, SNARE), (8, KICK), (10, KICK), (12, SNARE)):
				p.setdefault(b + r, {})[0] = cell(s, 1)
			for r in (2, 6, 14):
				p.setdefault(b + r, {})[0] = cell(HAT, 1, 0x30)
		return p

	def backing(p, arpeggio=False):
		for bar, (root, chord, arp) in enumerate(chords):
			b = bar * 16
			for r in range(0, 16, 2):
				p.setdefault(b + r, {})[1] = cell(root if r % 4 == 0 else root[:2] + str(int(root[2]) + 1), 2)
			p.setdefault(b, {})[3] = cell(chord, 4, 0, 0, arp if arpeggio else 0)
			if arpeggio:
				for r in range(1, 16):
					p.setdefault(b + r, {})[3] = cell(effect=0, param=arp)
		return p

	def leadLine(p, melody):
		for row, n, length in melody:
			p.setdefault(row, {})[2] = cell(n, 3, 0, 0x3 if length == 3 else 0, 0x20 if length == 3 else 0)
			if length >= 4:
				p.setdefault(row + length - 1, {})[2] = cell(OFF)
		return p

	melody = [(0, 'B-4', 6), (6, 'A-4', 2), (8, 'G-4', 4), (12, 'F#4', 4),
			  (16, 'E-4', 6), (22, 'G-4', 2), (24, 'C-5', 8),
			  (32, 'B-4', 4), (36, 'D-5', 3), (40, 'B-4', 4), (44, 'A-4', 4),
			  (48, 'F#4', 8), (56, 'D#4', 4), (60, 'B-3', 4)]
	p0 = backing(rhythm({}))
	p1 = leadLine(backing(rhythm({}), arpeggio=True), melody)
	p1.setdefault(63, {})[0] = cell(effect=0xD, param=0)
	write('Tune.xm', module('Codaphela XM Tune', [drums, bass, lead, pad], [0, 1, 1], [(64, p0), (64, p1)], channels=4, tempo=140, restart=1))


makeTune()
