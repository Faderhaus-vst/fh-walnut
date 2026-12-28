// Werks-Presets von FH Walnut, alle selbst gebaut. Eine Zeile je Klang, Reglerwerte 0..10 wie auf dem Panel, Zeiten in ms:
//   1 16 saw 8          Oszillator 1: Fußlage, Welle (tri shark saw sq wide narrow; Osz. 3: rsaw), Pegel
//   2 8 saw +.06 8      Oszillator 2 und 3 zusätzlich mit Verstimmung in Halbtönen vor dem Pegel
//   cut 320  res 2  amt 4  k1  k2      Filter: Frequenz in Hz, Emphasis, Contour, Tastaturfolge
//   f A D S  a A D S  rel              Hüllkurven Filter und Lautstärke, rel = Ausklang mit der Decay-Zeit
//   lfo tri 5 4 cut     Modulation: Form, Hz oder Notenwert (1/8t = Triole, 1/8d = punktiert), Menge, Ziel (cut pitch both)
//   osc3 4 cut          Modulation aus Oszillator 3   |  noise white 3  load 4  drv  wide  bass  drift  vel F A  glide ms
//   retrig  low  reset  free3 (Oszillator 3 folgt der Tastatur nicht)
// PresetTrims.h gleicht die Lautheit an (PbWalnutTool trims).

#include "Params.h"
#include "PresetTrims.h"

namespace wn
{
    using juce::String;
    const juce::StringArray& categories()
    {
        static const juce::StringArray c { "Classic", "Sub", "Funk", "Acid", "Reese", "Retro 80s", "Pluck", "Growl", "Wobble", "Soft" };
        return c;
    }
    juce::StringArray& presetErrors()   { static juce::StringArray e; return e; }

