/* the tooltips and the short offline manual */
#pragma once
#include "SwtdHelp.h"
static const swtd::TipText kTips[] = {
    { "SHINE", u8"More of everything it adds." },
    { "WARMTH", u8"The octave and the twelfth of low notes, softly: a bass you can hear on small speakers." },
    { "PRESENCE", u8"Lifts the detail of the upper middle where it is quiet: closer, clearer." },
    { "AIR", u8"Lifts the top where it is dull, gently: open and silky. Never the noise." },
    { "TUNE", u8"Moves all three bands down or up." },
    { "ODD / EVEN", u8"What the new tones are. Left: odd harmonics, edgier. Right: even ones, sweeter." },
    { "WIDTH", u8"Spreads what is added, the original stays where it is." },
    { "MIX", u8"How much of what is added comes in." },
    { "DISPLAY", u8"The more is added, the more it sparkles." },
    { "PRESET", u8"Click: the list, save and folder. The arrows: the one before, the next." },
    { "PRO", u8"Every control. The same sound, only more knobs." },
};
static const swtd::ManLine kManual[] = {
    { 'P', u8"An exciter that stays clean: more detail and air, without distortion or hiss.", u8"" },
    { 'H', u8"Shiny in 10 seconds", u8"" },
    { 'R', u8"STEP 1", u8"Load it on a voice, a synth or a mix (maker swtdr34mz)." },
    { 'R', u8"STEP 2", u8"Turn SHINE until you notice it, then back a little." },
    { 'R', u8"STEP 3", u8"Balance with WARMTH, PRESENCE and AIR." },
    { 'H', u8"How it works", u8"" },
    { 'P', u8"It lifts the detail that is there already, most where it is quiet, nothing where it is bright enough. A few new harmonics are made tone by tone, so a chord stays a chord.", u8"" },
    { 'H', u8"Good to know", u8"" },
    { 'P', u8"Right-click a knob for MIDI Learn. Double-click: back to the default. Cmd/Ctrl-click: type a value. Shift while turning: fine.", u8"" },
    { 0, nullptr, nullptr },
};
