/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela MicroprocessorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MicroprocessorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MicroprocessorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/StringHelper.h"
#include "PartDatasheets.h"


//Read from the datasheets, the voltages from their recommended operating conditions and DC characteristics, and never from a schematic's symbols, which are checked against them.  The Diodes 74LVC245A's
//is its drawing's, as its table is a 74LVC244's.  A W65C816S in a QFP is numbered as the PLCC, as its footprint is.  A
//regulator's least supply is what it's specified to regulate from.  A jack's tip is left, as a stereo plug's is.
static const SPartDatasheet gasPartDatasheets[] =
{
	{ "3306K", "3306", { 0, 0, 0, 0, 0, 0 }, "CCW|GND WIPER|VOUT CW|VIN" },
	{ "448-376", "448-376", { 0, 0, 0, 0, 0, 0 }, "AS BTS CT" },
	{ "618015330923", "618015330923", { 0, 0, 0, 0, 0, 0 }, "1 2 3 4 5 6 7 8 9 10 11 12 13 14 15" },
	{ "74AHC125", "74AHC125", { 2.0f, 5.5f, 0, 5.5f, 0, 0 }, "1OE 1A 1Y 2OE 2A 2Y GND 3Y 3A 3OE 4Y 4A 4OE VCC" },
	{ "74ALVC164245", "74ALVC164245", { 1.5f, 3.6f, 5.5f, 0, 0, 0 }, "1DIR 1B0 1B1 GND 1B2 1B3 VCCB|VCC 1B4 1B5 GND 1B6 1B7 2B0 2B1 GND 2B2 2B3 VCCB|VCC 2B4 2B5 GND 2B6 2B7 2DIR 2OE 2A7 2A6 GND 2A5 2A4 VCCA|VCC 2A3 2A2 GND 2A1 2A0 1A7 1A6 GND 1A5 1A4 VCCA|VCC 1A3 1A2 GND 1A1 1A0 1OE" },
	{ "74HC590", "74HC590", { 2.0f, 6.0f, 0, 0, 0, 0 }, "Q1 Q2 Q3 Q4 Q5 Q6 Q7 GND RCO MRC CPC CE CPR OE Q0 VCC" },
	{ "74HCT193", "74HCT193", { 4.5f, 5.5f, 0, 0, 0, 0 }, "D1 Q1 Q0 CPD CPU Q2 Q3 GND D3 D2 PL TCU TCD MR D0 VCC" },
	{ "74HCT4040", "74HCT4040", { 4.5f, 5.5f, 0, 0, 0, 0 }, "Q11 Q5 Q4 Q6 Q3 Q2 Q1 GND Q0 CP MR Q8 Q7 Q9 Q10 VCC" },
	{ "74LCX540", "74LCX540", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "OE1 A1 A2 A3 A4 A5 A6 A7 A8 GND Y8 Y7 Y6 Y5 Y4 Y3 Y2 Y1 OE2 VCC" },
	{ "74LVC00A", "74LVC00", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1A 1B 1Y 2A 2B 2Y GND 3Y 3A 3B 4Y 4A 4B VCC" },
	{ "74LVC02A", "74LVC02", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1Y 1A 1B 2Y 2A 2B GND 3A 3B 3Y 4A 4B 4Y VCC" },
	{ "74LVC04A", "74LVC04", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1A 1Y 2A 2Y 3A 3Y GND 4Y 4A 5Y 5A 6Y 6A VCC" },
	{ "74LVC08A", "74LVC08", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1A 1B 1Y 2A 2B 2Y GND 3Y 3A 3B 4Y 4A 4B VCC" },
	{ "74LVC11", "74LVC11", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1A 1B 2A 2B 2C 2Y GND 3Y 3A 3B 3C 1Y 1C VCC" },
	{ "74LVC125A", "74LVC125", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1OE 1A 1Y 2OE 2A 2Y GND 3Y 3A 3OE 4Y 4A 4OE VCC" },
	{ "74LVC126A", "74LVC126", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1OE 1A 1Y 2OE 2A 2Y GND 3Y 3A 3OE 4Y 4A 4OE VCC" },
	{ "74LVC138A", "74LVC138", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "A0 A1 A2 E1 E2 E3 Y7 GND Y6 Y5 Y4 Y3 Y2 Y1 Y0 VCC" },
	{ "74LVC139", "74LVC139", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1E 1A0 1A1 1Y0 1Y1 1Y2 1Y3 GND 2Y3 2Y2 2Y1 2Y0 2A1 2A0 2E VCC" },
	{ "74LVC14A", "74LVC14", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1A 1Y 2A 2Y 3A 3Y GND 4Y 4A 5Y 5A 6Y 6A VCC" },
	{ "74LVC157A", "74LVC157", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "S 1I0 1I1 1Y 2I0 2I1 2Y GND 3Y 3I1 3I0 4Y 4I1 4I0 E VCC" },
	{ "74LVC161", "74LVC161", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "MR CP D0 D1 D2 D3 CEP GND PE CET Q3 Q2 Q1 Q0 TC VCC" },
	{ "74LVC16244A", "74LVC16244", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1OE 1Y0 1Y1 GND 1Y2 1Y3 VCC 2Y0 2Y1 GND 2Y2 2Y3 3Y0 3Y1 GND 3Y2 3Y3 VCC 4Y0 4Y1 GND 4Y2 4Y3 4OE 3OE 4A3 4A2 GND 4A1 4A0 VCC 3A3 3A2 GND 3A1 3A0 2A3 2A2 GND 2A1 2A0 VCC 1A3 1A2 GND 1A1 1A0 2OE" },
	{ "74LVC163", "74LVC163", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "MR CP D0 D1 D2 D3 CEP GND PE CET Q3 Q2 Q1 Q0 TC VCC" },
	{ "74LVC16373A", "74LVC16373", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1OE 1Q0 1Q1 GND 1Q2 1Q3 VCC 1Q4 1Q5 GND 1Q6 1Q7 2Q0 2Q1 GND 2Q2 2Q3 VCC 2Q4 2Q5 GND 2Q6 2Q7 2OE 2LE 2D7 2D6 GND 2D5 2D4 VCC 2D3 2D2 GND 2D1 2D0 1D7 1D6 GND 1D5 1D4 VCC 1D3 1D2 GND 1D1 1D0 1LE" },
	{ "74LVC16374A", "74LVC16374", { 2.7f, 3.6f, 0, 5.5f, 0, 0 }, "1OE 1Q0 1Q1 GND 1Q2 1Q3 VCC 1Q4 1Q5 GND 1Q6 1Q7 2Q0 2Q1 GND 2Q2 2Q3 VCC 2Q4 2Q5 GND 2Q6 2Q7 2OE 2CP 2D7 2D6 GND 2D5 2D4 VCC 2D3 2D2 GND 2D1 2D0 1D7 1D6 GND 1D5 1D4 VCC 1D3 1D2 GND 1D1 1D0 1CP" },
	{ "74LVC1G00", "74LVC1G00", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "B A GND Y VCC" },
	{ "74LVC1G02", "74LVC1G02", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "B A GND Y VCC" },
	{ "74LVC1G04", "74LVC1G04", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "n.c. A GND Y VCC" },
	{ "74LVC1G08", "74LVC1G08", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "B A GND Y VCC" },
	{ "74LVC1G11", "74LVC1G11", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "A GND B Y VCC C" },
	{ "74LVC1G125", "74LVC1G125", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "OE A GND Y VCC" },
	{ "74LVC1G157", "74LVC1G157", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "I1 GND I0 Y VCC S" },
	{ "74LVC1G17", "74LVC1G17", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "n.c. A GND Y VCC" },
	{ "74LVC1G27", "74LVC1G27", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "A GND B Y VCC C" },
	{ "74LVC1G32", "74LVC1G32", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "B A GND Y VCC" },
	{ "74LVC1G332", "74LVC1G332", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "A GND B Y VCC C" },
	{ "74LVC1G34", "74LVC1G34", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "n.c. A GND Y VCC" },
	{ "74LVC1G79", "74LVC1G79", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "D CP GND Q VCC" },
	{ "74LVC1GX04", "74LVC1GX04", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "n.c. GND X1 X2 VCC Y" },
	{ "74LVC244A", "74LVC244", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1OE 1A0 2Y0 1A1 2Y1 1A2 2Y2 1A3 2Y3 GND 2A3 1Y3 2A2 1Y2 2A1 1Y1 2A0 1Y0 2OE VCC" },
	{ "74LVC245A", "74LVC245", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "DIR A1|A0 A2|A1 A3|A2 A4|A3 A5|A4 A6|A5 A7|A6 A8|A7 GND B8|B7 B7|B6 B6|B5 B5|B4 B4|B3 B3|B2 B2|B1 B1|B0 OE VCC" },
	{ "74LVC257A", "74LVC257", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "S 1I0 1I1 1Y 2I0 2I1 2Y GND 3Y 3I1 3I0 4Y 4I1 4I0 OE VCC" },
	{ "74LVC273", "74LVC273", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "MR Q0 D0 D1 Q1 Q2 D2 D3 Q3 GND CP Q4 D4 D5 Q5 Q6 D6 D7 Q7 VCC" },
	{ "74LVC2G02", "74LVC2G02", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "1A 1B 2Y GND 2A 2B 1Y VCC" },
	{ "74LVC2G04", "74LVC2G04", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "1A GND 2A 2Y VCC 1Y" },
	{ "74LVC2G08", "74LVC2G08", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "1A 1B 2Y GND 2A 2B 1Y VCC" },
	{ "74LVC2G125", "74LVC2G125", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "1OE 1A 2Y GND 2A 1Y 2OE VCC" },
	{ "74LVC2G32", "74LVC2G32", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "1A 1B 2Y GND 2A 2B 1Y VCC" },
	{ "74LVC2G34", "74LVC2G34", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "1A GND 2A 2Y VCC 1Y" },
	{ "74LVC2G74", "74LVC2G74", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "CP D ~Q GND Q RD SD VCC" },
	{ "74LVC2G86", "74LVC2G86", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "1A 1B 2Y GND 2A 2B 1Y VCC" },
	{ "74LVC32A", "74LVC32", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1A 1B 1Y 2A 2B 2Y GND 3Y 3A 3B 4Y 4A 4B VCC" },
	{ "74LVC3G17", "74LVC3G17", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "1A 3Y 2A GND 2Y 3A 1Y VCC" },
	{ "74LVC4245A", "74LVC4245", { 1.5f, 5.5f, 3.6f, 5.5f, 0, 0 }, "VCCA|VCC DIR A0 A1 A2 A3 A4 A5 A6 A7 GND GND GND B7 B6 B5 B4 B3 B2 B1 B0 OE VCCB|VCC VCCB|VCC" },
	{ "74LVC541A", "74LVC541", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "OE1 A0 A1 A2 A3 A4 A5 A6 A7 GND Y7 Y6 Y5 Y4 Y3 Y2 Y1 Y0 OE2 VCC" },
	{ "74LVC573A", "74LVC573", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "OE D0 D1 D2 D3 D4 D5 D6 D7 GND LE Q7 Q6 Q5 Q4 Q3 Q2 Q1 Q0 VCC" },
	{ "74LVC574A", "74LVC574", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "OE D0 D1 D2 D3 D4 D5 D6 D7 GND CP Q7 Q6 Q5 Q4 Q3 Q2 Q1 Q0 VCC" },
	{ "74LVC595A", "74LVC595", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "Q1 Q2 Q3 Q4 Q5 Q6 Q7 GND Q7S MR SHCP STCP OE DS Q0 VCC" },
	{ "74LVC74A", "74LVC74", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1RD 1D 1CP 1SD 1Q ~1Q GND ~2Q 2Q 2SD 2CP 2D 2RD VCC" },
	{ "74VHCT14A", "74VHCT14", { 4.5f, 5.5f, 0, 5.5f, 0, 0 }, "A0|1A O0|1Y A1|2A O1|2Y A2|3A O2|3Y GND O3|4Y A3|4A O4|5Y A4|5A O5|6Y A5|6A VCC" },
	{ "74VHCT573A", "74VHCT573", { 4.5f, 5.5f, 0, 5.5f, 0, 0 }, "OE D0 D1 D2 D3 D4 D5 D6 D7 GND LE Q7 Q6 Q5 Q4 Q3 Q2 Q1 Q0 VCC" },
	{ "ADV7125KST", "ADV7125", { 3.0f, 5.25f, 0, 0, 2.0f, 0 }, "GND GND G0 G1 G2 G3 G4 G5 G6 G7 BLANK SYNC VAA|VCC GND GND B0 B1 B2 B3 B4 B5 B6 B7 CLOCK|CLK GND GND ~IOB IOB VAA|VCC VAA|VCC ~IOG IOG ~IOR IOR COMP|CapacitorCOMP VREF|VoltageREF RSET|ResistorSET PSAVE GND GND R0 R1 R2 R3 R4 R5 R6 R7" },
	{ "AP63300", "AP63300", { 3.8f, 32.0f, 0, 0, 0, 0 }, "FB EN VIN GND SW BST" },
	{ "AP63301", "AP63300", { 3.8f, 32.0f, 0, 0, 0, 0 }, "FB EN VIN GND SW BST" },
	{ "AP7365-33W", "AP7365", { 2.0f, 6.0f, 0, 0, 0, 0 }, "IN|VIN GND EN NC|ADJ OUT|VOUT" },
	{ "AS358", "AS358", { 3.0f, 36.0f, 0, 0, 0, 0 }, "OUT1 IN1- IN1+ GND IN2+ IN2- OUT2 VCC" },
	{ "AS4C32M8SA", "AS4C32M8SA", { 3.0f, 3.6f, 0, 0, 2.0f, 2.4f }, "VDD DQ0|D0 VDDQ NC DQ1|D1 VSSQ NC DQ2|D2 VDDQ NC DQ3|D3 VSSQ NC VDD NC WE CAS RAS CS BA0 BA1 A10 A0 A1 A2 A3 VDD VSS A4 A5 A6 A7 A8 A9 A11 A12 CKE CLK DQM NC VSS NC VDDQ DQ4|D4 NC VSSQ DQ5|D5 NC VDDQ DQ6|D6 NC VSSQ DQ7|D7 VSS" },
	{ "AS7C34096A", "AS7C34096A", { 3.0f, 3.6f, 0, 0, 2.2f, 2.4f }, "NC NC A4 A3 A2 A1 A0 CE DQ0|D0 DQ1|D1 VCC VSS DQ2|D2 DQ3|D3 WE A18 A17 A16 A15 A14 NC NC NC NC NC A13 A12 A11 A10 A9 DQ4|D4 DQ5|D5 VCC VSS DQ6|D6 DQ7|D7 OE A8 A7 A6 A5 NC NC NC" },
	{ "ASVK", "ASVK", { 2.97f, 3.63f, 0, 0, 0, -0.9f }, "NC GND OUTPUT|OUT VCC" },
	{ "ATF16V8BQL", "ATF16V8B", { 4.5f, 5.5f, 0, 0, 2.0f, 2.4f }, "I/CLK|CLK/IN I1|IN1 I2|IN2 I3|IN3/PD I4|IN4 I5|IN5 I6|IN6 I7|IN7 I8|IN8 GND I9/OE|IN9/OE I/O|I/O0 I/O|I/O1 I/O|I/O2 I/O|I/O3 I/O|I/O4 I/O|I/O5 I/O|I/O6 I/O|I/O7 VCC" },
	{ "BQ4802LYPW", "BQ4802", { 2.7f, 3.6f, 0, 0, 2.2f, 0 }, "VOUT X1 X2 WDO INT RST A3 A2 A1 A0 DQ0 DQ1 DQ2 VSS DQ3 DQ4 DQ5 DQ6 DQ7 VSS CS OE WDI BC CEOUT CEIN WE VCC" },
	{ "BV1LB150FJ", "BV1LB150FJ", { 0, 0, 0, 0, 0, 0 }, "SOURCE SOURCE SOURCE IN DRAIN DRAIN DRAIN DRAIN" },
	{ "BZX84", "BZX84", { 0, 0, 0, 0, 0, 0 }, "A NC K" },
	{ "CBT3244A", "74CBT3244", { 4.5f, 5.5f, 0, 5.5f, 0, 0 }, "1OE 1A1 2B4 1A2 2B3 1A3 2B2 1A4 2B1 GND 2A1 1B4 2A2 1B3 2A3 1B2 2A4 1B1 2OE VCC" },
	{ "CD74HCT40105", "74HCT40105", { 4.5f, 5.5f, 0, 0, 0, 0 }, "OE|EN(TSC) DIR SI D0 D1 D2 D3 GND MR Q3 Q2 Q1 Q0 DOR SO VCC" },
	{ "DS1813", "DS1813", { 0, 5.5f, 0, 0, -0.7f, -1.0f }, "RST VCC GND" },
	{ "IS61C256AL-12T", "IS61C256AL", { 4.5f, 5.5f, 0, 0, 2.2f, 2.4f }, "OE A11 A9 A8 A13 WE VDD A14 A12 A7 A6 A5 A4 A3 A2 A1 A0 I/O0|D0 I/O1|D1 I/O2|D2 GND I/O3|D3 I/O4|D4 I/O5|D5 I/O6|D6 I/O7|D7 CE A10" },
	{ "IS61WV20488FBLL-10T", "IS61WV20488", { 2.4f, 3.6f, 0, 0, 2.0f, 2.2f }, "NC NC A0 A1 A2 A3 A4 CS|CE I/O0|D0 I/O1|D1 VDD VSS I/O2|D2 I/O3|D3 WE A5 A6 A7 A8 A9 NC NC NC NC A19 A10 A11 A12 A13 A14 I/O4|D4 I/O5|D5 VDD VSS I/O6|D6 I/O7|D7 OE A15 A16 A17 A18 A20 NC NC" },
	{ "IS61WV5128FBLL-10T", "IS61WV5128", { 2.4f, 3.6f, 0, 0, 2.0f, 2.2f }, "NC NC A0 A1 A2 A3 A4 CS|CE I/O0|D0 I/O1|D1 VDD VSS I/O2|D2 I/O3|D3 WE A5 A6 A7 A8 A9 NC NC NC NC NC A10 A11 A12 A13 A14 I/O4|D4 I/O5|D5 VDD VSS I/O6|D6 I/O7|D7 OE A15 A16 A17 A18 NC NC NC" },
	{ "KCDC03-123", "KCDC03-123", { 0, 0, 0, 0, 0, 0 }, "e1|E-SegLeft d1|D-SegLeft CATHODE1|CathodeLeft c1|C-SegLeft DP1|DotLeft e2|E-SegRight d2|D-SegRight CATHODE2|CathodeRight c2|C-SegRight DP2|DotRight b2|B-SegRight a2|A-SegRight CATHODE2|CathodeRight f2|F-SegRight g2|G-SegRight b1|B-SegLeft a1|A-SegLeft CATHODE1|CathodeLeft f1|F-SegLeft g1|G-SegLeft" },
	{ "KCPSA04-107", "KCPSA04-107", { 0, 0, 0, 0, 0, 0 }, "p|P-Seg n|N-Seg m|M-Seg l|L-Seg DP|Dot c|C-Seg d|D-Seg e|E-Seg g|G-Seg a|A-Seg b|B-Seg k|K-Seg j|J-Seg ANODE h|H-Seg f|F-Seg" },
	{ "L7812ACD2T", "L78", { 14.5f, 30.0f, 0, 0, 0, 0 }, "INPUT|VIN NC OUTPUT|VOUT GND" },
	{ "LD1117S33", "LD1117", { 4.8f, 15.0f, 0, 0, 0, 0 }, "GND VOUT VIN VOUT" },
	{ "LD1117S50", "LD1117", { 6.5f, 15.0f, 0, 0, 0, 0 }, "GND VOUT VIN VOUT" },
	{ "LFSPXO020733", "CFPS-73", { 2.97f, 3.63f, 0, 0, -0.7f, 0 }, "E/D|EN GND OUTPUT|OUT VCC" },
	{ "LK112M50", "LK112", { 6.0f, 16.0f, 0, 0, 0, 0 }, "SHDN GND BYPASS OUT|VOUT IN|VIN" },
	{ "LSF0204", "LSF0204", { 0, 5.0f, 0, 5.0f, 0, 0 }, "refA A1|A0 A2|A1 A3|A2 A4|A3 n.c. GND EN n.c. B4|B3 B3|B2 B2|B1 B1|B0 refB" },
	{ "LTC6903", "LTC6903", { 2.7f, 5.5f, 0, 0, -0.67f, -0.9f }, "GND SDI SCK SEN ~CLK CLK OE V+" },
	{ "M74VHC1GT32", "74VHCT1G32", { 3.0f, 5.5f, 0, 5.5f, 0, 0 }, "B A GND Y VCC" },
	{ "MAX232E", "MAX232E", { 4.5f, 5.5f, 0, 5.5f, 2.0f, 3.5f }, "C1+ VS+ C1- C2+ C2- VS- DOUT2|TOUT2 RIN2 ROUT2 DIN2|TIN2 DIN1|TIN1 ROUT1 RIN1 DOUT1|TOUT1 GND VCC" },
	{ "MAX5102", "MAX5102", { 2.7f, 5.5f, 0, 0, -0.6f, 0 }, "VDD REF SHDN WR D7 D6 D5 D4 D3 D2 D1 D0 A0 GND OUTB OUTA" },
	{ "MAX6816", "MAX6816", { 2.7f, 5.5f, 0, 25.0f, 2.4f, -0.69f }, "GND IN OUT VCC" },
	{ "MAX9010", "MAX9010", { 4.5f, 5.5f, 0, 0, 0, 2.4f }, "OUT GND IN+ IN- VCC VCC" },
	{ "NMTC-S16205DRGHS", "NMTC-S16205DRGHS", { 0, 0, 0, 0, 0, 0 }, "VSS VDD VO RS R/W E DB0 DB1 DB2 DB3 DB4 DB5 DB6 DB7 BKL1|LEDA BKL2|LEDK" },
	{ "PI3B3251", "PI3B3251", { 3.0f, 3.6f, 0, 3.6f, 0, 0 }, "I3 I2 I1 I0 Y NC E|OE GND S2 S1 S0 I7 I6 I5 I4 VCC" },
	{ "QS3253", "QS3253", { 4.75f, 5.25f, 0, 5.5f, 0, 0 }, "EA S1 I3A I2A I1A I0A YA GND YB I0B I1B I2B I3B S0 EB VCC" },
	{ "SDK-9BNS-K13", "SDK-9BNS-K13-GS-TB", { 0, 0, 0, 0, 0, 0 }, "CD/DAT3 CMD VSS VDD CLK VSS DAT0 DAT1 DAT2" },
	{ "SJ1-3525NG", "SJ1-352XNG", { 0, 0, 0, 0, 0, 0 }, "SLEEVE|GND TIP|L RING|R TIPSWITCH|LN RINGSWITCH|RN" },
	{ "SN74ABT245B", "74ABT245", { 4.5f, 5.5f, 0, 0, 0, 0 }, "DIR A1|A0 A2|A1 A3|A2 A4|A3 A5|A4 A6|A5 A7|A6 A8|A7 GND B8|B7 B7|B6 B6|B5 B5|B4 B4|B3 B3|B2 B2|B1 B1|B0 OE VCC" },
	{ "SN74AHC125", "74AHC125", { 2.0f, 5.5f, 0, 5.5f, 0, 0 }, "1OE 1A 1Y 2OE 2A 2Y GND 3Y 3A 3OE 4Y 4A 4OE VCC" },
	{ "SN74AHCT132", "74AHCT132", { 4.5f, 5.5f, 0, 5.5f, 0, 0 }, "1A 1B 1Y 2A 2B 2Y GND 3Y 3A 3B 4Y 4A 4B VCC" },
	{ "SN74AHCT74", "74AHCT74", { 4.5f, 5.5f, 0, 5.5f, 0, 0 }, "1CLR|1RD 1D 1CLK|1CP 1PRE|1SD 1Q ~1Q GND ~2Q 2Q 2PRE|2SD 2CLK|2CP 2D 2CLR|2RD VCC" },
	{ "SN74CBT3244C", "74CBT3244", { 4.0f, 5.5f, 0, 5.5f, 0, 0 }, "1OE 1A1 2B4 1A2 2B3 1A3 2B2 1A4 2B1 GND 2A1 1B4 2A2 1B3 2A3 1B2 2A4 1B1 2OE VCC" },
	{ "SN74CBT3257C", "74CBT3257", { 4.0f, 5.5f, 0, 5.5f, 0, 0 }, "S 1B1 1B2 1A 2B1 2B2 2A GND 3A 3B2 3B1 4A 4B2 4B1 OE VCC" },
	{ "SN74F283", "74F283", { 4.5f, 5.5f, 0, 0, 0, 0 }, "\316\2432 B2 A2 \316\2431 A1 B1 C0 GND C4 \316\2434 B4 A4 \316\2433 A3 B3 VCC" },
	{ "SN74F30", "74F30", { 4.5f, 5.5f, 0, 0, 0, 0 }, "A B C D E F GND Y NC NC G H NC VCC" },
	{ "SN74F521", "74F521", { 4.5f, 5.5f, 0, 0, 0, 0 }, "OE P0 Q0 P1 Q1 P2 Q2 P3 Q3 GND P4 Q4 P5 Q5 P6 Q6 P7 Q7 P=Q VCC" },
	{ "SN74LVC10A", "74LVC10", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1A 1B 2A 2B 2C 2Y GND 3Y 3A 3B 3C 1Y 1C VCC" },
	{ "SN74LVC14A", "74LVC14", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1A 1Y 2A 2Y 3A 3Y GND 4Y 4A 5Y 5A 6Y 6A VCC" },
	{ "SN74LVC1G332", "74LVC1G332", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "A GND B Y VCC C" },
	{ "SN74LVC1G98", "74LVC1G98", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "IN1 GND IN0 Y VCC IN2" },
	{ "SN74LVC2T45DC", "74LVC2T45", { 1.65f, 5.5f, 5.5f, 5.5f, 0, 0 }, "VCCA|VCC A1|A0 A2|A1 GND DIR B2|B1 B1|B0 VCCB|VCC" },
	{ "SN74LVC3G04", "74LVC3G04", { 1.65f, 5.5f, 0, 5.5f, 0, 0 }, "1A 3Y 2A GND 2Y 3A 1Y VCC" },
	{ "SN74LVC543A", "74LVC543", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "LEBA|LEB OEBA|OEA A1 A2 A3 A4 A5 A6 A7 A8 CEAB GND OEAB|OEB LEAB|LEA B8 B7 B6 B5 B4 B3 B2 B1 CEBA VCC" },
	{ "SN74LVC86A", "74LVC86", { 1.65f, 3.6f, 0, 5.5f, 0, 0 }, "1A 1B 1Y 2A 2B 2Y GND 3Y 3A 3B 4Y 4A 4B VCC" },
	{ "SST39LF040-55-4C-NH", "SST39LF040", { 3.0f, 3.6f, 0, 0, -0.7f, -0.94f }, "A18 A16 A15 A12 A7 A6 A5 A4 A3 A2 A1 A0 DQ0 DQ1 DQ2 VSS DQ3 DQ4 DQ5 DQ6 DQ7 CE A10 OE A11 A9 A8 A13 A14 A17 WE VDD" },
	{ "SST39VF010-70-4I-NH", "SST39LF040", { 2.7f, 3.6f, 0, 0, -0.7f, -0.94f }, "NC A16 A15 A12 A7 A6 A5 A4 A3 A2 A1 A0 DQ0 DQ1 DQ2 VSS DQ3 DQ4 DQ5 DQ6 DQ7 CE A10 OE A11 A9 A8 A13 A14 NC WE VDD" },
	{ "SST39VF010-70-4I-WH", "SST39LF040", { 2.7f, 3.6f, 0, 0, -0.7f, -0.94f }, "A11 A9 A8 A13 A14 NC WE VDD NC A16 A15 A12 A7 A6 A5 A4 A3 A2 A1 A0 DQ0 DQ1 DQ2 VSS DQ3 DQ4 DQ5 DQ6 DQ7 CE A10 OE" },
	{ "TC7660", "TC7660", { 1.5f, 10.0f, 0, 0, 0, 0 }, "NC CAP+ GND CAP- VOUT LV OSC V+" },
	{ "TL16C550DPT", "TL16C550D", { 2.25f, 5.5f, 0, 5.5f, -0.7f, 2.4f }, "NC D5 D6 D7 RCLK NC SIN SOUT CS0 CS1 CS2 BAUDOUT NC XIN XOUT WR1 WR2 VSS RD1 RD2 NC DDIS TXRDY ADS NC A2 A1 A0 RXRDY INTRPT OUT2 RTS DTR OUT1 MR NC NC CTS DSR DCD RI VCC D0 D1 D2 D3 D4 NC" },
	{ "TLV702125", "TLV702", { 2.0f, 5.5f, 0, 0, 0, 0 }, "IN|VIN GND EN NC OUT|VOUT" },
	{ "W65C22S6TQ", "W65C22 - Datasheet", { 1.71f, 5.5f, 0, 0, -0.8f, -0.92f }, "PA5 PA6 PA7 PB0 NC PB1 PB2 PB3 PB4 PB5 PB6 PB7 CB1 CB2 VDD NC IRQB|IRQ RWB|RW CS2B|CS2 CS1 PHI2 D7 D6 D5 D4 D3 NC D2 D1 D0 RESB|RES NC RS3 RS2 RS1 RS0 CA2 CA1 VSS PA0 PA1 PA2 PA3 PA4" },
	{ "W65C816S6TQ", "W65C816S - Datasheet", { 1.71f, 5.5f, 0, 0, -0.8f, -0.92f }, "VSS VPB|VP RDY ABORTB|ABORT IRQB|IRQ MLB|ML NMIB|NMI VPA VDD A0 A1 NC A2 A3 A4 A5 A6 A7 A8 A9 A10 A11 VSS VSS A12 A13 A14 A15 D7 D6 D5 D4 D3 D2 D1 D0 VDD RWB|RW E BE PHI2 MX VDA RESB|RES" },
	{ "XLH735010", "XLH735", { 2.375f, 3.465f, 0, 0, -0.7f, -0.9f }, "E/D NC GND OUT OUT2 VDD" },
	{ "XLH735040", "XLH735", { 2.375f, 3.465f, 0, 0, -0.7f, -0.9f }, "E/D NC GND OUT OUT2 VDD" },
	{ "XLH735060", "XLH735", { 2.375f, 3.465f, 0, 0, -0.7f, -0.9f }, "E/D NC GND OUT OUT2 VDD" },
	{ "XLH735065", "XLH735", { 2.375f, 3.465f, 0, 0, -0.7f, -0.9f }, "E/D NC GND OUT OUT2 VDD" },
	{ "XLH735100", "XLH735", { 2.375f, 3.465f, 0, 0, -0.7f, -0.9f }, "E/D NC GND OUT OUT2 VDD" },
	{ "XLH736025", "XLH735", { 2.375f, 3.465f, 0, 0, -0.7f, -0.9f }, "E/D NC GND OUT OUT2 VDD" },
	{ "XLH736074", "XLH735", { 2.375f, 3.465f, 0, 0, -0.7f, -0.9f }, "E/D NC GND OUT OUT2 VDD" },
};


//////////////////////////////////////////////////////////////////////////
//
// A level of the table's at the supply: volts, or a fraction of the supply if
// it's below zero.  0 if the table has none.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetPartLevel(float32 fLevel, float32 fSupply) { return (fLevel < 0) ? -fLevel * fSupply : fLevel; }


//////////////////////////////////////////////////////////////////////////
//
// The least that is sure to be a high at an input, and the least that an
// output's high is.  0 if the table doesn't say.
//
//////////////////////////////////////////////////////////////////////////
float32 SPartVoltages::GetInputHigh(float32 fSupply) const { return GetPartLevel(fInputHigh, fSupply); }
float32 SPartVoltages::GetOutputHigh(float32 fSupply) const { return GetPartLevel(fOutputHigh, fSupply); }


//////////////////////////////////////////////////////////////////////////
//
// The first character after the pin's names that start at szPin.
//
//////////////////////////////////////////////////////////////////////////
static const char* GetPartPinEnd(const char* szPin)
{
	return szPin + strcspn(szPin, " ");
}


//////////////////////////////////////////////////////////////////////////
//
// The names the pin has, "DQ0|D0".  False if there's no pin of that number.
// pszNames is initialised only if there is.
//
//////////////////////////////////////////////////////////////////////////
bool SPartDatasheet::GetPin(const char* szNumber, CChars* pszNames) const
{
	const char*	szPin;
	size		uiPin;

	uiPin = 1;
	for (szPin = szPins; *szPin != '\0'; uiPin++)
	{
		if ((size)atoi(szNumber) == uiPin)
		{
			pszNames->Init(szPin, 0, (size)(GetPartPinEnd(szPin) - szPin));
			return true;
		}
		szPin = GetPartPinEnd(szPin);
		szPin += (*szPin == ' ') ? 1 : 0;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the datasheet names a pin szName.
//
//////////////////////////////////////////////////////////////////////////
bool SPartDatasheet::HasPin(const char* szName) const
{
	const char*	szPin;
	size		uiLength;

	uiLength = StrLen(szName);
	for (szPin = szPins; *szPin != '\0'; )
	{
		if ((strncmp(szPin, szName, uiLength) == 0) && ((szPin[uiLength] == ' ') || (szPin[uiLength] == '|') || (szPin[uiLength] == '\0')))
		{
			return true;
		}
		szPin = GetPartPinEnd(szPin);
		szPin += (*szPin == ' ') ? 1 : 0;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size SPartDatasheet::NumPins(void) const
{
	size	uiNumPins;
	size	i;

	uiNumPins = 1;
	for (i = 0; szPins[i] != '\0'; i++)
	{
		uiNumPins += (szPins[i] == ' ') ? 1 : 0;
	}
	return uiNumPins;
}


//////////////////////////////////////////////////////////////////////////
//
// The datasheet of the part that szPartNumber, "74LVC02APW,118", starts with.  A
// number isn't cut short: a 74LVC16373A isn't a 74LVC163.  NULL if it has
// no row.
//
//////////////////////////////////////////////////////////////////////////
const SPartDatasheet* FindPartDatasheet(const char* szPartNumber)
{
	const SPartDatasheet*	psFound;
	const SPartDatasheet*	psDatasheet;
	size				uiFound;
	size				uiLength;
	size				i;

	psFound = NULL;
	uiFound = 0;
	for (i = 0; i < NumPartDatasheets(); i++)
	{
		psDatasheet = GetPartDatasheet(i);
		uiLength = StrLen(psDatasheet->szPart);
		if ((uiLength <= uiFound) || (strncmp(psDatasheet->szPart, szPartNumber, uiLength) != 0))
		{
			continue;
		}
		if ((strspn(&psDatasheet->szPart[uiLength - 1], "0123456789") == 0) || (strspn(&szPartNumber[uiLength], "0123456789") == 0))
		{
			psFound = psDatasheet;
			uiFound = uiLength;
		}
	}
	return psFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SPartDatasheet* GetPartDatasheet(size uiIndex) { return &gasPartDatasheets[uiIndex]; }
size NumPartDatasheets(void) { return sizeof(gasPartDatasheets) / sizeof(SPartDatasheet); }