    namespace
    {
        struct Line { const char *category, *name, *text; };
        const Line lines[]
        {
            //--- Classic: drei Oszillatoren durch die Leiter
            { "Classic", "Walnut One",       "1 16 saw 8; 2 8 saw +.04 6; 3 16 sq -.05 6; cut 360; res 2; amt 5; f 1 420 1.5; a 1 700 8; vel 3 3" },
            { "Classic", "Three Stack",      "1 16 saw 8; 2 16 saw +.07 8; 3 8 saw -.06 7; cut 530; res 1.5; amt 4.5; f 1 600 2; a 1 900 8.5; k1" },
            { "Classic", "Pedal Hill",       "1 16 saw 8; 2 8 saw +.09 7; cut 290; res 1; amt 4; f 4 1400 3; a 3 2000 8; rel; drift 3; bass 3" },
            { "Classic", "Old Square",       "1 16 sq 8; 2 16 sq +.05 7; cut 480; res 1.5; amt 4; f 1 380 1; a 1 600 8" },
            { "Classic", "Cellar Door",      "1 16 shark 9; 2 8 saw +.03 5; cut 250; res 3; amt 5; f 2 520 1; a 1 800 7.5; drv 2" },
            { "Classic", "Fifth Floor",      "1 16 saw 8; 2 16 saw +7 6; 3 8 saw +.05 5; cut 590; res 2; amt 4; f 1 500 2; a 1 800 8" },
            { "Classic", "Round Table",      "1 16 tri 9; 2 16 saw +.03 6; 3 8 tri +0 5; cut 420; res 1; amt 4; f 1 460 2; a 1 700 8.5; bass 2" },
            { "Classic", "Copper Wire",      "1 16 wide 8; 2 8 narrow +.05 6; cut 670; res 2.5; amt 4; f 1 340 1.5; a 1 600 8; k1" },
            { "Classic", "Long Walk",        "1 16 saw 8; 2 16 sq -.06 6; cut 460; res 1.5; amt 3.5; f 1 1200 2; a 1 2200 6; glide 90" },
            { "Classic", "Front Room",       "1 16 saw 7; 2 8 sq +.02 7; 3 4 saw +.06 3; cut 730; res 1.5; amt 4; f 1 300 2; a 1 500 8; vel 5 3" },
            { "Classic", "Hot Mixer",        "1 16 saw 10; 2 16 saw +.05 10; 3 8 saw -.04 10; load 4; cut 500; res 2; amt 4.5; f 1 480 2; a 1 800 8" },
            { "Classic", "Porch Light",      "1 8 saw 8; 2 16 tri +0 8; cut 620; res 1; amt 3.5; f 1 700 2; a 1 900 8; vel 4 4" },

            //--- Sub: tief und aufgeräumt
            { "Sub", "Pure Floor",           "1 16 tri 10; cut 240; res 0; amt 0; a 3 800 10; drift 0; reset; vel 0 2" },
            { "Sub", "Soft Square Sub",      "1 16 sq 8; cut 130; res 1; amt 1; f 1 300 0; a 3 800 10; drift 0; reset; vel 0 2" },
            { "Sub", "Long Eight",           "1 16 tri 10; cut 700; res 1; amt 3; f 1 60 0; a 1 1900 0; rel; drift 0; reset; drv 3" },
            { "Sub", "Warm Pressure",        "1 16 tri 10; 2 8 tri +0 3; cut 300; res 0; amt 1; f 1 300 2; a 4 900 9.5; drv 4; drift 1; reset" },
            { "Sub", "Deep Whistle",         "1 16 tri 6; cut 65; res 9.4; k1; k2; amt 0; a 4 900 9; bass 5; drift 0; reset" },
            { "Sub", "Boom Tail",            "1 16 tri 10; 2 16 sq +0 3; cut 180; res 2; amt 4; f 1 90 0; a 1 1300 0; rel; drift 0; reset; drv 2" },
            { "Sub", "Under Glass",          "1 16 shark 8; cut 120; res 3; amt 1.5; f 1 500 1; a 2 900 9; bass 5; drift 1" },
            { "Sub", "Slow Elevator",        "1 16 tri 10; 2 16 saw +0 3; cut 190; res 1; amt 1.5; f 1 400 1; a 3 900 9.5; glide 260; drift 0" },
            { "Sub", "Knock Sub",            "1 16 tri 10; noise white 3; cut 140; res 2; amt 6; f 1 38 0; a 1 1100 6; reset; drift 0; vel 6 3" },
            { "Sub", "Octave Shadow",        "1 32 sq 6; 2 16 tri +0 9; cut 170; res 0; amt 1; f 1 300 1; a 3 900 9; reset; drift 1" },
            { "Sub", "Dub Weight",           "1 16 tri 10; 2 16 tri +.03 5; cut 210; res 1; amt 1; f 6 600 2; a 6 1200 8; rel; drv 2; low" },

            //--- Funk: Biss und Schnalzen
            { "Funk", "Rubber Shoes",        "1 16 saw 8; 2 8 saw +.05 7; cut 240; res 5; amt 6; f 1 190 1; a 1 350 6; retrig; vel 7 4" },
            { "Funk", "Duck Walk",           "1 16 sq 8; 2 8 saw +.03 6; cut 280; res 6.5; amt 5.5; f 18 200 1; a 1 400 7; retrig; vel 6 3" },
            { "Funk", "Snap Back",           "1 16 saw 8; 2 16 sq +.04 7; cut 210; res 4; amt 7; f 1 120 .5; a 1 300 5; retrig; vel 7 4; drv 2" },
            { "Funk", "Purple Boots",        "1 16 saw 9; 2 16 saw +.08 8; 3 8 sq -.05 6; cut 320; res 4.5; amt 5.5; f 1 260 1; a 1 500 7; glide 45; vel 6 3; load 2" },
            { "Funk", "Talking Shoes",       "1 16 saw 8; 2 8 saw +.04 6; cut 360; res 7; amt 5; f 55 260 2; a 1 600 8; vel 6 2; bass 4" },
            { "Funk", "Slap Stick",          "1 8 wide 8; 2 16 saw +0 7; cut 340; res 3; amt 7.5; f 1 70 .5; a 1 450 4; retrig; vel 8 4" },
            { "Funk", "Tight Pocket",        "1 16 narrow 8; 2 16 saw +.03 7; cut 420; res 3.5; amt 5; f 1 140 0; a 1 220 3; retrig; vel 6 5" },
            { "Funk", "Mothership Dock",     "1 16 saw 10; 2 16 saw +.1 9; 3 8 saw -.08 8; cut 280; res 5; amt 6; f 8 420 2; a 1 800 8; glide 70; load 3; drift 3" },
            { "Funk", "Sunday Strut",        "1 16 shark 8; 2 8 sq +.02 5; cut 390; res 4; amt 4.5; f 1 210 1; a 1 420 5; retrig; vel 5 4" },
            { "Funk", "Wah Pocket",          "1 16 saw 8; 2 16 saw +.05 7; cut 340; res 6; amt 4.5; f 90 160 1; a 1 500 7; retrig; vel 7 2; bass 3" },
            { "Funk", "Neck Brace",          "1 16 sq 8; 2 8 narrow +.05 7; cut 250; res 5.5; amt 6.5; f 1 95 .5; a 1 280 5; retrig; vel 8 3; drv 3" },

            //--- Acid: ein Oszillator, viel Emphasis
            { "Acid", "Silver Line",         "1 16 saw 9; cut 310; res 7.8; amt 5; f 1 220 0; a 1 900 6; glide 55; vel 7 3; bass 3" },
            { "Acid", "Square Peg",          "1 16 sq 9; cut 290; res 7.8; amt 5; f 1 190 0; a 1 900 6; glide 55; vel 7 3; bass 3" },
            { "Acid", "Warehouse",           "1 16 saw 9; cut 460; res 8.2; amt 5.5; f 1 260 0; a 1 900 7; glide 60; vel 6 3; drv 6; bass 4" },
            { "Acid", "Lemon Peel",          "1 8 saw 9; cut 500; res 8.4; amt 4.5; f 1 130 0; a 1 500 5; retrig; vel 8 3; bass 4" },
            { "Acid", "Melt Down",           "1 16 saw 9; cut 220; res 8.6; amt 6.5; f 1 480 0; a 1 1200 7; glide 90; drv 5; bass 5" },
            { "Acid", "Rubber Acid",         "1 16 shark 9; cut 240; res 7.5; amt 6; f 1 150 .5; a 1 600 5; retrig; vel 7 3; bass 3" },
            { "Acid", "Night Tram",          "1 16 sq 8; 2 16 saw +.04 5; cut 250; res 7; amt 5; f 1 300 1; a 1 800 7; glide 70; lfo tri 2bars 3 cut; bass 3" },
            { "Acid", "Basement Rave",       "1 16 saw 9; 2 8 saw +.03 4; cut 600; res 7.8; amt 5; f 1 170 0; a 1 500 6; retrig; drv 7; bass 4; vel 6 2" },
            { "Acid", "Slow Burn",           "1 16 saw 9; cut 180; res 8; amt 6; f 220 900 1; a 2 1500 8; glide 120; drv 3; bass 5" },
            { "Acid", "Wet Paint",           "1 16 wide 9; cut 380; res 8.7; amt 4; f 1 110 0; a 1 420 5; retrig; vel 8 2; bass 5; wide 3" },

            //--- Reese: Schwebungen
            { "Reese", "Black Cab",          "1 16 saw 8; 2 16 saw +.22 8; cut 760; res 1; amt 1; f 1 600 3; a 5 900 9.5; wide 4; bass 2" },
            { "Reese", "Oil Slick",          "1 16 saw 8; 2 16 saw +.32 8; 3 16 saw -.27 8; cut 540; res 2; amt 1; f 1 600 3; a 5 900 9.5; lfo sine .16 3 cut; wide 5" },
            { "Reese", "Tunnel Vision",      "1 16 saw 8; 2 16 saw -.38 8; 3 16 tri +0 8; cut 470; res 3; amt 1.5; f 20 900 3; a 8 900 9.5; lfo sine .11 4 cut; drv 3; wide 4" },
            { "Reese", "Two Trains",         "1 16 sq 8; 2 16 saw +.18 8; cut 680; res 2; amt 1; f 1 800 3; a 4 900 9.5; wide 3; drv 2" },
            { "Reese", "Rolling Fog",        "1 16 saw 7; 2 16 saw +.14 7; 3 8 saw -.2 5; cut 410; res 1.5; amt 1; f 40 900 4; a 20 900 9.5; rel; wide 6; lfo tri .22 3 cut" },
            { "Reese", "Engine Room",        "1 16 saw 9; 2 16 saw +.42 9; 3 16 saw -.36 9; cut 940; res 2; amt 1; f 1 600 4; a 3 900 9.5; drv 6; load 3; wide 3" },
            { "Reese", "Double Yellow",      "1 16 wide 8; 2 16 wide +.25 8; cut 860; res 1.5; amt 1.5; f 1 700 3; a 3 900 9.5; wide 4; bass 2" },
            { "Reese", "Slow Phase",         "1 16 saw 8; 2 16 saw +.06 8; cut 1150; res .5; amt 1; f 1 900 4; a 4 900 9.5; wide 5; drift 4" },
            { "Reese", "Half Step Dark",     "1 16 saw 8; 2 16 saw +.28 8; 3 32 sq +0 5; cut 340; res 2.5; amt 2; f 1 420 2; a 3 900 9; glide 90; drv 4" },
            { "Reese", "Steel Rain",         "1 16 saw 8; 2 16 saw +.5 8; 3 8 narrow -.3 6; noise pink 2; cut 1620; res 1; amt 1; f 1 600 4; a 3 900 9.5; wide 6; drv 3" },

            //--- Retro 80s
            { "Retro 80s", "Neon Avenue",    "1 16 saw 8; 2 8 saw +.08 7; cut 750; res 2; amt 4; f 1 240 1; a 1 350 6; retrig; wide 4; vel 4 3" },
            { "Retro 80s", "Night Drive",    "1 16 saw 8; 2 16 saw +.1 8; 3 8 sq -.06 5; cut 870; res 1.5; amt 3; f 1 300 2; a 1 600 8; retrig; wide 5" },
            { "Retro 80s", "Octave Runner",  "1 16 sq 8; 2 8 sq +.04 7; cut 700; res 2.5; amt 4; f 1 150 .5; a 1 260 4; retrig; vel 5 3; wide 2" },
            { "Retro 80s", "Arcade Exit",    "1 16 narrow 9; 2 8 narrow +.06 6; cut 1300; res 2; amt 3; f 1 160 1; a 1 300 6; retrig; wide 3" },
            { "Retro 80s", "Italo Coast",    "1 16 saw 8; 2 8 sq +.03 8; cut 550; res 4; amt 4.5; f 1 180 .5; a 1 260 5; retrig; vel 5 3" },
            { "Retro 80s", "Chrome Bumper",  "1 16 saw 8; 2 16 wide +.07 7; 3 4 saw +.05 3; cut 1020; res 2; amt 3.5; f 1 200 2; a 1 420 7; retrig; wide 4; drv 2" },
            { "Retro 80s", "Synth Patrol",   "1 16 sq 8; 2 16 saw +.12 8; cut 480; res 3; amt 4; f 1 320 1.5; a 1 700 8; wide 5; drift 3" },
            { "Retro 80s", "Tape Deck",      "1 16 shark 8; 2 8 tri +.05 7; cut 670; res 1; amt 3; f 1 260 2; a 1 500 7; drift 7; wide 3; drv 2" },
            { "Retro 80s", "Robot Lunch",    "1 16 sq 9; 2 16 sq +12 5; cut 440; res 5; amt 5; f 1 110 0; a 1 170 2; retrig; reset; drift 0" },
            { "Retro 80s", "Last Metro",     "1 16 saw 8; 2 16 saw +.05 7; 3 8 saw +7 4; cut 610; res 2; amt 3.5; f 1 500 2; a 1 900 8; wide 5; lfo sine 5.2 1 pitch" },

            //--- Pluck: kurz
            { "Pluck", "Wood Block",         "1 16 tri 9; 2 8 tri +0 5; cut 350; res 3; amt 6; f 1 80 0; a 1 260 0; rel; retrig; reset; vel 6 4" },
            { "Pluck", "Short Fuse",         "1 16 saw 8; 2 8 saw +.03 6; cut 240; res 3; amt 7; f 1 110 0; a 1 230 0; retrig; vel 7 4" },
            { "Pluck", "Finger Style",       "1 16 shark 8; 2 16 tri +0 7; cut 430; res 1; amt 4.5; f 1 240 0; a 1 900 0; rel; retrig; vel 6 5" },
            { "Pluck", "Muted String",       "1 16 saw 8; cut 220; res 1.5; amt 5; f 1 120 0; a 1 420 0; rel; retrig; vel 6 5; noise pink 1.5" },
            { "Pluck", "Bouncing Ball",      "1 16 sq 8; 2 8 saw +.04 6; cut 270; res 5; amt 6; f 1 130 0; a 1 300 0; rel; retrig; vel 6 3" },
            { "Pluck", "House Key",          "1 16 sq 8; 2 8 sq +0 7; cut 400; res 2.5; amt 5; f 1 95 0; a 1 200 0; rel; retrig; reset; vel 5 4" },
            { "Pluck", "Pizza Box",          "1 16 narrow 9; 2 16 saw +.05 7; cut 470; res 4; amt 5.5; f 1 60 0; a 1 180 0; rel; retrig; drv 3" },
            { "Pluck", "Glass Marble",       "1 8 tri 8; 2 16 tri +0 9; cut 400; res 6.5; amt 6; f 1 70 0; a 1 420 0; rel; retrig; reset; bass 4; vel 6 4" },
            { "Pluck", "Click Track",        "1 16 tri 10; noise white 5; cut 150; res 2; amt 8; f 1 22 0; a 1 320 0; rel; retrig; reset; drift 0" },
            { "Pluck", "Garage Door",        "1 16 sq 9; 2 16 tri +0 6; cut 320; res 3; amt 5; f 1 75 0; a 1 340 0; rel; retrig; reset; drv 4; bass 3" },

            //--- Growl: verzerrt
            { "Growl", "Bear Cave",          "1 16 saw 10; 2 16 sq +.06 9; load 6; cut 450; res 3; amt 4; f 1 400 2; a 1 800 8.5; drv 5; bass 2" },
            { "Growl", "Fuzz Pedal",         "1 16 saw 9; 2 8 saw +.03 5; cut 1260; res 1; amt 2; f 1 400 3; a 1 800 9; drv 9" },
            { "Growl", "Chain Saw",          "1 16 saw 10; 2 16 saw +.2 10; 3 8 saw -.15 9; load 5; cut 1540; res 2; amt 2; f 1 300 4; a 1 800 9; drv 7; wide 3" },
            { "Growl", "Rusty Gate",         "1 16 saw 9; 3 8 sq +.1 0; osc3 5 cut; cut 530; res 3; amt 3; f 1 420 2; a 1 800 8.5; drv 4" },
            { "Growl", "Low Voltage",        "1 16 sq 10; load 8; cut 590; res 4; amt 3; f 1 360 2; a 1 800 8.5; drv 4; bass 3" },
            { "Growl", "Metal Shop",         "1 16 saw 8; 3 4 sq +.3 0; osc3 7 cut; cut 700; res 4; amt 3; f 1 300 3; a 1 700 8.5; drv 5" },
            { "Growl", "Angry Neighbour",    "1 16 wide 10; 2 16 saw +.12 10; load 7; cut 360; res 5; amt 5; f 60 400 3; a 1 900 9; drv 6; bass 4" },
            { "Growl", "Diesel",             "1 32 saw 9; 2 16 saw +.08 8; cut 670; res 2; amt 2.5; f 1 500 3; a 2 900 9; drv 7" },
            { "Growl", "Broken Amp",         "1 16 tri 10; load 9; noise pink 2; cut 980; res 1; amt 2; f 1 200 3; a 1 700 8; drv 10; drift 6" },
            { "Growl", "Concrete Mixer",     "1 16 saw 10; 2 16 saw +.35 10; noise pink 3; cut 420; res 4; amt 3; f 1 500 3; a 1 900 9; lfo rnd 1/16 3 cut; drv 6" },

            //--- Wobble: Bewegung im Takt
            { "Wobble", "Quarter Wob",       "1 16 saw 9; 2 16 saw +.08 8; cut 520; res 4; amt 0; a 2 900 10; lfo sine 1/4 7 cut; drv 4; bass 4; reset" },
            { "Wobble", "Eighth Wob",        "1 16 sq 9; 2 16 saw +.1 8; cut 580; res 4.5; amt 0; a 2 900 10; lfo sine 1/8 7 cut; drv 4; bass 4; reset" },
            { "Wobble", "Triplet Roll",      "1 16 saw 9; 2 16 saw -.09 8; cut 550; res 4; amt 0; a 2 900 10; lfo tri 1/8t 7 cut; drv 5; bass 4; reset" },
            { "Wobble", "Dotted Line",       "1 16 sq 9; 2 8 saw +.05 5; cut 480; res 5; amt 0; a 2 900 10; lfo saw 1/8d 7 cut; drv 3; bass 4; reset" },
            { "Wobble", "Gate Keeper",       "1 16 saw 9; 2 8 saw +.06 7; cut 420; res 2.5; amt 0; a 2 900 10; lfo sq 1/16 6 cut; drv 2; bass 2; reset" },
            { "Wobble", "Random Access",     "1 16 saw 9; 2 16 sq +.04 6; cut 600; res 6; amt 0; a 2 900 10; lfo rnd 1/16 6 cut; bass 4; reset" },
            { "Wobble", "Half Time",         "1 16 saw 9; 2 16 saw +.18 9; 3 32 sq +0 5; cut 410; res 4; amt 0; a 2 900 10; lfo sine 1/2 8 cut; drv 6; bass 4; reset; wide 3" },
            { "Wobble", "Pump Room",         "1 16 saw 8; 2 8 sq +.05 6; cut 620; res 2; amt 0; a 2 900 10; lfo saw 1/4 7 cut; wide 3; bass 2; reset" },
            { "Wobble", "Slow Lava",         "1 16 saw 9; 2 16 saw +.12 8; cut 400; res 5.5; amt 0; a 8 900 10; lfo sine 1bar 7 cut; drv 3; bass 4; wide 4" },
            { "Wobble", "Siren Song",        "1 16 sq 8; 2 16 sq +.06 7; cut 480; res 3; amt 2; f 1 500 3; a 2 900 9.5; lfo tri 6 1.4 both" },

            //--- Soft: rund und leise
            { "Soft", "Felt Slippers",       "1 16 tri 10; 2 8 tri +.02 4; cut 480; res 0; amt 2; f 6 500 2; a 5 1200 7; rel; vel 5 6" },
            { "Soft", "Upright Shade",       "1 16 shark 9; cut 300; res .5; amt 3.5; f 2 340 .5; a 2 1500 0; rel; retrig; vel 5 6; noise pink .8" },
            { "Soft", "Warm Milk",           "1 16 tri 9; 2 16 saw +.03 4; cut 260; res .5; amt 2; f 20 800 2; a 14 1200 8; rel; vel 4 5" },
            { "Soft", "Low Cloud",           "1 16 saw 7; 2 16 saw +.08 7; cut 220; res 1; amt 2; f 160 1600 4; a 90 1500 8; rel; wide 5; drift 4" },
            { "Soft", "Lullaby",             "1 8 tri 8; 2 16 tri +0 8; cut 550; res 0; amt 1.5; f 4 600 2; a 6 1600 5; rel; vel 4 6; wide 2" },
            { "Soft", "Fretless Friend",     "1 16 shark 9; 2 16 tri +.03 6; cut 340; res 2; amt 3; f 25 500 3; a 8 1500 7; rel; glide 110; lfo sine 5 1 pitch; vel 5 5" },
            { "Soft", "Candle Wax",          "1 16 sq 8; 2 8 tri +.04 5; cut 200; res 1.5; amt 2.5; f 10 700 2; a 8 1200 8; rel; vel 5 5" },
            { "Soft", "Velvet Rope",         "1 16 wide 8; 2 16 tri +.04 8; cut 320; res 1; amt 2.5; f 4 450 2; a 4 1000 8; rel; vel 5 5; wide 3" },
            { "Soft", "Sleeping Car",        "1 16 tri 9; 2 8 saw +.03 3; cut 280; res 2; amt 1.5; f 40 900 3; a 20 1300 8; rel; lfo sine .3 2 cut; drift 4" },
            { "Soft", "Paper Lantern",       "1 16 narrow 8; 2 16 tri +0 9; cut 390; res 1; amt 2.5; f 3 380 1; a 3 900 5; rel; vel 5 6" },
        };

