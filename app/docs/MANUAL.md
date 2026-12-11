# CHOPPAH

CHOPPAH is a hands-on live breakbeat instrument for the M-VAVE FM-1. **The break is the instrument.** Load a recorded break, play its sixteen slices, reshape playback with performance controls, sequence sample events and perform through the effects. CHOPPAH is sample-only: it does not synthesize drum, bass or synth voices.

**Product identity and interaction authority:** [CHOPPAH Design System](../../docs/CHOPPAH_DESIGN_SYSTEM.md). This manual explains the player workflow; the design system defines the shared interaction and visual rules.

![CHOPPAH's slicer view while playing](img/screen-slicer.png "The slicer view")

---

## Contents

1. Install
2. The screens (and the screen reader)
3. Playing
4. The pads
5. Patterns and the sequencer
6. The FX chain
7. GLOBAL: connections, packs, pitch, reset (and the MIDI map)
8. The Slice Map: the break's kicks, snares and hats
9. The mixer
10. Pages and knobs
11. The control map
12. Saving
13. Troubleshooting

---

## 1. Install

**Try it first:** the emulator runs the same code in the browser, with sound, played with the mouse.

**Install:** open the install page in Chrome or Edge, connect the FM-1 by USB and press Install. While it writes,
the FM-1 says UPDATING and DO NOT UNPLUG: CHOPPAH's slice mark fills in amber with the bar. When it is done, the page
throws confetti. If the FM-1 runs M-VAVE's FM1 Open firmware, put M-VAVE's original firmware back first (M-VAVE's workbench, *Restore original*), then
install CHOPPAH.

![Updating: CHOPPAH's slice mark and the bar filling in amber, about a third written, and under it: go to choppah.app for packs](img/screen-updating.png "UPDATING")

## 2. The screens

At power-on CHOPPAH shows its mark, then the start screen: the loaded break drops in slice by slice while a light
runs through the buttons, they all flash as it completes, and PLAY blinks green. After two
seconds, or at once on any key, the **slicer view** opens. PLAY on the start screen also starts the break.

![The start screen](img/screen-start.png "The start screen")

The slicer view, top to bottom:

- **Header:** play or stop, the break's name (a split: both, "AMEN + THINK", alike; long names shorten to their
  first word), the pattern (P1–P16; "P2>" while P2 waits for the loop's end), and REC while recording. Tempo has
  its own TAP page; it is not repeated in the shared header.
- **Tabs:** the button you pressed (as printed on the panel), then the page's parts as tabs, the one you are on lit:
  the button again (or SELECT) goes to the next. On EDIT and FX the part edited shows at the right, "< SUB FX >".
  Opening a page, or turning to another part, says the same in the header for a moment: the button, then the part
  ("GLO PITCH", "EDIT KICK SUB FX", "FX SLOT 2 TREMOLO", "SEQ HAT"). The tabs sit right under the header on every
  page, tap tempo's too.
- **The break:** its waveform, the slice markers, the slice sounding lit, the playhead.
- **HOME's parts, under the waveform**: a slim row of PERFORM, SPLIT and GEN, with LOOP added only while a pack break
  is selected. The open part is lit; an active split or pack break's loop is amber. The part open has
  the rest of the screen to itself: HOME is the main screen. **SELECT walks the parts** and their items (SPLIT's
  MAIN and B), stopping at the ends; **HOME** again opens the next. The tab bar shows the part open and
  "< AMEN >", the break: **ALGORITHM changes it**.
- **Slice blocks** (PERFORM, GENERATOR): sixteen blocks, one per white key, each with its slice's waveform. The slice
  sounding is lit and a little bigger; a key held is outlined; a dot marks a key with a loop of its own (§3, key loops).
- **Pads:** the eleven black-key pads, lit while held.
- **Knobs:** the page's four knobs and their values.

**Shared control rules.** Every page has four physical knobs, K1–K4, and their assignments are contextual. Read the labels on screen; never assume a knob keeps the same meaning on another page or tab. When a context has more than four meaningful parameters, its primary tab and **MORE** tab are shown together and remain visible; selecting MORE changes the K1–K4 bank, and returning restores the primary bank. The labels and values always describe the active bank. The shared footer greys both the label and value for explicit OFF, NONE, bypassed and unavailable states. Bypassed FX settings remain adjustable; OFF styling is not an automatic lock. Body-level indicators should follow the same distinction without dimming unrelated controls. The enable/bypass control remains available. A greyed control is not the same as a selected control or a parameter set to zero.

**The rules.** **ALGORITHM changes the break** on every page except EDIT, where it zooms the timeline; while the
SCRATCH effect pad is held outside EDIT, it becomes the record's jog wheel. Tempo is set on the dedicated **TAP page**;
its current value stays visible at the header's top right, labeled BPM or EXT when an outside clock owns it.
**SELECT is the page's menu**: it picks what you edit on the page (an FX slot, a SEQ lane,
GLOBAL's part, HOME's parts, ARP's black keys). **PRESETS never changes the break**: it picks the FX effect,
the MIXER route's IN AT, or a pattern on the other pages; with SEL held it keeps the pattern action, except on
ARP where it selects the shown effect, loop or shot.
It no longer changes the break. **SEQ is where the pattern is sequenced**
(the break's steps and the kick, snare and hat lanes), **EDIT is your recordings** (the session editor: §5); the white keys play slices everywhere but SEQ, EDIT and ENV (tap tempo). **SEL +
PRESETS is the pattern on every page** but ARP (the shown key's effect, loop or shot). A page's button pressed again is its next part. **Hold SEL** to show the current page's combinations full screen with its shifted knob names and values; release SEL to return. **SEL + ENV** opens a feature guide
for the current page. It stays open as you navigate, describes each page and section, and closes in place when you press
SEL + ENV again. The guide is also advertised on the power-on screen. On SEQ or FX,
**SEL + LFO** stores the current pattern or master FX slot as A; make a change, then press SEL + LFO again
to swap between the stored A and the current B. The screen reader announces “A ACTIVE” or “B ACTIVE”.
Choosing a different pattern or FX slot stores a new A. Undoing an edit or moving FX slots invalidates the comparison; store A again to compare. The snapshot is temporary (RAM only) and is not saved by SAVE. **SEL + SAVE** swaps the last
supported edit back and forth (undo/redo): pattern steps and lanes, and a master
FX slot's settings. The control map (§11) shows all of it at once.

### The demo

Leave CHOPPAH alone for a minute while it is stopped (three minutes while it plays: the break plays on) and it goes
into its demo, five scenes of eight seconds each, in time with the tempo (with the break's own beat while it plays):

- **BARS:** the mark's sixteen bars bouncing to an Amen beat, kick low, snare in the middle, hats high.
- **WAVE:** the break's waveform scrolling under a playhead, a slice chopped out of line on each beat.
- **TUNNEL:** squares rushing out from the name, a white one every second beat.
- **WORMHOLE:** a wireframe tube of twisting rings rushing at you, its far end bending round to a glowing core;
  it lurches forward on each beat.
- **STARS:** slice blocks flying out of the screen.

The lights play along: a light runs round the buttons, and the keys follow the bars, the playhead, the tunnel
(outwards from the middle keys), swirl round with the wormhole or twinkle with the stars. Touch any key, button or knob and the page you left comes
back. That touch only ends the demo: it doesn't play a slice or start the break.

![The demo's scenes: BARS, WAVE, TUNNEL, WORMHOLE, STARS](img/screen-demo.png "The demo")

### Screen reader

CHOPPAH can read its screen aloud, for players who can't see it. Connect the FM-1 to a computer by USB, open the
[FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) in Chrome or Edge, and click Connect. The page
speaks with its own voice, or hands the words to your own screen reader (VoiceOver, NVDA, JAWS, TalkBack).

- When the reader connects, and whenever it asks, you hear the whole screen: the page and its part, the four knobs
  with their values, the break, the pattern, the tempo, and whether it is playing.
- A new page or part, a white key held (its loop or its slice effect) or a black-key pad held is said once it
  settles: its name, then its knobs. Letting go of a key or pad says nothing.
- A knob says its name and value when it stops turning. Every message on the screen is said (saved, cleared, next
  pattern, next break), and PLAY says play or stop.
- Warnings are heard whole: an FX slot bypassed for overload, nothing to undo.
- While SEL is held, the reader announces the current page's combinations and shifted knobs. SEL + SAVE announces the recovered edit; SEL + LFO announces when A is stored or swapped.

The words CHOPPAH sends are spelled out in full (CMPLX is complexity, R16 is the 1/16 roll pad, 3/16 is three
sixteenths); the list lives on this site and costs the FM-1 no space. The reader page needs nothing installed.

## 3. Playing

| Control | Does |
| --- | --- |
| PLAY | Play / stop. HOME + PLAY: back to bar 1 |
| White keys | Slices 1–16. Playing: at the next snap point (GLOBAL: 1 slice, an 8th on the 2-bar breaks, by default; OFF, 1/8 … 4 slices). Stopped: at once. Held: the key loops (below), playing or stopped |
| ALGORITHM | Next / previous break on every page except EDIT (timeline zoom); while the SCRATCH effect pad is held outside EDIT: jog the record (§4) |
| ENV | **Tap tempo**, a page of its own (below) |
| SEL (held) | Full-screen combinations for the current page and its shifted knob assignments; release SEL to return |
| SEL + PRESETS | The pattern; on ARP, the shown pad's effect or loop / shot selection instead |
| SEL + SAVE | **Undo** the last pattern wipe (SEL + ARP, SEL + REC, a drum lane's FILL, CLR / 4X4 or COPY); again: redo |
| OCT− / OCT+ | Pitch in semitones (hold to go faster). Both: back to 0 |
| PRESETS | Its existing page-specific selection job; it no longer changes the break. SEL + PRESETS retains the pattern / object-selection actions |
| SEQ · REC | The sequencer; REC arms the recorder: everything played goes into the pattern, the take running on from pattern to pattern (§5). SEL + REC: clear the pattern |
| MIDI notes | Notes 48–63 (C3–D#4) play slices 1–16, held like the white keys; 64–74 (E4–D5) press black keys 1–11 (on HOME the performance pads, on ARP the effect pads; SEL + the note holds an ARP pad); 24–35 (C1–B1) pick the break; 36 a kick slice, 38 a snare, 42 / 44 / 46 a hat, 37 / 39 a perc one (the Slice Map's, §8). Any channel, or the one set on GLOBAL's CHANNEL part: the whole map is in §7, [MIDI map](#midi-map) |
| SELECT | The page's menu; on HOME its parts and their items (above). |
| ALGORITHM | The next or previous break: its name shows at once (amber in the header) and, while playing, it comes in at the next bar; stopped, at once. AMEN (The Winstons), DRUMMER (James Brown, Funky Drummer), THINK (Lyn Collins), COLD SWEAT (James Brown), APACHE (Incredible Bongo Band): 2 bars each (AMEN: the record's bars 3 and 4, the crash in the second), played at the tempo you set. Breaks of your own, when there are some, come first ([Your own breaks](#your-own-break)) |
| MASTER | Volume |

### Your own breaks

<a id="your-own-break"></a>Beside the six built in, the FM-1 holds a **pack** of breaks of your own: up to sixteen.
Make it on the site's [Your breaks](https://choppah.app/breaks/) page, in Chrome or Edge on a
computer:

1. **Load a sample** of your own: a drum loop of whole bars, in any format the browser plays. Or pick one from the
   library (From the library): Cyberworm's sixty royalty-free Amens, each with its tempo and bars, and a search. The page guesses how many bars it is from its length
   (pick another number if it guessed wrong, or type the tempo), and you pick which two bars to use. A tempo under
   95 BPM is doubled when the sample comes in (a two-bar loop at 175 would otherwise be taken for one bar at 87.5);
   ×2 and ÷2 change it.
2. **Hear it chopped**: the page makes the break exactly as the built-in ones were made (levelled to match them, at
   22.05 kHz, sixteen slices snapped to the hits) and plays what the FM-1 will play. Play loops it, a slice or the
   keys 1–8 and Q–I play one slice, Chop rearranges the slices every bar, and the slider previews it at another
   tempo. **Place the slices yourself** if a hit is cut early or late: drag a slice's start on the waveform, and
   place it exactly in the close-up below (60 ms either side), or with ← and → (1 ms; Shift: 10 ms). Each move
   plays the slice. **Warp to the grid** tightens a loose loop: each slice's start becomes a warp marker, pulled
   onto its grid line (every slice an eighth apart), and the sound between is stretched or squeezed to fit, its
   pitch kept and each hit's attack untouched. Place the slices on the hits first, then warp; you go on moving them
   on the original, and hear and send the warped break.
3. **Add it to the pack**, and make the next. **Add these to the pack** in the library adds every break the search
   shows (search "amen0", say, for Cyberworm's numbered ones). The pack lists them in the order the FM-1 will: rename
   one, move it up or down, hear it, take it out.
4. **Connect** the FM-1 by USB, **stop** CHOPPAH, and **send the pack**. A full pack takes about half a minute. The FM-1
   shows it arriving: RECEIVING PACK and the pack's name over a tunnel rushing at you, faster as the bar under the name
   fills (the white keys fill with it), then PACK LOADED, and the slicer with the pack's first. Touching the FM-1
   while it comes only hides the screen (the pack keeps coming; PLAY would stop it); if the send dies, it says PACK
   NOT LOADED after a few seconds.

The flash has **344 KB** for your breaks, in two banks (252 KB and 92 KB; the page lays the pack out over them and
shows how full each is). A two-bar break takes about 5,300 KB ÷ its tempo at the pack's **quality**: at 22.05 kHz,
as the built-in breaks, about ten breaks at 170 BPM; at 16 kHz a third more; at 11.025 kHz (duller) all sixteen.
The quality is for the whole pack; a break under 99.4 BPM is kept at a slightly lower rate still, to fit its two
bars. If the pack doesn't fit, the page says by how much.

On the FM-1 your breaks come **first** (ALGORITHM: yours, then the six built in), and the pack's first is **the
break CHOPPAH starts with** every time it is switched on. Sending a pack replaces the one there. Connected, the page
lists the FM-1's breaks; **Bring them here** puts them in the pack to hear, reorder, add to and send again, and
**Delete** takes them off (the built-in breaks stay). The pack also stays in the browser until you clear it, and
**Export** saves it as one file (.chpk: the breaks and all the pack's settings) to keep or share; **Import** reads one
back (an older .chb too). Your breaks stay through updates
of CHOPPAH, and RESET ALL keeps them. A CHOPPAH 1.4 or 1.5 takes one break: the page sends the pack's first.

### Packs: a break's own loop, the pack's colours and overlay (1.7)

<a id="packs"></a>A pack made in the **pack builder** (the [Pack builder](https://choppah.app/breaks/) page, also on
[choppah.app](https://choppah.app/), where the [pack hub](https://choppah.app/hub/) keeps and shares packs) carries
more than breaks, and CHOPPAH 1.7 plays all of it:

- **Each break's own loop**: a window of it (2 bars, 1 bar, ½ bar, ¼ bar, from any step) repeated over the two bars,
  so the loop, the generator and the sequencer play the window; its level, its pitch and swing on top of
  yours, its tempo, and slices marked by hand as kicks, snares, hats or percussion (over the Slice Map's own).
- **Its colours**: the screen in the pack's theme while one of its breaks plays; a built-in break brings amber back.
- **An overlay**: a longer loop (4, 8 or 16 bars; a bass line, chords, a vocal: the rest of the track the breaks came
  from) under its breaks, on the bars, with the tempo. It has its own fader on the MIXER (LOOPS), goes into the FX
  chain where ROUTE says (§9), slows with HALF and the TAPE STOP and stops with the transport; nothing
  else of the pads touches it. Under a built-in break it is quiet.
- **Its sound and its patterns** (1.11): the FX chain (every slot with its MORE and MOD pages, MB COMP's bands, the
  chain's wet, the DJ filter, the FILTER and DUB pads), the slices' set-up (each white key's loop and each slice's own
  effect, as a key held and FX set them) with the HOME pads' own settings, and the 16 patterns: the recorder's takes
  and the drum lanes. When the pack comes in they are yours to play, change and SAVE; a pack without them leaves your
  own as they were. **Installing a pack that carries patterns replaces yours**: keep them first in a snapshot on the
  hub, or in a pack of your own (the hub's **Take sound and patterns from the FM-1**).

With a pack break selected, **HOME after GENERATOR** opens **LOOP**, its own loop to change on the FM-1. LOOP is absent
for built-in breaks; changing to one while LOOP is open returns HOME to PERFORM:

| Knob | Sets | |
| --- | --- | --- |
| K1 LENGTH | 2 BARS · 1 BAR · 1/2 BAR · 1/4 BAR | The window, repeated over the two bars |
| K2 FROM | STEP 1–32 | Where the window starts |
| K3 PITCH | −24 … +24 | Semitones, on top of the global pitch |
| K4 GAIN | −24 … +12 dB | Its level |

The break follows at the next bar (stopped: at once). **SEL + a knob** brings the pack's own back. SAVE keeps your
changes for that pack; the builder's **Pull the changes from the FM-1** (and its Send, when you send the same pack
again) takes them back into the pack. Built-in breaks play as they are.

### The split

<a id="split"></a>**HOME again** (after PERFORM) opens the SPLIT: two breaks in one loop.
Bar 1 is a bar of break A (the break ALGORITHM picks), bar 2 a bar of break B. White keys 1–8 are A's slices, 9–16
B's. B is played at A's tempo: its bar is repitched to the length of A's, as an old sampler would, so the two stay in
time whatever their own tempos. (Until 1.5.1 the split was GLOBAL's third part; until 1.9, HOME's third, after the GENERATOR.)

![HOME's SPLIT part: Amen in bar 1, Think in bar 2](img/screen-split-home.png "HOME: SPLIT")

| Knob | Sets | |
| --- | --- | --- |
| K1 MODE | OFF · BAR · BEAT · ROLES · PHRASE · ROULETTE | How A and B share the loop (below). Any mode but OFF turns the split on: the break becomes the two at the next bar (stopped, at once); the header shows both, "AMEN + THINK" |
| K2 BREAK B | Any break | The break in bar 2 (at first, the one after A) |
| K3 BAR A | BAR 1 · BAR 2 | Which of A's two bars plays |
| K4 BAR B | BAR 1 · BAR 2 | Which of B's two bars plays |
| SEL + K1 OPTION | the mode's own | BEAT's grid, ROLES' roles, PHRASE's bars, ROULETTE's bars (below) |
| SEL + K2 B TEMPO | FIT · KEEP PITCH · MIDDLE · B LEADS | FIT: B repitched to A's bar (the split as it always was). KEEP PITCH: B keeps its pitch, each of its slices put where its hit falls in A's bar (cut short where B is slower, a gap after where it is faster, the way a sampler's chops do). MIDDLE: both repitched halfway, the tempo between theirs. B LEADS: A repitched to B's bar: B's tempo |
| SEL + K3 B PITCH | −12 … +12 st | B alone up or down, its slices kept on their hits |
| SEL + K4 B LEVEL | AUTO · −12 … +6 dB | B's level against A's; AUTO matches the two |

While SEL is held, the foot names SEL's four knobs and their values; the panel shows B's settings all the time. In the SPLIT view, each half is marked **LIVE**, **SOLO** or **MUTED** (or **OFF**); a break change waiting for its bar line is marked **NEXT BAR**. The header still names the selected A and B breaks.

![SEL held on the SPLIT: the foot shows the option and B's tempo, pitch and level](img/screen-split-sel.png "SEL + the SPLIT's knobs")

**The modes.** BAR is the split as it has always been; the rest lay the same two bars out another way. Each change
comes in at the next bar (stopped, at once).

| MODE | Plays | SEL + K1 |
| --- | --- | --- |
| **BAR** | Bar 1 is A, bar 2 is B | — |
| **BEAT** | The two take turns inside the bar: bar 1 A B A B, bar 2 B A B A, each part a quarter (or a half, or an eighth of the bar) | 1/4 · 1/2 · 1/8 |
| **ROLES** | A drum swap: bar 1 keeps A's groove with B's hits of the role (its snares, say), bar 2 B's groove with A's. The roles are the Slice Map's (K S H P on the slice blocks) | SNARES · KICKS · HATS · KICKS + SNARES |
| **PHRASE** | The two bars in a phrase's order, bar by bar from PLAY: A A A B (the switch-up at the end), A A B B, A B A A, or seven of A and one of B | A A A B · A A B B · A B A A · 7 + 1 |
| **ROULETTE** | A new break B from the bank every few bars while it plays (never A, never the one playing); its name is shown when it comes in | 8 BARS · 4 BARS · 16 BARS |

![BEAT: the quarters of the two breaks taking turns](img/screen-split-beat.png "SPLIT: BEAT 1/4")

In every mode the place where A meets B fades out over about a millisecond, so the seams don't click. In PHRASE a key
still latches its bar (the phrase waits), and SEL + a key gives the bars back to the phrase.

![PHRASE A A A B, in bar 4: B](img/screen-split-phrase.png "SPLIT: PHRASE")

Playing a split:

- **PERFORM shows the two breaks**: with the split in, the top waveform goes and the parts' row moves up under the
  tabs; under it each half is one waveform as big as the screen allows (keys 1–8 on top, 9–16 below), drawn as the
  top one, on black: its slices ticked, each with its roles (K S H P), the slice sounding lit, a key held framed, its own playhead.
  A small label on its left names it ("A AMEN", "B DRUMMER") and lights while that half is latched; the other half
  dims to a quiet silhouette, though a slice that sounds in it (from MIDI or the sequencer) still lights amber.
- **A key latches its half.** Press a key of A (1–8) and from the next bar line the loop rounds bar 1 alone; a key of
  B (9–16), bar 2 alone. Switch between them on the fly: the change always waits for the bar line, so it lands in
  time. The loop's own slices (the pattern's, the generator's, RANDOM's) stay in that half.
- **SEL + a key** plays A then B again.
- **ALGORITHM changes the break of the bar looping alone**: with bar 2 latched it turns break B, otherwise break A. The new break comes in at the next bar, as any break change, and the latch
  stays, so you can keep one bar going and swap the break under it.
- **A key of each half held plays both, layered**: the second key loops on voices of its own over the first. One key
  a half: another key in the same half takes that half over, as ever. A key held while one of the other half is held
  doesn't change the latch. The pads (rolls, REVERSE's flip) work on the first key; the layer follows the
  tempo, HALF, REVERSE's speed, the tape stop and its own key's pitch.
- The waveform marks where B begins (amber) and names A and B (the half asked for in amber); the half not playing
  is dark, and a layer's slice is lit beside the key's.
- **The split view**: whenever a slice of each break sounds at once (the keys above, a quick press of each, or the
  same notes from MIDI or a pattern), on any page where the white keys are the slices, the key's view tears on a
  diagonal straight away: A's loop top left in amber, B's bottom right in orange, each lit as far as it has played.
  Every time a loop comes round its waveform jerks sideways and strips of colour tear across the whole screen for a
  moment. Let one key go and the other's own view comes back.

![Bar 2 (Think) alone: bar 1 is dark](img/screen-split.png "The split, bar 2 latched")

![A key of A held, a key of B layered over it: the split view](img/screen-split-layer.png "The split view")

Bar 1 and bar 2 share the one break buffer, so each half is a bar: a split holds two bars, as any break. Bluetooth
audio out (to headphones and speakers) was taken out to make room for it (v1.5).

### Tap tempo

**ENV** opens TAP TEMPO, which takes the whole screen: the tempo on an LED display, a metronome swinging in time (its
bob lights on each beat, white on the bar's first; BEAT counts 1–4 while playing), this run's taps beside the display. Tap **ENV again** in time, or **any white key** (the keys flash on the beat). The tempo follows
from the second tap and settles as you go on (the average of the last eight taps); each tap flashes the display and
sends a ripple out from the metronome.
Stop for 2 seconds to start a new count; a tap far off the pace starts a new count from the tap before it. **K1** sets
the tempo a BPM at a time, **K2** a tenth, **K3** halves it (left) or doubles it (right), **K4** is the
metronome's **CLICK** level, OFF (the start) up to 100 %: a short tick on every beat while playing, higher on the
bar's first, dry over everything (not through the effects), kept with SAVE. Following an outside clock,
it says EXT CLOCK and waits.

![TAP TEMPO: 160.0 BPM on the LED display, six taps, the metronome on the second beat, a tap's ripple](img/screen-tap.png "TAP TEMPO")

![A slice held](img/screen-held.png "Slice 10 held")

### Key loops

Hold a white key and it loops: a window that starts in its slice plays again and again in time, until you let go
(playing, the break carries on from there; stopped, it ends with the window). Held for a moment, the slice blocks
give way to **the key's view**: its window zoomed to the screen's width, the part this repeat has played lit (from
the right when it runs backwards), the playhead, the slice lines inside the window, this repeat's progress and a dot
for each repeat. A quick tap plays the slice once and keeps the blocks. On a screen with no waveform at the top (a
split on HOME, ARP, FX, the mixer, TAP) the key's view takes the whole screen, its waveform taller; held, it always
comes first: nothing else draws over it until you let go.

While the key is held, **K1–K4 set its loop**, for that key only (SAVE keeps them; a key with a loop of its own has a
dot on its block):

| Knob | Sets | Range |
| --- | --- | --- |
| K1 LENGTH | How long the window is, shown as music for this break | 1/8 of a slice … 16 slices (2-bar breaks: 1/64 … 2 BAR), with the jungle chops between: **3/16** after 1/8 and **3/8** after 1/4 (1.5 and 3 slices) |
| K2 PITCH | The key's own pitch, on top of OCT | −12 … +12 semitones |
| K3 START | Where in the slice the window starts | 0 … 94 % of the slice |
| K4 MODE | LOOP · PING-PONG (every other repeat backwards) · REVERSE · ONE SHOT (once, then quiet while held) | |

SEL while a key is held puts its loop back to one slice, no pitch, from the start, LOOP. With several keys held the
last one pressed loops; let it go and the lowest still held takes over. Pads still work on top: REV turns the loop
round, a ROLL takes it over while held (DOUBLE and GLITCH wait until the key is let go).

![A key held: a half-bar ping-pong loop](img/screen-keyloop.png "Key 5 held, 1/2 bar, ping-pong")

### Slice effects

Every slice can have an effect of its own, there whenever that slice plays: in the loop, from its key, in a roll.
Hold the key and press **FX**: K1–K4 turn from its loop to its slice's effect (FX again turns them back; the knobs
stay on the layer you left them on for the next key). A block whose slice has an effect shows its tag (LP, HP, CR,
DR, RM, EC, VB; LV for a level alone). SEL while held resets the layer shown.

| Knob | Sets |
| --- | --- |
| K1 EFFECT | OFF · LO-PASS · HI-PASS · CRUNCH · DRIVE · RING MOD · ECHO (throws the slice into the DUB) · VERB (throws it into the reverb) |
| K2 AMOUNT | How much: darker, thinner, crunchier, harder, the ring's pitch, the throw's level |
| K3 TONE | The filters' resonance, RING MOD's mix |
| K4 LEVEL | The slice's own level: accents, or ghost notes of single hits |

ECHO and VERB throw only that slice: put a DELAY (DUB) or a REVERB in the FX chain with its MIX low, and only the
slices you marked ring out, the classic dub throw. (Without a DUB in the chain, ECHO goes into the DUB pad's delay.)

![Key 5 held, its slice effect: LO-PASS at 80 %, level 80 %](img/screen-slicefx.png "A slice effect")

## 4. The pads

The black keys, left to right, act while held and combine. While a pad is held, the slice blocks give way to an
animation of what it does, and **K1–K4 tune that pad** (the foot shows its settings; SAVE keeps them). On a screen with
no waveform at the top (a split on HOME, ARP, FX, the mixer, TAP) the animation takes the whole screen, as a held
slice's loop view does, and nothing draws over it while you hold the pad. DUB always fills the area from 44–191 on
every page, covering the waveform while held; the waveform returns when DUB is released:

| Pad | Does | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- | --- |
| R8 · R16 · R32 | Roll from the next 16th | Rate (1/4 … 1/64, triplets) | Decay: DOWN (each repeat quieter) or UP (a swell up to full) | Pitch a repeat: −12 … +12 semitones in tenths (0.1 a detent, 0.5 when turned quickly), up to three octaves in all | Level of the repeats (5–100 %: low for ghost notes) |
| REV | Reverse | Speed | | | |
| GLT | Glitch: the bar cut into parts on the grid, each part its own treatment, from the next part (below) | Grid (1/16, 1/8, 1/4) | Length (1 or 2 bars) | Amount (the parts treated, 0–100 %) | Pattern (1–99) |
| HLF | Half speed, or DOUBLE: the loop twice (or three or four times) as fast, on the grid, from the next 16th; let go and it is back in phase | Mode: HALF or DOUBLE | HALF: speed. DOUBLE: rate (x2, x3, x4) | DOUBLE: style, CHOP (the slices cut short, the pitch kept) or SPEED (faster and higher, like a 45 on 33) | HALF or DOUBLE: pitch, −12 … +12 semitones (independent settings) |
| STP | Tape stop; let go and it spins back up. In SCRATCH mode: the record under your hand (below) | Mode: TAPE (the tape stop) or SCRATCH | Stop time (beats) | Spin-up (16ths) | |
| GAT | Gate | Rate (1/8, 1/16, 1/32) | Length | | |
| RND | Random slices, by its MODE (below) | Mode: SHUFFLE, DRIFT or TWIST | Amount (the steps rolled) | Random pitch (0–12 semitones) | DRIFT: range (1–8 slices). TWIST: twist (0–100 %) |
| FLT | Throws the DJ filter | Target (LP … HP) | Resonance | Speed | |
| DUB | Throws the break into its own stereo dub delay; the echoes ring on. Its settings, line and tail are its own, whatever the FX chain holds | Preset (12, from CLASSIC DUB; `*` once edited) | Feedback (0–98 %) | Tone | Mix |

**GLITCH.** Hold GLT and the bar is cut into parts on the grid (K1: eighths by default), and each part gets its own
treatment, the glitch-hop way: **STUT** repeats its first 1/32, **BUZZ** its first 1/64, **CRSH** crushes it (fewer
bits, a lower rate), **DOWN** and **UP** bend its pitch an octave across it, **REV** plays it backwards; the rest stay
as they are. Which part gets what is a pattern: K4 PATTERN picks another, K3 AMOUNT how many parts are treated, K2
LENGTH whether it repeats every bar or every two. It starts at the next part's beginning and follows the grid, so
every treatment lands on the beat; let go and the loop is back in phase at the next 16th. The screen shows the parts
side by side, each drawn as its treatment does it, its tag on top, and the one playing lit.

**RANDOM.** Hold RND and each step rolls the dice (K2 AMOUNT: how many steps), with a random pitch up to K3's
semitones. K1 MODE says what the dice can do, and each mode has its own picture:

- **SHUFFLE** plays any slice. The screen is a roulette wheel: the slices round it as spokes, and on each roll the
  ball spins once round and slows into the new slice's pocket. The slice it landed on is drawn big at the right,
  raised or lowered by its pitch.
- **DRIFT** stays close to the groove: each roll moves 1 to K4 RANGE slices away from where the loop is (round the
  break's end, or inside the split's half when one is latched). The screen shows the slices along the bottom, the
  playhead where the loop would be, and an arc from there to the slice played, as high as the jump is far; the last
  few fade behind it, with the jump and how many of the last 16 steps were rolled.
- **TWIST** plays any slice and, K4 TWIST % of the time, twists it: **REV** backwards, **RPT** the last rolled slice
  again (a stutter), or **X2** two hits in the step. The screen is a slot machine: SLICE, PITCH and TWIST reels
  spin on a roll and stop one after another.

Steps that aren't rolled play the loop as it is (ON GRID).

![RANDOM in SHUFFLE: the roulette](img/pad-random-shuffle.png "SHUFFLE") ![RANDOM in DRIFT: the jumps](img/pad-random-drift.png "DRIFT") ![RANDOM in TWIST: the reels](img/pad-random-twist.png "TWIST")

**SCRATCH.** Set STP's K1 to SCRATCH and the pad becomes your hand on the record. Hold it and the break stops
under your hand, silent (a stopped record makes no sound). **Turn ALGORITHM** and the record moves with it: forward
plays the break forwards, back plays it backwards, as fast as you turn (a detent is half a 16th of the record; the
record glides between the knob's clicks). Flick it for a chirp, drag it slowly for the groan. **The other black
keys are the crossfader** while you hold STP: press one and the sound cuts, let go and it opens, so you can play
transformers and flares by hand (they don't do their own effect meanwhile). Let go of STP and the record spins back up
in the Spin-up time and lands on the beat: the loop counted on underneath. Stopped, the record plays where the break
was, and fades when let go. The screen shows the record from above: the break's waveform round it once, turning as it
turns, the part under the needle lit, the amber label's cue line on bar 1, the speed (`>` forwards, `<` backwards)
and the fader.

![GLITCH held: the bar's parts, each its treatment](img/pad-glitch.png "GLITCH held")
![HALF SPEED in DOUBLE: the loop folded into the width, racing past the playhead](img/pad-double.png "DOUBLE")
![SCRATCH: the record under your hand, ALGORITHM moving it](img/pad-scratch.png "SCRATCH")

![ROLL held: the caught slice repeating, each copy quieter, RATE / DECAY / PITCH on K1-K3](img/pad-roll8.png "ROLL held")
![TAPE STOP held: two reels slowing down](img/pad-stop.png "TAPE STOP held") ![DUB held: echoes marching out](img/pad-dub.png "DUB held")

## 5. Patterns and the sequencer

CHOPPAH holds **16 patterns**. Each is a **recording**: everything you play over it, as you played it. A pattern
also has three drum lanes of 16 steps (kick, snare, hat) that repeat every bar. A drum lane's hit puts a slice of the
break in the loop's place on that step: the first one the [Slice Map](#slice-map) heard as a kick, a snare or a hat.
The break has one voice, so nothing is laid over it: the hit cuts the loop there (a snare wins over a kick, a kick over
a hat on the same step), and the loop goes on after it. A break without a hat leaves the loop's own slice on the HAT
lane's steps. **PRESETS** picks the pattern on SEQ (SEL + PRESETS on most pages); while playing, the next one starts when the one playing
ends (the header shows "P2>").

**REC** arms the recorder (the header shows REC). Stopped, **PLAY** starts the take; playing, it starts with the next
pattern. Everything you play goes in, at the moment you played it: every slice key down and up (so a key held loops
and a key pressed again reloops exactly as you did it), the pads, SCRATCH's hand, ARP's shots, its loops tapped or held
on and off, its effect keys held or latched, the split's half latched, MIDI notes, and
every knob you turn that is the sound (the gate, the DJ filter, the FX chain, a pad's or a key's settings, the tempo,
the break itself). A pattern is two bars (the break's length; EDIT's BARS changes it); when it ends, **the take runs
on into the next pattern**, so a long take fills pattern 1, 2, 3 ... **REC** again (or STOP) ends it, and the take's
last pattern leads back to its first, so **PLAY** plays the whole take round. A take also keeps how CHOPPAH was set
when it began (the break, the FX, the pads, the filter ...), so it plays back as it was played whatever you changed
since; STOP gives you your own settings back. A take records over the patterns it runs into.

What you hear back is what you played: each event lands on the same audio block (5.8 ms) it landed on when you played
it, the finest the FM-1 has. **QUANT** (SEQ K3, EDIT) moves the hits that much of the way to the nearest 16th as they play;
the recording keeps your timing, so turning it back gives it back. 16 patterns share room for about 1,900 events
(a key is two, a knob turn a few a second while it moves); SAVE keeps them all.

**SEQ** opens the sequencer. **SELECT** (or **SEQ again**) picks what the white keys edit:

![SEQ: pattern 1, a bar's 16ths, the hits recorded on them (the slice played), one picked; the kick, snare and hat lanes below](img/screen-seq.png "The SEQ page")

| Lane | White keys | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- | --- |
| HITS 1-16, HITS 17-32 | Pick a 16th of the bar (outlined) | SLICE: the hit's slice; turned left past 1 it goes; on an empty 16th, a new hit (a 16th long) | NUDGE: the hit (and its release) earlier or later, a twelfth of a 16th a detent | QUANT: 0–100 % (the pattern's) | Left: the hit away |
| KICK, SNARE, HAT | That lane's 16 steps, on and off | FILL: 0–16 hits spread evenly from the downbeat (Euclidean) | ROTATE: the lane a step later (right) or earlier | Left CLEAR, right four on the floor | COPY the previous pattern's lane |

HITS shows a bar's 16ths, each the slice of the key hit recorded on it, marks under it for the rest played there
(a pad red-orange, the layer white, a knob grey), the 16th playing lit. The lower strip shows all three drum lanes.

**You hear what you edit** while the FM-1 is stopped: picking a 16th plays its hit (its slice, at its velocity), K1
SLICE and K2 NUDGE play the hit as it is now, and a drum step put on plays its role's slice (the Slice Map's kick,
snare or hat). An empty 16th or a step taken off stays quiet; while playing, the pattern is the sound. Hearing a hit
records nothing.

**SEL + REC** clears: on SEQ's HITS the key hits (the rest of the recording stays), on a drum lane that lane, on any
other page the whole pattern. **SEL + SAVE undoes** a drum lane's edits (FILL, CLR / 4X4, COPY, a step); press it
again to redo. SEL + ARP shuffles the loop's slices for now (record it to keep it). SAVE keeps all 16 patterns.

### EDIT: the session roll

**EDIT** opens on **SESSION**, a full 128-bar overview made from 16 fixed eight-bar pattern slots. Compact **SL**, **FX** and **AUTO** rows show activity; empty tracks are hidden. Shorter patterns leave the unused part of their slot blank, and empty slots keep their place. Bar guides divide the timeline, with stronger pattern boundaries and no horizontal track gridlines. The navigation line shows the selected **BAR n / 128**.

On EDIT, **ALGORITHM zooms the horizontal timeline**: the session overview narrows from 128 to 64, 32 and 16 bars. The 16-bar level is eight page-aligned windows; the page number is shown beside the zoom label. Further zoom opens the selected pattern and continues from its full configured length down through bars, beats and 16ths. One final detent
opens **SUPERZOOM**, which removes the page header, tabs, effect pads and their padding; the editor fills the display
above a compact K1–K4 label strip. The selected lane header adds `EDIT` so event-edit mode stays visible there.
The ruler labels bars at the visible scale, and slice events show their waveforms
once the view is at one bar or closer. Each waveform uses a bright complementary accent against its slice bar, so it
stays distinct from both the fill and the black grid. The playhead stays in view when the active pattern is playing. On every other
page ALGORITHM keeps its break-selection job.

At SESSION overview zoom, SELECT stays in **SEL NAV** and walks absolute bars 1–128; REC is immediately before bar 1. White keys still select P1–P16 and jump to the start of that pattern's eight-bar slot. Once the view zooms past a full pattern, SELECT changes to **SEL EDIT**: it selects the next event in the focused track and centers that event in the viewport. The same mode applies when zooming deeper inside PATTERN or BAR; zoom back to a full-item view
to restore navigation. The selected event is highlighted and named in the breadcrumb. K1–K4 show its edit menu
(slice/pad, nudge, length, velocity/value); SEL + K4 deletes or copies it. Empty focused tracks offer ADD HIT.

![EDIT SESSION: overview layout reference](img/edit-zoom-overview.png "EDIT: SESSION OVERVIEW")
![EDIT SESSION: zoomed timeline layout reference](img/edit-zoom-4-patterns.png "EDIT: TIMELINE ZOOM")
![EDIT SESSION: selected pattern with SEL NAV](img/edit-zoom-pattern.png "EDIT: PATTERN NAVIGATION")
![EDIT EVENT: selected waveform with the contextual edit menu](img/edit-zoom-event.png "EDIT: EVENT SELECTED")
![EDIT EVENT: viewport recentered on the next selected waveform](img/edit-zoom-event-follow.png "EDIT: EVENT FOLLOW")
![EDIT SLICES: close timeline with slice waveforms](img/edit-zoom-waveform.png "EDIT: WAVEFORM DETAIL")
![EDIT SUPERZOOM: multiple slice waveforms in the full-screen timeline above compact knob labels](img/edit-zoom-super.png "EDIT: SUPERZOOM")

While stopped, white keys 1–16 select P1–P16. While playing, tap another pattern to queue its launch; tap that flashing
pattern again to cancel. Hold a queued pattern to latch it as a loop. Hold the looping pattern again to leave the loop
at its next edge and continue through the route. The active pattern key stays lit, the queued key flashes, and patterns
with recordings or a place in a custom chain glow dimly. Hold SEL and tap white keys to add them to a custom chain in
order; tap a marked pattern again to remove it. Chain positions appear in the pattern headers.

Zoom levels are **SESSION** (128 bars) > **PATTERN** (the selected slot's configured bars) > **BAR** (its 16ths) > **EVENT** (one recorded event). At those
closer levels, the three tracks use an accordion: **FX PADS** shows held effects as time blocks and effect-state
changes as points, with four related brand-color groups across its pad rows; **SLICES** shows slice rows from bottom
to top; at close zoom while stopped it folds rows with no visible hits to give the remaining hits more height. During
playback, the used rows stay stable across the pattern. **AUTOMATION** groups break, tempo, FX, pad, slice, filter,
generator, layer and other changes on named rows. Automation row colors keep neighboring categories distinct. The grids show beat guides without
horizontal track gridlines. The open track uses the full track body; the other two headers compress.

Slice labels use the Slice Map's KICK, SNARE, HAT or PERC roles instead of numbers; multiple roles get compact K/S/H/P
tags, and unassigned slices stay blank. Labels and colors follow the active break's Slice Map, refreshing when a
recorded break change takes effect. EDIT zooms in and SEL + EDIT zooms out. **SEL + SELECT** chooses the open track.

![EDIT SESSION: compact 128-bar overview layout reference](img/edit-roll-overview.png "EDIT: SESSION OVERVIEW")
![EDIT SESSION: queued P5 launch while P1 plays](img/edit-roll-launch.png "EDIT: QUEUED PATTERN LAUNCH")
![EDIT FX PADS: effect rows grouped by color](img/edit-roll-fx-pads.png "EDIT: FX PADS")
![EDIT SLICES: Slice Map labels and role-colored rows](img/edit-roll-slices.png "EDIT: SLICES")
![EDIT AUTOMATION: named change rows](img/edit-roll-automation.png "EDIT: AUTOMATION")

| Level | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| SESSION | LAUNCH: NOW, BEAT, BAR | ROUTE: ORDER, LINKS, CHAIN | LOOP: 1 BAR, 2 BARS, 4 BARS, PATTERN | FX: temporary master wet mix; **SEL + K3** picks COPY / CLEAR TRACK / CLEAR PATTERN / CLEAR SESSION, **SEL + K4** runs it |
| PATTERN | BARS: 1, 2, 4, 8 | NEXT | QUANT | TOOLS: DOUBLE, CLEAR TRACK, CLEAR PATTERN, BAKE QUANT, COPY; **SEL + K4** runs the selected tool |
| BAR | SHIFT: its events earlier or later | – | **SEL + K3**: clear or copy the bar | – |
| SESSION, REC item | SOURCE: BOTH, PANEL, MIDI | MODE: NEW, MERGE, REPLACE | LANES: ALL, FOCUS, SLICES, FX PADS, AUTOMATION | COUNT-IN: OFF, 1 BAR, 2 BARS |
| EVENT, slice hit | SLICE (or a white key) | NUDGE | LENGTH | VELOCITY; **SEL + K4**: delete / copy |
| EVENT, FX pad | PAD | NUDGE | LENGTH | **SEL + K4**: delete / copy |
| EVENT, automation | PARAM | NUDGE | LENGTH when held | VALUE for a setting; **SEL + K4**: delete / copy |
| EVENT, empty 16th | ADD HIT (the slice used last) | – | – | – |

CLEAR TRACK removes the open track's events from the current pattern. CLEAR PATTERN also removes that pattern's
recording settings; CLEAR SESSION removes recordings from all 16 patterns. SESSION FX changes the whole-chain wet mix
temporarily and restores the saved mix when you leave EDIT. The SESSION route defaults to ORDER; LINKS follows the
saved NEXT choice for each pattern, and CHAIN follows the custom key order. While playing, SESSION and PATTERN follow
the playhead until SELECT is turned (the next PLAY follows again). A take's opening state isn't shown or edited.

#### Recording: the REC item, overdub, punch

SESSION's first item, left of P1, is **REC**: how the next recording goes. **SOURCE** is what is recorded: the panel,
MIDI, or both (what isn't recorded still plays). **MODE NEW** records a new take, as REC always has: REC, then PLAY
(or a MIDI Start from your DAW), and it runs on into the next pattern until REC or STOP. **MERGE** and **REPLACE**
overdub what is playing instead: press REC while it plays and what you play goes into the pattern under the playhead,
round and round the pattern, until REC again; MERGE adds to it, REPLACE takes out what was there in the lanes it
records, as the playhead passes. **LANES** says which lanes record (FOCUS: the lane in focus, so what you see is what
you record). **COUNT-IN** clicks one or two bars before the take begins. A take's opening state is never changed by
an overdub, and the knobs the playback turns aren't recorded as yours.

A **punch** records one bar (or, on SESSION, one pattern) and nothing else: frame it, **SEL + REC** (a red corner on
its pattern), then PLAY. It records from the bar's start to its end, MERGE or (in NEW and REPLACE) replacing what was
there, then plays on, the punch done.

MIDI notes 48–63 record as the slices **at their velocity** (a hit's block is as tall as it was played; K4 on EVENT
changes it), 64–74 as the black keys, the CCs and program changes as moves, on GLO's MIDI channel. The panel's keys
are full. MIDI out of a session playing back is the next step (docs/PRD_TAKE_EDITOR.md).

![EDIT: the REC item, a new take with a bar's count-in](img/screen-edit-rec.png "EDIT: REC")

### ARP: effects on the black keys

**ARP** turns the eleven black keys into effect pads. The white keys keep playing slices, as on HOME, so one hand
chops while the other throws effects. Each black key holds an effect of the FX library (FILTER, CRUNCH, DRIVE, PUNCH,
FLANGER, RING MOD, TREMOLO, REVERB, DELAY, EQ, TAPE, CLIP, BAND GATE; MB COMP stays the chain's), over everything that plays (the
break, the FX chain and its tails) before the limiter. Hold a key and its effect comes in (a 5 ms fade,
no click), let go and it goes; REVERB and DELAY stop taking sound in, so their tails ring out.

**SEL + a black key holds it** (HOLD, an amber line under its pad): it stays on until SEL + the key again, also on
the other pages, so you can play HOME's slices through it. Four effects sound at once: a fifth key takes the voice of
the oldest (a held one let go first; a latched one taken over lets go).

![ARP: four pads held, DRIVE shown](img/screen-arp.png "ARP")

**The key pressed last is the one shown**: its parts (MAIN, MORE, MOD), its picture live, its modulator and its level
in and out. Turn **SELECT** to show another key without playing it. **SEL + PRESETS** puts another effect on it (on MOD:
the modulator's shape), **K1–K4** set it (as on the FX page, K4 its mix), **ARP again** steps its parts: MORE's extra
knobs and MOD's tempo-synced modulator work as on the FX page (§6). The pads under the strip name each key's effect
(LP, HP, BP for the filters), lit while on.

| Black key | Effect at the start |
| --- | --- |
| 1 · 2 · 3 | FILTER: a resonant low-pass · a high-pass · a band-pass |
| 4 · 5 · 6 | CRUNCH · DRIVE · RING MOD |
| 7 · 8 · 9 | FLANGER · TREMOLO (a 1/16 gate) · TAPE (wow) |
| 10 · 11 | DELAY (a send into the DUB) · REVERB |

SAVE keeps each key's effect and settings.

#### A pack's black keys (1.9)

A pack can put more than effects on the black keys: **what each key plays is the pack's**, set in the
[pack builder](https://choppah.app/breaks/). A key can be its **effect pad** (as above: every key a pack leaves
alone, and every key without a pack), one of the pack's **loops** (L1–L4: tap it and it comes in on its point and
stays, tap again and it goes; hold it and it plays while held, in time; SEL + the key: off at once), one of its
**one-shots** (S1–S16: a shout over the break, or a fill that cuts it while it sounds), or **nothing**. (A key in an older pack with a removed key-map type falls back to its effect pad.)
**The white keys are always the slices**, on ARP too. Pack pages and settings are under GLO > PACK; ARP remains the live performance page.

ARP keeps all eleven key assignments in the strip under the screen: each shows its effect (DLY, LP), loop (L1), shot
(S3) or empty state; active keys light up and loop / shot assignments have a colored cap. Those keys glow on the panel
too. The main view names the selected sound and gives L1–L4 dedicated waveform lanes, with a phase marker moving
across each active loop. When a shot is selected while loops run, their compact lanes stay in the upper half and the
shot envelope sits below them; the views do not overlap. K1–K4 edit the shown loop or shot (ARP again: MORE); an
empty key has nothing to turn.

| On a loop or a shot shown | |
| --- | --- |
| Loop: K1–K4 | LEVEL · FILTER (LP / HP) · QUANT (NOW, BEAT, BAR, LOOP: where a tap starts and stops it) · AUTO (on at PLAY) |
| Loop, ARP again (MORE): K1–K3 | BARS (its window) · FROM (the window's first bar) · **GROUP** (A–D: two loops of a group never sound together; latch one and the other of its group stops at the same point, like a clip launcher's column. At first each loop its own) |
| Shot: K1–K4 | LEVEL · PITCH · DECAY · BREAK (OVER it, or CUT it while the shot sounds) |
| Shot, ARP again (MORE): K1–K3 | MODE (ONE, GATE, LOOP) · CHOKE (0–4: a shot of the group cuts another) · QUANT |
| **SEL + a knob** | That setting back to the pack's value |
| **SEL + PRESETS** | Which of the pack's loops (or shots) this key plays: a key can play another of them, or the same as another key (the settings are the loop's or shot's own, whichever key plays it). Back on its own: the pack's again |
| **SEL + a loop's key** | The loop restarts from its bar 1 at the next bar (a drop) and stays on |

On an effect pad shown, **SEL + FX** sets what it works on: the whole **MIX** (as always), the **LAYER** alone (the
pack's loops and shots: a low-pass on the loops, the break untouched) or the **BREAK** (everything but the layer). The
pad's tabs say TO LAYER or TO BREAK while it isn't the mix. (With the overlay routed through the chain, GROOVE's OVL
ROUTE, the chain's own sound on the layer stays in both.)

![ARP: a pack's black keys, S3 shown](img/screen-arp-keys.png "ARP keys")

They follow the tempo playing (stopped, they keep time by themselves). SAVE keeps the amounts and the knobs.

## 6. The FX chain

**FX** opens the master effects chain: six slots in series, the break (through its DJ filter) into slot 1, then 2,
3 and on to 6, then on to the DUB
pad's delay and the limiter. Each slot holds any effect (two of one are fine), with
three settings, a mix and a bypass, and more knobs on two more parts (MORE and MOD, below).

The page is an **accordion**: the six slots one under another, each on a line with its number, its effect, a small
live picture of it and its **mix as a ring** (and the number). A slot that is **on is open**; a bypassed or empty slot
is **folded** to its line (BYPASS). The slot under the cursor, when on, opens all the way: its picture as it sounds now
(as its modulator leaves it), its level in and out, and its parts (MAIN, MORE, MOD); the other five shrink to slim
lines so all six stay in view. Above, after **CHAIN**, a box for
each slot shows the chain at a glance: amber on, grey bypassed, an outline empty, the cursor's underlined.

**SELECT walks one list**, top to bottom: **CHAIN**, then slot 1 and, when it is open, its parts, then slot 2 and
so on; it stops at either end. On **CHAIN**, K1–K4 are slots 1–4's mixes and **SEL + K1 / K2** slots 5 and 6's
(the foot names them while SEL is held), so you can balance the whole chain without going into a slot.

![FILTER open in slot 2 on its MOD part: the cutoff swept; CRUNCH on a line, FLANGER and slot 4 folded](img/screen-fxchain.png "The FX chain")

| Control | Does |
| --- | --- |
| SELECT | Through the list: CHAIN, each slot and its parts (MAIN, MORE, MOD; an MB COMP its six) |
| FX again | The next slot (from CHAIN: slot 1), on its first part |
| PRESETS | The effect in that slot, through the library (EMPTY first); a new effect comes in on, at its own starting settings. On MOD: the modulator's shape |
| SEL + PRESETS | The pattern |
| K1–K3 · K4 | Its settings · its mix (on parts with those controls; on CHAIN, K1–K4 are slots 1–4's mixes, SEL + K1 / K2 slots 5 and 6's) |
| SEL + FX | That slot on (it opens) / bypassed (it folds) |
| FX held + SELECT | Moves that slot along the chain (the order is the sound: DRIVE before a FILTER is not a FILTER before DRIVE) |
| ROUTE's MASTER K1 FX (and HOME's K3) | The whole chain against the dry sound: fade every effect in or out at once |

Each slot's line also shows **B L S**: the sources that go through it (BREAK, LOOPS, SHOTS), amber when the
slot is on, grey when it passes a bypassed slot, dark when that source goes in later (ROUTE, §9).

| Effect | K1 | K2 | K3 |
| --- | --- | --- | --- |
| FILTER | Cutoff (30 Hz – 16 kHz) | Resonance | Mode: LP · BP · HP |
| CRUNCH | Bits (16 → 2) | Rate (44.1 kHz → 1 kHz) | Drive |
| DRIVE | Gain (×1 – ×30) | Tone (dark → bright) | Level |
| PUNCH | Amount (a drum-bus compressor; low MIX for parallel squash) | Attack (0.1 – 30 ms) | Release (20 – 500 ms) |
| FLANGER | Rate (0.02 – 10 Hz) | Depth | Feedback (−90 … +90 %) |
| RING MOD | Frequency (20 Hz – 2 kHz) | Spread (the right side higher) | |
| TREMOLO | Rate on the tempo (1/2 … 1/32, 1/8T) | Depth | Pan (0 tremolo … 100 % auto-pan) |
| REVERB | Size (short room … long hall) | Tone (bright … dark) | Pre-delay (0 – 60 ms) |
| DELAY (DUB) | Time on the tempo (1/16, 1/8, 3/16, 1/4, 3/8, 1/2, 1/8T, 1/4T; in ms when capped) | Feedback (0–98 %) | Tone (dark … bright repeats) |
| EQ | Low (a shelf at 120 Hz) | Mid (a bell; K4 is its frequency, 200 Hz – 5 kHz) | High (a shelf at 8 kHz) |
| TAPE | Drive (0 – 24 dB into a tape curve: denser, warmer, even harmonics; the peaks kept level) | Warmth (the low head bump, the top rolled off) | Wow (and flutter: the pitch wanders like a worn machine) |
| MB COMP | Low amount | Mid amount | High amount (five more parts of its own: below) |
| CLIP | Drive (0 – +24 dB into it) | Knee (soft … hard) | Ceiling (0 – −12 dB) |
| BAND GATE | Threshold (−60 – 0 dB; STEP: the PATTERN, SLICE: the ROLE) | Key (the band it listens to, 40 Hz – 16 kHz) | Gates: ALL · BAND · BELOW · ABOVE |

**EQ**'s bands go −12 … +12 dB, flat in the middle; its K4 is not a mix but the **mid's frequency**. **TAPE** is a
saturator after a tape machine: put it last in the chain to glue the break, or before CRUNCH for a dusty sampler.

**MB COMP** is a 3-band (multiband) compressor, and the one effect with a page of its own (below). **CLIP** squares
the peaks off at its ceiling: soft rounds them, hard cuts them; below the ceiling it only adds its drive. MB COMP then
CLIP last in the chain is a loud master; CLIP before a FILTER is a fizzy one.

**BAND GATE** listens to an octave around its KEY. MAIN keeps THRESH, KEY, GATES and MIX together; K1 changes to
PATTERN on STEP and ROLE on SLICE. **GATES** chooses ALL, BAND, BELOW or ABOVE; the unaffected sound passes. MORE
holds RANGE, ATTACK, RELEASE and TRIGGER. LEVEL opens above the threshold, holds for 10 ms and closes 3 dB below
it; DUCK closes while the band is loud. STEP opens on a pattern's 16ths (1/4, 1/8, 1/16, OFFBEAT, OFF 16,
BACKBEAT, TRESILLO, SKIP) and SLICE opens on the break's KICK, SNARE, HAT or PERC hits. New slots start at −40 dB.
On FX, BAND GATE uses MB COMP's full detail layout with the six slots above it. The upper graph marks the keyed
octave on the closed frequency response; the three lower panels show the live input against THRESH (or the selected
pattern / role for STEP / SLICE), which frequency region GATES, and the envelope as it releases down to RANGE. RANGE
stays on MORE with ATTACK, RELEASE and TRIGGER.
STEP also shows its pattern; SLICE shows its role. Gate the hats' band on OFFBEAT for a chopped shuffle, choke the
kick's low end on SLICE KICK+SNR, or put MOD's ENV on its threshold.

![BAND GATE in slot 5: full detail view, keyed band, live threshold meter, gate scope and release contour](img/screen-bandgate.png "BAND GATE")
![BAND GATE MORE: RANGE, ATTACK, RELEASE and TRIGGER](img/screen-bandgate-more.png "BAND GATE MORE")

![CHAIN with SEL held: K1 and K2 are slots 5 and 6's mixes](img/screen-fx-six.png "Six slots")

**DELAY** in the chain is **DUB**, a stereo ping-pong dub delay: the echoes bounce left, right, left, each darker.
Its parts are PRESET, CORE (TIME, FEEDBACK, TONE, MIX), COLOR, MOTION and UTILITY. PRESET is first. Its body lists all
12 sounds and highlights the selected one; **K1** picks a sound, and its value shows the full preset name (CLASSIC DUB
first; `*` once edited). K2–K4 are inactive. On CORE, turn TIME below 1/16 for stepped short times from 80 ms down to
1 ms. The PRESETS encoder keeps cycling the slot's effect like it does for
other FX slots, and **SEL + PRESETS** still picks the pattern.
Its MIX is a send, as DELAY's always was: the sound passes untouched, MIX is how much of it goes into the echoes, and
the echoes come back at full. The chain plays **one DUB**: a second DELAY passes the sound on (`OFF: ONE DUB`); turn
PRESETS to change its effect. If one DUB is active, trying to add DELAY in another slot skips over DELAY. The slices'
ECHO and the black keys' DELAY throw into it; with no DUB in the chain they go into the DUB pad's own delay. The chain's DUB and the DUB pad have a fixed
half of one delay memory each (about 0.34 s): at 170 BPM up to 3/16 (and 1/8T) fits; a longer time is capped, and K1
(or the pad's picture) then shows the time it plays in ms. Neither ever moves or cuts the other's echoes. DRIVE
roughens the repeats without making them louder, so every echo dies away unless FREEZE holds the loop as it is.
The FILTER sits in the feedback: the first echoes pass it by, and each round after is darker (LOW-PASS) or thinner
(HIGH-PASS).

**REVERB** is a plate (after Dattorro's design: diffusers, then a modulated stereo tank): its MIX is how much reverb
goes over the dry sound. The tail rings on after STOP. There is one: a second REVERB slot passes the sound on. Put it
late in the chain to reverb the effects before it, or early to crunch or drive the reverb itself.

The chain starts as CRUNCH → FILTER → FLANGER → RING MOD, all bypassed (all folded): SEL + FX switches the one under
the cursor on.
CRUNCH used to be HOME's K4; it is slot 1 now.

STOP fades the break out at once (a white key held keeps looping); the reverb's and the dub delay's tails ring on.

### Each effect's view, MORE and MOD

Every effect (but MB COMP, which has its own page, below) has **MAIN**, **MORE** and **MOD** parameter banks. In the current firmware, SELECT moves between the banks and the active bank is named in the tab row. The design-system target is to show MAIN and MORE together so extra controls are discoverable without leaving the page. K1–K4 address the active bank, and labels/values change with it. K4 remains the slot mix where no fourth MORE parameter exists; effects with a fourth extra parameter use that control instead. The tab row names the active part (`< FILTER MOD >`), and the open slot shows it lit.

The picture above follows the sound as you turn:

- **FILTER, FLANGER:** the response from 20 Hz to 20 kHz (the cutoff and resonance; the flanger's comb sweeping as
  it plays). **EQ:** its three bands, ±12 dB about the middle line.
- **DRIVE, CLIP, TAPE, CRUNCH:** a tone through it, the clean tone grey behind: rounded, squared, folded, stepped.
  **PUNCH:** two hits, their peaks held down. **RING MOD:** the tone times its carrier. **TREMOLO:** a tone under two
  of its cycles.
- **REVERB:** its decay over 3 s (0 to −60 dB), the pre-delay a gap. **DELAY:** its echoes, left up and right down,
  each quieter by the feedback.

On MOD the picture is the modulator's cycle, with where it is now (the white dot), what it moves and its shape;
beside the picture, the effect's level in and out.

![EQ's MORE part: the low shelf moved up, a wider mid](img/screen-fx-more.png "MORE")

| Effect | MORE K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| FILTER | Drive into it | Slope: 12 · 24 dB | Spread (the right's cutoff higher: a stereo filter) | |
| CRUNCH | Tone (a low-pass after it; OFF at full) | Dither (noise under the steps) | | |
| DRIVE | Shape: SOFT · TUBE · HARD · FOLD | Bias (lopsided: even harmonics) | Low cut before it (OFF … 800 Hz) | |
| PUNCH | Ratio (1.5:1 … 20:1) | Make-up (+0 … +12 dB) | SC HPF (the lows don't pump it; OFF … 300 Hz) | |
| FLANGER | Delay (where the sweep starts, 0.2 – 2.7 ms) | Spread (the right's phase, 0 – 180°) | Sync (OFF, or the sweep on the tempo: 4 bars … 1/4) | |
| RING MOD | Wave: SINE · TRI · SQUARE | Mode: RING · AM | | |
| TREMOLO | Shape: SINE · TRI · SQUARE · SAW | Smooth (the edges rounded) | | |
| REVERB | Width | Low cut into it (OFF … 600 Hz) | Mod (the tail's wobble) | Diffusion |
| DUB COLOR | Drive | Width (mono … full ping-pong) | Filter in its loop (OFF · LOW-PASS · HIGH-PASS) | Cutoff |
| DUB MOTION | Mod rate | Mod depth | Feedback pan | Freeze (holds the loop) |
| DUB UTILITY | Safe (feedback held under 95 %) | Input | Output | Duck (the echoes duck under what plays) |
| EQ | Low shelf's frequency (40 – 400 Hz) | Mid's Q (0.3 – 4) | High shelf's frequency (2 – 16 kHz) | Level (±12 dB) |
| TAPE | Flutter | Wow's rate (0.1 – 3 Hz) | Hiss | |
| CLIP | Bias (lopsided) | Output (−12 … 0 dB) | | |
| BAND GATE | Range (0 – −60 dB) | Attack (0.1 – 30 ms) | Release (5 – 1000 ms) | Trigger: LEVEL · DUCK · STEP · SLICE |

Every MORE knob starts where the effect always was, so a saved sound plays as it did.

| MOD | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| | Rate on the tempo (4 bars … 1/16, 1/4T, 1/8T) | Depth (OFF in the middle; left moves it the other way) | Target: the effect's K1, K2, K3 or MIX | The slot's mix |

**PRESETS** on MOD turns its shape: SINE · TRIANGLE · SAW · RAMP · SQUARE · S&H · ENV.

**ENV** follows the effect's own input: the louder the break hits, the further it moves (a filter that opens on
every snare, a drive that bites on the kicks). **S&H** jumps to a new random place each cycle. The foot shows the
setting it moves as the modulator leaves it.

![TAPE: a tone through its curve, the clean tone grey behind it](img/screen-fx-tape.png "TAPE")

### MB COMP

The break is split into a low, a mid and a high band (by default at 200 Hz and 2.5 kHz), each pressed on its own and
added back together; with nothing pressed the bands add back up to the sound untouched. With the cursor in an MB COMP
that is on, the slots fold to six short lines at the top (two columns of three) and the rest of the screen turns into the compressor:

- **Above:** its six parts as tabs, then the spectrum from 20 Hz to 20 kHz in the three bands' colours (low red, mid
  amber, high blue). The filled shape is what the sound goes through right now: a band being pressed **dips**, a band
  turned up with GAIN stands above the 0 dB line, and the dotted line shows where it would be with nothing pressed.
  The splits are marked with their frequencies.
- **Below:** each band's curve, input across and output up (−48 … 0 dB): flat at 1:1, bending at the threshold, the
  knee rounding the bend. The white dot is the band's level, riding the curve as the break plays. Beside it, the
  band's level in (the threshold marked white) and its reduction hanging from the top in amber, its peak held for a
  second. On the right, the ratio, the threshold and any gain as they act now; at the top, the reduction in dB.

![MB COMP on AMOUNT: the low pressed 8:1, its reduction a dip in the spectrum](img/screen-mbcomp.png "MB COMP")

**SELECT** steps through the six parts, then on to the next slot; FX again jumps straight to the next slot (on its
first part). The tab bar names the part: `< MB COMP LOW >`.

| Part | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| AMOUNT | Low amount | Mid amount | High amount | Mix (parallel: the pressed sound against the dry) |
| LOW · MID · HIGH | Threshold (−48 … 0 dB) | Ratio (1:1 … 20:1, LIMIT) | Attack (0.1 – 100 ms) | Release (10 – 1000 ms) |
| GAIN | Low gain | Mid gain | High gain (each −12 … +12 dB) | Solo: OFF, LOW, MID, HIGH |
| X-OVER | Low split (40 – 800 Hz) | High split (1 – 12 kHz) | Knee (hard … 12 dB soft) | Output (−12 … +12 dB) |

The **amounts** are the knobs to ride while playing: each takes its band from untouched (OFF) to its own threshold and
ratio, and the foot shows the ratio it reaches. The band parts set where full amount lands: by default −30 dB and
8:1, the low slow (10 ms in, 150 ms out), the mid at 5 / 100 ms, the high fast (2 / 60 ms). Half of a band's
reduction at full scale is made back up by itself; GAIN adds or takes away more after it. **Solo** plays the one band
alone, with no dry sound under it, to hear exactly what it holds while you move the splits. The page outlines the band
whose part you are on.

![MB COMP's LOW part: threshold −36 dB, 16:1, a 3.3 ms attack](img/screen-mbcomp-band.png "MB COMP LOW")

![MB COMP's GAIN part with the low soloed: the rest of the spectrum falls away](img/screen-mbcomp-solo.png "MB COMP solo")

## 7. GLOBAL: connections, pack, pitch, system

**GLO** opens the GLOBAL page, an accordion like FX and the MIXER: CONNECT, PLAY, SYSTEM, then PACK. The first three
sections keep their folded summaries and live views. PACK uses the full content area for the pack accordion.

| Section | Its parts | |
| --- | --- | --- |
| **CONNECT** | MIDI · CHANNEL · LINK | The ports and the clock, the MIDI channel and what goes out (with the whole [MIDI map](#midi-map)), [another CHOPPAH over Bluetooth](#link). Folded, its line lights USB, BT and TRS as MIDI passes, and says LINKED or FOLLOWING |
| **PLAY** | PITCH · VOICES | Keep length or speed, the grain and the snap; the pack's layer voices. Folded: the pitch mode and the pitch now |
| **SYSTEM** | | RESET ALL, the version, this FM-1's Bluetooth name. Folded: the version |
| **PACK** | pack sections and items | The pack's pages and settings; SELECT walks items and SEL + SELECT changes the selected item's part |

**SELECT** walks every part in that order (MIDI, CHANNEL, LINK, PITCH, VOICES, SYSTEM, PACK) and stops at the ends;
**GLO again** opens the next section. In PACK, SELECT walks its section and item list, SEL + SELECT changes the
selected item's part, and K1–K4 edit it. Press ARP from GLO > PACK to return to the live key-performance page.
ALGORITHM changes the break here, its name on the right of the tab row. The swing that GLOBAL used to have is the
MIXER's GROOVE ([§9](#9-the-mixer)).

![GLOBAL's CONNECT > MIDI, following a clock over USB](img/screen-global.png "The GLOBAL page")

### GLO > PACK (the pack settings)

When a pack is on the FM-1, use **GLO** to reach PACK (from another page, press GLO four times); after a pack loads,
the FM-1 opens PACK automatically. The live black-key performance controls stay on ARP. **A pack is on as soon as it
comes in**, and it stays the FM-1's whatever break plays, a built-in one too: its colours, its pads on the black keys
and its overlay under the break. Its overlay (L1) starts by itself when PLAY starts, no key needed.

PACK is an **accordion**, like the FX page: everything the pack brings, one section under another, each folded to a
slim line with its count, its name and a small live picture of it (the theme's colours, the loops playing, the shots
and pads lit as they sound, the slice that sounds). The section under the cursor is open where it stands, laid out for
what it holds:

| Section | Open, it shows | Its items, its parts | K1–K4 |
| --- | --- | --- | --- |
| **PACK** | Its name large in its colours, who made it, its theme, what it holds | one | ACTIVE (the whole pack on or off: off is the FM-1's own colours and pads, no loops, no shots) · THEME · AUTO (L1 from PLAY by itself) |
| **THEMES** (two or more) | Each theme as a tile of its eight colours, the one on marked | each theme | USE: turn right, this theme on |
| **LOOPS** | Each loop on a row: its key, name, its bars with its window lit and where it plays, and its state (LATCH, NEXT, AUTO, its quantise) | each loop · MAIN, MORE | as on its black key: LEVEL FILTER QUANT AUTO · BARS FROM GROUP |
| **SHOTS** | Each shot on a row, lit as it sounds: its mode, CUT, its level | each shot · MAIN, MORE | as on its black key |
| **FX PADS** | The eleven pads (lit while on, latched underlined), the cursor's effect drawn as it sounds, its mix and TARGET | each pad · MAIN, MORE, MOD | the pad's own, as the FX page; **SEL + PRESETS** its effect |
| **SLICES** | The break cut at its sixteen slices (the one sounding lit, a slice effect marked), the cursor's framed | each white key · MAIN, FX | LENGTH PITCH START MODE · EFFECT AMOUNT TONE LEVEL |
| **PATTERNS**, **MIDI** | What the pack recorded, read only | each one | – |

**SELECT walks** every item of every section, top to bottom. **SEL + SELECT** steps the open item's parts. A section
the pack doesn't bring isn't there; with many (more than six) the folded lines go two to a row, so the open one keeps
its room. With the pack off, PACK alone is there: K1 puts it back on. SAVE keeps the pack on or off and its theme,
with the pack's other settings. The pack builder's **Pull edits** takes the FM-1's saved loop, shot, pad and key
settings into the pack (CHOPPAH 1.9: GETSET).

![GLO > PACK: the pack accordion, with its name, author, theme and contents](img/screen-global-pack.png "GLO > PACK")

**CONNECT > MIDI** (GLO):

| Knob | Sets | |
| --- | --- | --- |
| K1 CLOCK IN | OFF · FOLLOW · FOLLOW X2 | FOLLOW X2 follows the clock twice as fast (80 BPM in plays at 160, locked to it; the picture's CLOCK IN line says X2). Following, MIDI clock from USB, the TRS jack or Bluetooth sets the tempo (TAP reports EXT; tempo editing waits), START plays from bar 1, CONTINUE from the song position the clock last sent (SONG POSITION), STOP stops, and the loop eases onto the clock's beat every beat |
| K2 CLOCK OUT | OFF · ON | While playing, 24 clocks a beat (straight, whatever the swing); PLAY sends START, stopping sends STOP, HOME + PLAY sends START again |
| K3 BLUETOOTH | ON · OFF | Bluetooth MIDI: the FM-1 shows up as **CHOPPAH XXXX** in a computer's, phone's or tablet's Bluetooth MIDI settings. Off ends the link and stops advertising; at power-on it starts as saved |
| K4 MIDI TO | USB+BT · USB · BT | Where MIDI goes out: the clock, and the notes, CC and program changes CHANNEL sends |

A tile for each port, USB, BT and TRS: an amber edge where MIDI TO sends, IN and OUT lit as notes, CC and program
changes pass (the clock has no light), and Bluetooth's state (READY, PAIRING, COMPUTER when a computer, phone or tablet is
connected, LINKED, OFF). Under them the clock: CLOCK IN says where it follows from (its tempo is shown as EXT on TAP),
CLOCK OUT where it goes, each with the bar's four beats lit as they pass. A pack with a MIDI arrangement adds a line
for it: playing, done or looping, its events and time. The FM-1 has no MIDI out jack: MIDI goes out over USB and
Bluetooth only. On an iPhone or iPad, Bluetooth MIDI devices never show in Settings → Bluetooth:
connect from a MIDI app's Bluetooth MIDI page (GarageBand: a song's Settings → Advanced → Bluetooth MIDI Devices).

**PLAY > PITCH** (GLO twice): the pitch now in semitones (OCT- / OCT+ move it), a slice as it was against as it
plays (SPEED: shorter or longer; KEEP LENGTH: as long, cut in its grains), and under it four slices with the points a
key lands on (the snap) and what that is in this break.

| Knob | Sets | |
| --- | --- | --- |
| K1 PITCH | KEEP LENGTH (the default) · SPEED | KEEP LENGTH changes the pitch only: each slice keeps its length (a granular pitch shift), so a key pitched +7 still fills its loop. SPEED is the classic repitch: up plays faster and shorter, down slower and longer (K1 left) |
| K2 GRAIN | 10 … 80 ms | KEEP LENGTH's grains: shorter keeps hits tight, longer sounds smoother on held sounds |
| K3 SNAP | OFF · 1/8 · 1/4 · 1/2 · 1 (the default) · 2 · 4 slices | Where a white key pressed while playing lands: at once (OFF), or at the next point of a grid that many slices apart, counted from the top of the pattern. The panel says what it is in this break (on the 2-bar breaks 1 slice = 1/8, 1/2 slice = 1/16, 2 slices = 1/4). Stopped, keys always play at once |

It covers every pitch in semitones: OCT, a key's pitch, the roll's pitch a repeat, DOUBLE's pitch, steps. The
tempo's own repitch, HALF, REVERSE's speed, DOUBLE's SPEED, the tape stop and SCRATCH stay speed effects.

**PLAY > VOICES** (SELECT on from PITCH): how many of a pack's loops and one-shots may sound at once, and how long a
loop key has to be held to play only while held. The boxes light the voices allowed; LOAD under them is the audio's
load now, since every voice costs some (if the header says OVERLOAD, use fewer).

| Knob | Sets | |
| --- | --- | --- |
| K1 LOOPS | 1 (the default) · 2 | Loop voices |
| K2 SHOTS | 1 … 4 (3 the default) | One-shot voices |
| K3 HOLD | 100 … 600 ms (250 the default) | A loop key held longer than this plays while held; a shorter press latches it |

**SYSTEM** (GLO three times): the firmware's version and this FM-1's Bluetooth name (FM-1 XXXX, as another CHOPPAH's
LINK lists it).

| Knob | Sets | |
| --- | --- | --- |
| K4 RESET ALL | Turn once (the box lights: TURN K4 AGAIN), then again within 3 seconds | Clears everything back to how it came: tempo, generator, FX chain, mixer, keys, slices, GLOBAL, the split, all 16 patterns and the pack's LOOP settings and layer; the first break is chosen and it is saved at once. Bluetooth pairings are kept. The screen says so: LOBOTOMIZED, for 3 seconds (a key or button ends it sooner) |

![RESET ALL done: the lobotomy screen](img/screen-lobotomized.png "LOBOTOMIZED")

**CONNECT > CHANNEL** (SELECT on from MIDI): the MIDI channel, and what CHANNEL sends besides the clock. Everything
starts off, so nothing new goes out until you turn it on. The panel is the MIDI map in short, a row for notes, CC and
program changes, each lit while it goes out.

![GLOBAL's CHANNEL part: channel 2, notes, CC and program changes out](img/screen-channel.png "GLOBAL: CHANNEL")

| Knob | Sets | |
| --- | --- | --- |
| K1 CHANNEL | OMNI (the default) · 1 … 16 | OMNI listens to every channel and sends on channel 1. A channel listens to that one only (notes, CC and program changes; the clock has no channel) and sends on it |
| K2 NOTES OUT | OFF · ON | The panel's keys go out as notes: a white key as its slice's note (48–63; on SEQ and tap tempo, where the white keys edit steps or tap, they don't), a black key as its pad's (64–74), velocity 100 |
| K3 CC OUT | OFF · ON | K1–K4 go out as CC 20–23; a chain slot's knob on the FX page as its own CC (24–39, 102–109, below) instead |
| K4 PC OUT | OFF · ON | A pattern change goes out as program change 0–15, a break change as 16–31 |

What comes in is never sent back out, so a DAW recording CHOPPAH's notes and knobs can play them back into it, and a
MIDI thru loop doesn't feed itself.

**CONNECT > LINK** (SELECT on from CHANNEL): pair two CHOPPAHs over the existing Bluetooth MIDI connection. Leave
GLOBAL > LINK open on both devices. When one appears as **CHOPPAH NEARBY**, press **SEL** on the device that will
start the link. The other FM-1 shows **LINK REQUEST**; press **SEL** to approve or **HOME** to decline. The sender
waits for approval. Once linked, both screens show the other device; press **SEL** on either side to disconnect.
The lead/follow roles are agreed automatically from which device entered LINK first (device ID breaks a tie).

LINK is explicit: discovery never connects by itself, and there is no automatic reconnect. It supports exactly one
other CHOPPAH, not a chain or a generic Bluetooth MIDI device. A computer/phone MIDI connection already using the
FM-1's Bluetooth radio must be disconnected before LINK can use it. The receiver's approval to install a shared
break into bank 2 is a separate confirmation from approving the link.

### MIDI map

CHOPPAH's MIDI in and out, on every port: USB, the TRS jack (in only) and Bluetooth. Notes, CC and program changes
come in on any channel (OMNI) or on GLOBAL's CHANNEL; the clock and the transport on any. Note names: middle C (60)
is C4.

**Notes in** (also while stopped):

| Notes | Do |
| --- | --- |
| 24–35 (C1–B1) | Pick break 1–12 (playing: at the next bar, as ALGORITHM does) |
| 36 (C2) | A KICK slice (the first the Slice Map heard) |
| 38, 40 (D2, E2) | A SNARE slice |
| 42, 44, 46 (F#2, G#2, A#2) | A HAT slice |
| 37, 39 (C#2, D#2) | A PERC slice |
| 48–63 (C3–D#4) | Slices 1–16, held like the white keys |
| 64–74 (E4–D5) | Black keys 1–11, held like the panel's: on HOME the performance pads, on ARP the effect pads, SEL + the note holds an ARP pad |

A slice note plays at its velocity (127 full, 64 about a quarter as loud: the level squared); velocity 0 is a note
off. Recording, slice notes go into the take at their velocity, pad and drum notes as the keys and pads are, break
notes as a change of break (EDIT's REC item says whether MIDI, the panel or both are recorded).

**CC in and out:**

| CC | Does |
| --- | --- |
| 20–23 | K1–K4 on the page you are on, as if turned: by as much as the value moves (the first value only places the fader). Out: the knob's turns, as a value that moves with them |
| 24–27 | FX chain slot 1: SET 1, SET 2, SET 3 (its K1–K3), MIX (K4), 0–127 over the whole range |
| 28–31 | Slot 2, the same |
| 32–35 | Slot 3 |
| 36–39 | Slot 4 |
| 102–105 | Slot 5 |
| 106–109 | Slot 6 |

An empty slot ignores its CCs. The slot CCs set the effect's main settings (its MAIN part on the FX page), whatever
the slot holds.

**CC in, for a controller that sends CC only** (an encoder that can't send program changes, buttons that can't send
notes, as on a JAMJUM JP-1):

| CC | Does |
| --- | --- |
| 40 | The break by the value: 0–127 sweeps over all of them, first to last (playing: at the next bar). Only a change of break asks, so an encoder can turn it |
| 41 | The pattern by the value: 0–127 sweeps over 1–16 (playing: at the loop's end) |
| 42 | The next break (a value of 64–127) or the one before (0–63), round; a relative encoder (65 / 63) turns through them |
| 43 | The next pattern or the one before, the same way |
| 44 | PLAY, as the button: pressed as the value goes from under 64 to 64–127 (a button sending 127 and 0) |
| 50–60 | Black keys 1–11, held while the value is 64–127, as notes 64–74 hold them |

**MMC** (MIDI Machine Control, over USB): PLAY and DEFERRED PLAY start, STOP and PAUSE stop (any device id); a
start while playing, or a stop while stopped, does nothing.

**Program changes in and out:**

| Program | Does |
| --- | --- |
| 0–15 | Pattern 1–16 (playing: at the loop's end, as PRESETS on SEQ does) |
| 16–31 | Break 1–16 (the ones the firmware has) |

**Clock and transport** (with CLOCK IN on FOLLOW): 24 clocks a beat set the tempo (the first half beat already, so a
clock that only runs while its host plays is followed from its first bar); START plays from bar 1, CONTINUE
from the last SONG POSITION (counted from the top of the song, so bar 5 of a DAW's song is the loop's first step
again), STOP stops. Out (CLOCK OUT on): 24 clocks a beat while playing, START with PLAY, STOP when it stops.
Following a clock with CLOCK OUT on, CHOPPAH passes the clock, START, CONTINUE, SONG POSITION and STOP on to its
other ports, but never back to the one the clock comes from, so two devices that both send clock don't loop.

**Two CHOPPAHs** (or a CHOPPAH and anything else) play together over one MIDI link: the one that leads has CLOCK OUT
and NOTES OUT on, the one that follows CLOCK IN on FOLLOW. The leader's PLAY starts both, its slices play the
follower's (at the leader's velocity: the panel's keys are full) and its pads the follower's pads; the follower's own
keys go back to the leader as notes if its NOTES OUT is on. The FM-1 has no MIDI out jack: the link is Bluetooth, straight
from one FM-1 to the other (LINK, below), or a computer, phone or tablet both are connected to passing MIDI on.

<a id="link"></a>

**CONNECT > LINK** (SELECT on from CHANNEL) links this FM-1 to another CHOPPAH, or any Bluetooth MIDI device, with nothing between
them. **Open LINK on both CHOPPAHs** (Bluetooth on) and they do the rest: each takes turns looking around and making
itself seen (LOOKING FOR CHOPPAHS), and the first to hear the other links to it, usually within a few seconds. Linked,
the two agree who leads: **the one that was on LINK first** is LEAD, the other FOLLOW (it says THIS ONE LEADS or THIS
ONE FOLLOWS; more than a second apart, else they pick one). An FM-1 that isn't on its own LINK page is never linked to
by itself, so nobody else's FM-1 gets taken over. The left card is this FM-1 (its name, **FM-1 XXXX**, and its role),
the right the other; the line between them runs dots while looking, dashes while connecting, and turns amber once
linked, its arrow the clock's way. Not linked, the devices heard are listed under them (K1's marked).

![LINK: looking for the other CHOPPAH, which links by itself](img/screen-link.png "GLOBAL's LINK")

| Knob | Sets | |
| --- | --- | --- |
| K1 DEVICE | the list | Pick one by hand (any Bluetooth MIDI device): the list stays while you turn |
| K2 LINK | right · left | Right links the one K1 picked; left lets go (both sides), and nothing links by itself again until K2 right or LINK is opened again |
| K3 ROLE | OFF · LEAD · FOLLOW · OWN | LEAD: CLOCK OUT and NOTES OUT on. FOLLOW: CLOCK IN on, and CLOCK OUT too, to pass the clock on over USB. OFF: none of them. OWN: what GLO MIDI and CHANNEL say. Linking on the page sets it for you |
| K4 AUTO | OFF · ON | Links to the same one again at power-on and whenever it comes back (LINK LOST says when it goes), on any page |

The FM-1's Bluetooth holds one link at a time: linked to another CHOPPAH, it can't also be connected to a computer, phone
or tablet over Bluetooth (A COMPUTER HOLDS BLUETOOTH says so on LINK: let the computer go, or use USB for it). A FOLLOW passes
the clock on over USB.

## 8. The Slice Map

<a id="slice-map"></a>

![HOME: each slice block with what it was heard as: K kick, S snare, H hat, P the rest](img/screen-slice-map.png "The Slice Map on HOME")

Every time a break loads (a bank break, your own, a split), CHOPPAH listens to the first 60 ms of each slice's hit in
three bands: a low one (a kick's body), a middle one (a snare's body and crack) and a high one (hats and cymbals). A
slice loud in the low band is a **KICK** (K), loud in the middle a **SNARE** (S), a quiet one mostly high a **HAT**
(H), other hits **PERC** (P). Each of KICK, SNARE and HAT gets at least its likeliest slice. There is nothing to set:
the same break always gives the same map. The letters sit at the top of each slice block on HOME (and wherever the
slice blocks show).

The map is what the drum lanes play (SEQ's KICK, SNARE and HAT put the first slice heard as one in the loop's place),
what MIDI's drum notes play (36 a kick, 38 a snare, 42 a hat, 39 a perc slice), what the split's ROLES mode swaps
and what BAND GATE's SLICE trigger listens to. 

## 9. The mixer

**LFO** opens the MIXER's LEVELS section: four horizontal faders show BREAK, LOOPS, SHOTS and MASTER OUT, with their values alongside. K1–K3 set the three source levels. SELECT walks LEVELS, each ROUTE channel, then GROOVE; LFO also cycles directly between those sections. ROUTE shows where each source enters the six-slot FX chain and how much goes through. PRESETS changes IN AT, and holding SEL while turning K1–K4 edits the selected route (MASTER's K4 sets OUT). In GROOVE, K1 changes swing.

![The MIXER: the break, the pack's loops and shots, FX](img/screen-mixer.png "The MIXER")

| Part | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| MIXER | BREAK level | LOOPS level | SHOTS level | |
| SEL + K1–K4 | Selected route row: LEVEL / FX, WET / PADS, SEND / CLICK, DJ / OUT |
| SELECT | Select BREAK, LOOPS, SHOTS or MASTER | PRESETS: IN AT (1–6) | | |

### ROUTE: where each sound goes, and how loud

ROUTE has a line for each of the three sources, **BREAK**, **LOOPS** and **SHOTS**, and one for **MASTER**.
Above them, the chain's six slots as FX's tab bar shows them (amber on, grey bypassed, an outline empty).

![ROUTE: LOOPS in at slot 3, 60 % through; SHOTS in at slot 5](img/screen-route.png "ROUTE")

A source goes into the chain at **one slot** and goes through **every slot after it**: the line is dotted where it
skips slots, the ▸ is where it goes in, and a square sits on each slot it goes through (amber: on; an outline:
bypassed). Its **WET** is how much of it goes through; the rest goes **around** the chain (the thin grey line under it)
and joins after slot 6. The arrows point toward OUT; the small **WET / DRY** legend identifies the two paths. So put
first the effects only the break should get, and last the ones everything shares.

| Control | Does |
| --- | --- |
| SELECT | The line: BREAK, LOOPS, SHOTS, MASTER (it stops at both ends) |
| PRESETS | IN AT: the slot that source goes in at (1–6) |
| K1 LEVEL | Its level: the same as its fader on LEVELS |
| K2 WET | How much goes through the chain (100 %: all; 0 %: AROUND, none) |
| K3 SEND | How much is thrown into the chain's DELAY and REVERB (or the DUB pad's delay without a DUB in the chain) |
| K4 DJ | The DJ filter on it, or not (at first on BREAK) |

**MASTER** is what comes after slot 6: the black keys' effect pads, then the limiter and the MASTER pot. **K1 FX** is
the chain against the dry sound (also HOME's K3), **K2 PADS** the black keys' effects, **K3 CLICK** the metronome and
**K4 OUT** a trim into the limiter (−12 to +6 dB).

Before ROUTE, the former GROOVE page's OVL ROUTE sent the pack's whole layer through the chain or around it: a save from then comes back
with LOOPS and SHOTS at WET 100 % (CHAIN) or 0 % (AROUND). The MIXER's GROOVE holds swing (50–75 %). HOME keeps the gate, FX and COMPLEXITY to ride (K1, K3, K4)
and the **DJ filter** (K2), which filters the sources ROUTE gives it as a DJ mixer's filter does. The FLT pad throws it
the same way.

## 10. Pages and knobs

The labels on the FM-1 are authoritative while playing: assignments depend on the open page, subpage, selected object and held control. In the current firmware, use SELECT to move between the parameter banks; the active part is named in the tab row. The design-system target is to keep MAIN and MORE visible together wherever a context has more than four parameters. A feature that is OFF greys out its controls, while preserving adjustment where the current context permits it. The complete control contract and audit status are in the [CHOPPAH Design System](../../docs/CHOPPAH_DESIGN_SYSTEM.md#5-knob-assignment-registry--source-of-truth).

| Page / context | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| HOME / PERFORM | Gate | DJ filter | FX wet | Generator complexity |
| HOME / GENERATOR | Complexity | Anchor | Roll | Fill |
| HOME / SPLIT MAIN | Split mode | Break B | Bar of A | Bar of B |
| HOME / SPLIT B | Mode option | B tempo | B pitch | B level |
| HOME / LOOP (pack break only) | Length | From | Pitch | Gain |
| FX / slot MAIN | Effect parameter 1 | Effect parameter 2 | Effect parameter 3 | Mix / effect-specific |
| FX / MORE | Extra parameter 1 | Extra parameter 2 | Extra parameter 3 | Extra parameter / mix |
| FX / MOD | Rate | Depth | Target | Mix |
| FX / CHAIN | Slot 1 mix | Slot 2 mix | Slot 3 mix | Slot 4 mix |
| ARP / effect pad | Effect parameter 1 | Effect parameter 2 | Effect parameter 3 | Mix |
| ARP / loop or shot | Object-specific | Object-specific | Object-specific | Object-specific |
| MIXER / LEVELS | Break level | Loops level | Shots level | Inactive |
| MIXER / ROUTE source | Level | Wet | Send | DJ filter |
| MIXER / ROUTE MASTER | FX | Pads | Click | Output |
| MIXER / GROOVE | Swing | Inactive | Inactive | Inactive |
| GLOBAL / MIDI | Clock in | Clock out | Bluetooth | MIDI to |
| GLOBAL / CHANNEL | MIDI channel | Notes out | CC out | Program change out |
| GLOBAL / LINK | Device | Link / disconnect | Role | Auto |
| GLOBAL / PITCH | Pitch mode | Grain | Snap | Inactive |
| GLOBAL / VOICES | Loop voices | Shot voices | Loop hold | Inactive |
| GLOBAL / SYSTEM | Inactive | Inactive | Inactive | Reset all |
| EDIT / SESSION REC | Source | Mode | Lanes | Count-in |
| EDIT / SESSION | Launch | Route | Loop | FX wet; SEL+K3: tool, SEL+K4: run |
| EDIT / PATTERN | Bars | Next | Quant | Tools |
| EDIT / BAR | Shift | Swing | Delete / copy | Punch |
| EDIT / EVENT HIT | Slice | Nudge | Length | Velocity |
| EDIT / EVENT PAD | Pad | Nudge | Length | Inactive |
| EDIT / EVENT LAYER | Sound | Nudge | Length | Velocity |
| EDIT / EVENT MOVE | — | Shift | — | Value |
| SEQ / HITS | Slice | Nudge | Quant | Delete |
| SEQ / KICK, SNARE, HAT | Fill | Rotate | Lane clear / 4×4 | Copy |
| TAP | Tempo | Fine | Half / double | Click level |

MIDI session playback output is future scope in the [session editor PRD](../../docs/PRD_TAKE_EDITOR.md), not a current control or supported behavior.

## 11. The control map

Every page, button, encoder and key in one place. On the [site's manual](https://choppah.app/manual/#controls)
this section is interactive: pick a page and the screen, the seven encoders and the keys show what they do there;
below it, each button with its parts, the whole map as one table, and which of a held key, a held pad or the page
owns K1–K4. Here, in short: §2 has the rules, §10 every page's knobs.

## 12. Saving

SAVE keeps the tempo, pitch, swing, generator, the FX chain, the break chosen, each key's loop, the mixer, the
GLOBAL settings, all 16 patterns and each pack's own LOOP settings, layer and keys; SAVE is lit when something changed.
Undo/redo is a single, temporary edit snapshot: a burst of related changes is grouped for 1.5 seconds, and SEL + SAVE
swaps between the before and after states. It covers pattern steps/lanes and one
master FX slot (including its effect and detail settings). A/B comparison stores one temporary snapshot of the current pattern or master FX slot;
switching to another target replaces it. These snapshots are lost at power-off and are deliberately separate from SAVE.
The page guide only explains the current screen; it does not change the pattern. A new version keeps what an older
one saved: new settings start at their defaults. (Version 0.32 changed the layout: what 0.31 and older saved starts
over at the defaults once; Bluetooth pairings stay.) GLOBAL's RESET ALL clears it all on purpose (§7).

## 13. Troubleshooting

- **No sound:** turn MASTER up; press PLAY.
- **A crash screen:** press a key to restart. Two failed starts in a row start safe mode, which the installer can
  still reach.
- **The install stops:** press Install again; it finishes a write that was cut off.
