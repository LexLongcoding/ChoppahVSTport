# Select + Env page guide audit

Captured 11 December 2026 from the 240 × 240 FM-1 host simulator.

## Rendering audit

Before the redraw fix, opening the guide showed its transient status message, but not the instructional panel. The panel was also erased when a held key or pad view cleared the lower display. Its old text rows overlapped the progress bar and exit label. The first step was titled “SAVE FIRST” while asking the user to press PLAY. The transient “QUICK START” status label also truncated beside its message.

The 2.0 redraw fix paints the guide on open, refreshes it after page changes, and restores it after held-key or pad views clear its area. The guide now occupies the top 44 pixels in place of the normal break/tempo header and page tabs, while leaving the page body and knob footer visible.

## Page guide

SEL + ENV now opens a short feature and control guide for the current page. Normal page navigation stays active, and the guide updates with the page or section being viewed. It closes in place, so opening or closing help never moves the user to another page.

The guide covers all 11 top-level pages and adds contextual copy for Global's sections, Mixer levels/routes/groove, EDIT levels, SEQ lanes, FX slots and parts, and ARP's key, loop, shot, and pad views. The footer continues to show the current K1–K4 assignments.

## Screenshots

Earlier rendering-fix captures:

- Before, stopped: [before-step-01.png](before-step-01.png)
- Before, after the first pad action: [before-step-05.png](before-step-05.png)
- After, stopped entry: [after-step-01.png](after-step-01.png)
- After, already-playing entry: [after-playing-step-02.png](after-playing-step-02.png)
- After, slice FX step: [after-step-05.png](after-step-05.png)
- After, sequencer step: [after-step-08.png](after-step-08.png)
- After, completion: [after-complete.png](after-complete.png)

Current page-guide captures, one screenshot per top-level page, with the guide replacing the normal header:

1. [Perform](pages/01-perform.png)
2. [Split](pages/02-split.png)
3. [Generator](pages/03-generator.png)
4. [Loop](pages/04-loop.png)
5. [Effects](pages/05-effects.png)
6. [Global](pages/06-global.png)
7. [Session edit](pages/07-session-edit.png)
8. [Mixer](pages/08-mixer.png)
9. [Sequencer](pages/09-sequencer.png)
10. [Tap tempo](pages/10-tap-tempo.png)
11. [ARP / key map](pages/11-arp-key-map.png)

The 11 current screenshots are embedded together in the PR review comment.

## Verification

- sh tests/ux_recovery.sh — passed; guide context followed all 11 pages and closed in place.
- sh tests/pack_tab.sh — passed; active-pack ARP help and page navigation work.
- ./build.sh --host — passed.
- ./build.sh — passed; image 536,304 B, .data + .bss 97,980 / 98,304 B.

These are host-simulator captures and checks; no physical FM-1 validation was performed.
