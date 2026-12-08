# Compares SupportLib's XM player with libopenmpt, a channel at a time.  Run on Linux, with openmpt123 and numpy:
#
#   python3 CompareXM.py <RenderSong> <song.xm> <work folder> [channel ... | all]
#
# RenderSong is this folder's program.  It is how SupportLib's CXMPlayer was checked (SupportLib's sound.md).  For each channel (all of them if none are given) the song is written with
# only that channel's notes, rendered by RenderSong and by openmpt123 (linear interpolation, no dither), and the two
# compared in windows of 2048 frames:
#
#   gain     the best fit of RenderSong's levels to libopenmpt's, each side (a different pan law shows as a left and
#            right that differ)
#   levels   the correlation of the windows' levels, both sides
#   spectra  the mean cosine similarity of the windows' spectra (pitch and timbre), and its worst tenth
#
# The whole song is compared the same way as channel "all".  openmpt123 writes its renders beside the songs, in the
# work folder.

import os
import struct
import subprocess
import sys
import wave

import numpy

WINDOW = 2048
RATE = 44100


def read_xm_patterns(data):
	"""The header's end, each pattern's (header, packed notes), and where the instruments start."""
	header_size = struct.unpack_from("<I", data, 60)[0]
	channels, num_patterns = struct.unpack_from("<HH", data, 68)
	offset = 60 + header_size
	patterns = []
	for _ in range(num_patterns):
		length, packing, rows, packed_size = struct.unpack_from("<IBHH", data, offset)
		patterns.append((data[offset:offset + length], rows, data[offset + length:offset + length + packed_size]))
		offset += length + packed_size
	return 60 + header_size, channels, patterns, offset


def unpack(packed, rows, channels):
	cells = []
	i = 0
	for _ in range(rows * channels):
		if i >= len(packed):
			cells.append(b"\x80")
			continue
		flags = packed[i]
		start = i
		if flags & 0x80:
			i += 1
			i += bin(flags & 0x1F).count("1")
		else:
			i += 5
		cells.append(packed[start:i])
	return cells


def solo(data, channel):
	"""The song with only one channel's notes."""
	end, channels, patterns, instruments = read_xm_patterns(data)
	out = bytearray(data[:end])
	for header, rows, packed in patterns:
		cells = unpack(packed, rows, channels)
		new = b"".join(cell if (n % channels) == channel else b"\x80" for n, cell in enumerate(cells))
		if len(new) == rows * channels:
			new = b""
		out += header[:7] + struct.pack("<H", len(new)) + header[9:] + new
	out += data[instruments:]
	return bytes(out)


def read_wav(path):
	with wave.open(path, "rb") as w:
		frames = w.readframes(w.getnframes())
		assert w.getsampwidth() == 2 and w.getnchannels() == 2
	return numpy.frombuffer(frames, dtype="<i2").reshape(-1, 2).astype(numpy.float64) / 32768.0


def compare(mine, theirs):
	frames = min(len(mine), len(theirs))
	windows = frames // WINDOW
	if windows == 0:
		return None
	a = mine[:windows * WINDOW].reshape(windows, WINDOW, 2)
	b = theirs[:windows * WINDOW].reshape(windows, WINDOW, 2)
	rms_a = numpy.sqrt((a * a).mean(axis=1))
	rms_b = numpy.sqrt((b * b).mean(axis=1))
	gains = []
	for side in range(2):
		denominator = (rms_a[:, side] * rms_a[:, side]).sum()
		gains.append((rms_a[:, side] * rms_b[:, side]).sum() / denominator if denominator > 0 else 0.0)
	both_a = rms_a.flatten()
	both_b = rms_b.flatten()
	levels = numpy.corrcoef(both_a, both_b)[0, 1] if both_a.std() > 0 and both_b.std() > 0 else float("nan")
	hann = numpy.hanning(WINDOW)
	spec_a = numpy.abs(numpy.fft.rfft(a.sum(axis=2) * hann, axis=1))
	spec_b = numpy.abs(numpy.fft.rfft(b.sum(axis=2) * hann, axis=1))
	norm_a = numpy.linalg.norm(spec_a, axis=1)
	norm_b = numpy.linalg.norm(spec_b, axis=1)
	loud = (norm_a > norm_a.max() * 0.01) & (norm_b > norm_b.max() * 0.01) if windows else []
	if loud.sum() == 0:
		return gains, levels, float("nan"), float("nan"), len(mine), len(theirs)
	cosine = (spec_a[loud] * spec_b[loud]).sum(axis=1) / (norm_a[loud] * norm_b[loud])
	return gains, levels, cosine.mean(), numpy.percentile(cosine, 10), len(mine), len(theirs)


def render(render_song, song, work, name):
	mine = os.path.join(work, name + "-mine.wav")
	subprocess.run([render_song, "--rate", str(RATE), song, mine], check=True, stdout=subprocess.DEVNULL)
	subprocess.run(["openmpt123", "--quiet", "--render", "--force", "--samplerate", str(RATE), "--filter", "2", "--no-float", "--dither", "0",
		"--output-type", "wav", song], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
	return read_wav(mine), read_wav(song + ".wav")


def main():
	render_song, song_path, work = sys.argv[1:4]
	os.makedirs(work, exist_ok=True)
	data = open(song_path, "rb").read()
	channels = struct.unpack_from("<H", data, 68)[0]
	wanted = [c if c == "all" else int(c) for c in sys.argv[4:]] if len(sys.argv) > 4 else list(range(channels)) + ["all"]
	name = os.path.splitext(os.path.basename(song_path))[0]
	print("%-6s %13s %7s %8s %8s %9s" % ("chan", "gain L, R", "levels", "spectra", "worst", "frames"))
	for channel in wanted:
		if channel == "all":
			path = os.path.join(work, name + "-all.xm")
			open(path, "wb").write(data)
		else:
			path = os.path.join(work, "%s-%02d.xm" % (name, channel))
			open(path, "wb").write(solo(data, channel))
		mine, theirs = render(render_song, path, work, os.path.splitext(os.path.basename(path))[0])
		result = compare(mine, theirs)
		if result is None:
			print("%-6s silent" % channel)
			continue
		gains, levels, spectra, worst, frames_mine, frames_theirs = result
		print("%-6s %6.3f %6.3f %7.4f %8.4f %8.4f %9d%s" % (channel, gains[0], gains[1], levels, spectra, worst, frames_mine,
			"" if frames_mine == frames_theirs else " (libopenmpt %d)" % frames_theirs))


main()