        Values build (const String& name, const String& text)
        {
            auto v = defaults();
            const auto fail = [&] (const juce::String& t) { presetErrors().addIfNotAlreadyThere (name + ": " + t); };
            for (int i : { s1, s2, s3 }) v[(size_t) i] = 0;
            v[res] = v[amt] = 0; v[vol] = 0;
            static const juce::StringArray waves { "tri", "shark", "saw", "sq", "wide", "narrow" }, feet { "lo", "32", "16", "8", "4", "2" },
                shapes { "tri", "sine", "saw", "sq", "rnd" }, syncs { "-", "2bars", "1bar", "1/2", "1/4d", "1/4", "1/4t", "1/8d", "1/8", "1/8t", "1/16", "1/16t", "1/32" };
            for (const auto& part : juce::StringArray::fromTokens (text, ";", ""))
            {
                auto t = juce::StringArray::fromTokens (part.trim(), " ", ""); t.removeEmptyStrings();
                if (t.isEmpty()) continue;
                const auto num = [&] (int i) { if (i >= t.size() || ! t[i].containsOnly ("0123456789.+-")) { fail (part); return 0.0f; } return t[i].getFloatValue(); };
                const auto pick = [&] (const juce::StringArray& list, int i) { const int k = list.indexOf (t[i]); if (k < 0) fail (part); return (float) juce::jmax (0, k); };
                const auto set = [&] (int p, float x) { const auto& d = defs()[(size_t) p]; if (x < d.lo || x > d.hi) fail (part); v[(size_t) p] = juce::jlimit (d.lo, d.hi, x); };
                const auto target = [&] (int i) { const auto w = t[i]; if (w == "cut" || w == "both") set (filMod, 1); if (w == "pitch" || w == "both") set (oscMod, 1); if (w != "cut" && w != "pitch" && w != "both") fail (part); };
                const auto k = t[0];
                if (k == "1")           { set (o1r, pick (feet, 1)); set (o1w, pick (waves, 2)); set (l1, num (3)); set (s1, 1); }
                else if (k == "2")      { set (o2r, pick (feet, 1)); set (o2w, pick (waves, 2)); set (o2t, num (3)); set (l2, num (4)); set (s2, 1); }
                else if (k == "3")      { set (o3r, pick (feet, 1)); set (o3w, t[2] == "rsaw" ? 1.0f : pick (waves, 2)); set (o3t, num (3)); set (l3, num (4)); set (s3, num (4) > 0 ? 1.0f : 0.0f); }
                else if (k == "cut" || k == "res" || k == "amt" || k == "bass" || k == "drift") set (indexOf (k), num (1));
                else if (k == "drv")    set (drive, num (1));
                else if (k == "wide")   set (width, num (1));
                else if (k == "k1")     set (key1, 1);
                else if (k == "k2")     set (key2, 1);
                else if (k == "f")      { set (fa, num (1)); set (fd, num (2)); set (fs, num (3)); }
                else if (k == "a")      { set (aa, num (1)); set (ad, num (2)); set (as, num (3)); }
                else if (k == "rel")    set (decay, 1);
                else if (k == "vel")    { set (velF, num (1)); set (velA, num (2)); }
                else if (k == "glide")  { set (glide, num (1)); set (glideOn, 1); }
                else if (k == "load")   { set (load, num (1)); set (loadOn, 1); }
                else if (k == "noise")  { set (noiseType, t[1] == "pink" ? 1.0f : 0.0f); set (noise, num (2)); set (noiseOn, 1); }
                else if (k == "retrig") set (trig, 1);
                else if (k == "low")    set (prio, 1);
                else if (k == "reset")  set (phase, 1);
                else if (k == "free3")  set (o3k, 0);
                else if (k == "osc3")   { set (modSrc, 0); set (modAmt, num (1)); target (2); }
                else if (k == "lfo")
                {
                    set (modSrc, 1); set (lfoShape, pick (shapes, 1)); set (modAmt, num (3)); target (4);
                    if (const int s = syncs.indexOf (t[2]); s > 0) set (lfoSync, (float) s); else set (lfoRate, num (2));
                }
                else fail (part);
            }
            return v;
        }
    }

    Values valuesFromLine (const juce::String& name, const juce::String& text) { return build (name, text); }

    std::vector<Preset> factoryPresets()
    {
        std::vector<Preset> all;
        for (size_t i = 0; i < std::size (lines); ++i)
        {
            const auto& l = lines[i];
            Preset p; p.name = l.name; p.category = l.category; p.v = build (l.name, l.text);
            for (auto& t : presetTrims) if (p.name == t.name) p.v[vol] = t.db;
            if (! categories().contains (p.category)) presetErrors().add ("Kategorie " + p.category);
            all.push_back (std::move (p));
        }
        return all;
    }
}
