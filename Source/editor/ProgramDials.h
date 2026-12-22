// Source/editor/ProgramDials.h: the GUI sandbox's dials (moved here from sandbox/Dials.h so that the Projects card's
// preview, editor/Preview.h, reads them too), mocked, never compiled: a program's parameter declarations as FMinus's
// language service reads them (fminus/Lang.h: the main module's params, in order, with their [[fminus::range]] and
// [[fminus::default]], then its circuits' pots and switches, lang::circuitDials, as the plugin makes them dials:
// Patch.h's "Circuits"), or a list Claude gives, or both (Claude's replacing a declaration of the same name); and the
// fields the displays read: the main module's, and Shared's through its pointer (displayFields). JUCE's var for the
// lists (juce_core).
#pragma once

#include "dsp/Controls.h"
#include "dsp/Sources.h"
#include "fminus/PanelSpec.h"

#include <juce_core/juce_core.h>

#include <string>
#include <vector>

namespace playground::sandbox
{
    struct Dial
    {
        std::string name;
        ControlType type = ControlType::real;
        float min = 0.0f, max = 1.0f, def = 0.0f;
        std::string unit;                         // a blank panel's unit= for a float knob or slider ("Hz"), 7 characters
                                                  // at most: the plugin shows a unit only from the .gui's unit=
        std::vector<std::string> options;         // an int's or a bool's values' names, from its low end
        std::string style;                        // the control a blank .gui gives it: knob, slider, switch, buttons, menu
        bool given = false;                       // Claude's (else the program's declaration)
        bool circuit = false;                     // a circuit's pot or switch (a pot's Control is lang::potControl's:
                                                  // shown 0 to 100 %, as the plugin's)
    };

    // What a program's files declare (the .fm and .cir among `files`, those the first of them reads, as the compile
    // does; all of them when none it reads has the main module): its main module (Effect or Voice: "" when no file has
    // it) and the file it is in, its params as dials (in order), then its circuits' pots and switches (each
    // field's that the program leaves to the plugin: lang::circuitDials), past kMaxControls counted, as the plugin
    // leaves them at their defaults; its fields; why a circuit's pots have no dials (the program drives them).
    struct Declared
    {
        std::string module, file;
        std::vector<Dial> dials;
        int beyond = 0;                           // params and circuit dials past kMaxControls
        std::vector<PanelField> fields;           // displayFields: the main module's, then "shared->level" for Shared's
        std::string notes;                        // a line each: lang::CircuitBinding::why
    };
    Declared readProgram(const Sources& files, bool instrument);

    // Claude's list: [{ name, range: [lo, hi], default, type: float | int | bool, unit, options: [...], style }], each
    // mistake a line in `notes`.
    std::vector<Dial> parseDials(const juce::var& list, std::string& notes);
    juce::var toJson(const std::vector<Dial>& dials);   // what parseDials reads back (the server keeps it)

    // `base`, each dial replaced by `given`'s of the same name (case aside), then the rest of `given`.
    std::vector<Dial> merge(std::vector<Dial> base, const std::vector<Dial>& given);

    // The dials as the plugin's slots hold them (Patch's controlOf: a bool 0..1, an int 0..10 and a float 0..1 without a
    // range, the default inside it, no unit), the first kMaxControls.
    Controls controlsOf(const std::vector<Dial>& dials);

    // A small .gui that holds `dials` (each in its style, else a knob; a bool a switch; an int with names buttons) and
    // the meters of the audio (an effect's in and out, an instrument's out).
    std::string blankGui(const std::vector<Dial>& dials, bool instrument);

    // The fields a .gui's displays and live= marks name (a display of in or out aside), for a sandbox with no program:
    // they are mocked as floats. In the order they first come.
    std::vector<std::string> fieldsNamed(const std::string& gui);

    // A dial's plain value from what Claude gives: a number, true or false, "on" or "off", or one of its options' names
    // (case aside). False when it is none of these.
    bool valueOf(const Dial& d, const juce::var& v, float& plain);
}
