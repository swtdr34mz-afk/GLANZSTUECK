/* the tooltips and the short offline manual */
#pragma once
#include "SwtdHelp.h"
static const swtd::TipText kTips[] = {
    { "SHINE", u8"More of everything it adds." },
    { "WARMTH", u8"New harmonics for the low end: a bass you can hear on small speakers." },
    { "PRESENCE", u8"New harmonics in the middle: closer, clearer." },
    { "AIR", u8"New harmonics at the top: open and silky." },
    { "TUNE", u8"Moves all three bands down or up." },
    { "ODD / EVEN", u8"Left: odd harmonics, edgier. Right: even ones, sweeter." },
    { "WIDTH", u8"Spreads the new harmonics, the original stays in the middle." },
    { "MIX", u8"How much of the new harmonics comes in." },
    { "DISPLAY", u8"The more is added, the more it sparkles." },
    { "PRESET", u8"Click: the list, save and folder. The arrows: the one before, the next." },
    { "PRO", u8"Every control. The same sound, only more knobs." },
};
static const swtd::ManLine kManual[] = {
    { 'P', u8"An exciter: it makes new harmonics instead of turning up what is there.", u8"" },
    { 'H', u8"Shiny in 10 seconds", u8"" },
    { 'R', u8"STEP 1", u8"Load it on a voice, a synth or a mix (maker swtdr34mz)." },
    { 'R', u8"STEP 2", u8"Turn SHINE until you notice it, then back a little." },
    { 'R', u8"STEP 3", u8"Balance with WARMTH, PRESENCE and AIR." },
    { 'H', u8"How it works", u8"" },
    { 'P', u8"Each band is measured against its own level, so quiet parts shine as much as loud ones. The original signal itself is never changed.", u8"" },
    { 'H', u8"Good to know", u8"" },
    { 'P', u8"Right-click a knob for MIDI Learn. Double-click: back to the default. Cmd/Ctrl-click: type a value. Shift while turning: fine.", u8"" },
    { 0, nullptr, nullptr },
};
