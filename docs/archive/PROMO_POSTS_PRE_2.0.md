# Archived promotion draft — pre-2.0

This is the original pre-2.0 promotion kit, retained only as historical material. It contains outdated feature claims (including four-slot FX, synthesized drum voices, early version numbers and old break counts). Do not publish or reuse it.

The current campaign plan is [../promo/POSTS.md](../promo/POSTS.md), and release truth is [../RELEASE_2.0.md](../RELEASE_2.0.md).

---

# CHOPPAH — promotiekit

Klaar om te posten. Alles is geschreven vanuit de community-stijl: geen marketing, geen "buy", gewoon wat het is.

---

## 1. Reddit — r/MVaveFM1

De community (5.9K members) praat over eigen firmware. Dit is het kanaal met de meeste FM-1-mensen.

**Titel:**
```
CHOPPAH — an Amen break chopper for the FM-1 (8 breaks, 16 slices, 4-slot FX chain)
```

**Body:**
```
I made CHOPPAH, a firmware that turns the M-VAVE FM-1 into an Amen break chopper. It's open source (MPL-2.0) and the whole source is in the repo.

**What it does**

- 8 classic breaks (Amen, Funky Drummer, The Worm, Think, Cold Sweat, Hot Pants, Apache, Sport), cut into 16 slices on the white keys
- Hold a key to loop it — K1–K4 set the loop: length, pitch, start, mode (loop, ping-pong, reverse, one shot)
- Black keys are momentary pads: roll, reverse, freeze, tape stop, gate, random, filter, dub throw — each with its own settings on K1–K4
- A generator that rearranges the break live
- A 4-slot master FX chain, any of filter, crunch, drive, punch, flanger, ring mod, tremolo, reverb, ping-pong delay, 3-band EQ, tape saturation, multiband comp, clipper — in any order
- Effects per slice
- 16 patterns with a step sequencer and recording
- A synthesised 4-layer gabber kick, a snare and a hi-hat, on the patterns' drum lanes
- MIDI notes for the slices and drums
- A DJ filter on the break, and a mixer

**Try it without an FM-1** — it runs in the browser:
https://choppah.app/emu/

**Install it** (Chrome or Edge, FM-1 on USB):
https://choppah.app/install/

**Manual:** https://choppah.app/manual/
**Source:** https://github.com/profikid/fm1-break-choppah

One thing worth knowing if your FM-1 is a recent one: units sold since autumn 2026 (mostly AliExpress) have a UC25HQ80 flash instead of the stock Puya, and firmwares that only know the Puya can't save or install anything on those. CHOPPAH accepts both.

It's still early (0.x) — the looper and song mode are next. Feedback and bug reports welcome in the issues.
```

---

## 2. Reddit — r/synthesizers

Breder publiek, meer "this exists" dan "install this".

**Titel:**
```
Built a firmware for the M-VAVE FM-1 that turns it into an Amen break chopper
```

**Body:**
```
The M-VAVE FM-1 is a little FM synth with 27 keys and a screen, and it turns out it runs custom firmware. I made one — CHOPPAH — that turns it into an Amen break chopper.

Eight classic breaks cut into 16 slices on the white keys (hold a key to loop it), momentary effect pads on the black keys (roll, reverse, freeze, tape stop, gate, filter, dub throw), a generator that rearranges the break live, a 4-slot FX chain, 16 patterns with a step sequencer, and a synthesised kick, snare and hat.

It runs in a browser, so you can try it without buying anything:
https://choppah.app/emu/

Install page, manual and source (MPL-2.0):
https://github.com/profikid/fm1-break-choppah
```

---

## 3. Discord — de FM-1 community

Kort, geen link-spam.

```
CHOPPAH — an Amen break chopper for the FM-1, just published

8 breaks cut into 16 slices on the white keys (hold to loop), black keys are momentary pads (roll / reverse / freeze / tape stop / gate / filter / dub), a live break generator, a 4-slot FX chain, 16 patterns with a step sequencer, a synthesised kick/snare/hat, MIDI and a DJ filter.

It also has the UC25HQ80 flash fix, so it works on the recent AliExpress units (SAVE and installing other firmwares).

Try it in the browser: https://choppah.app/emu/
Install + source: https://github.com/profikid/fm1-break-choppah
```

---

## 4. YouTube — beschrijving bij een demo

```
CHOPPAH — an Amen break chopper for the M-VAVE FM-1

Eight classic breaks cut into 16 slices on the white keys. Hold a key to loop it. The black keys are momentary pads for rolls, reverse, freeze, tape stop, gate, filter and dub throws. A generator rearranges the break live, a four-slot master FX chain and a DJ filter sit on the output, and there are 16 patterns with a step sequencer and drums.

Try it in the browser (no FM-1 needed): https://choppah.app/emu/
Install: https://choppah.app/install/
Manual: https://choppah.app/manual/
Source (MPL-2.0): https://github.com/profikid/fm1-break-choppah

Works on the stock Puya flash and on the UC25HQ80 of the recent units.

#mwave #fm1 #fm1firmware #breakbeat #chopper #fm1community
```

---

## 5b. Dogs on Acid (DOA) — het drum & bass forum

DOA (dogsonacid.com) draait sinds 2001 en is hét forum voor de D&B-scene. CHOPPAH past daar
precies: een Amen-chopper met een DJ-filter, een master-FX-keten met tape saturation, ring mod
en multiband compressie, en een vierlaags gabber-kick. Dat is hun taalgebied.

**De plek:** de **"Deals/free/opensource CENTRAL!!! Post here and we won't miss any!"** thread
(<https://www.dogsonacid.com/threads/deals-free-opensource-central-post-here-and-we-wont-miss-any.803907/>).
Die thread is precies gemaakt voor dit: gratis en open-source dingen die de community kan
gebruiken. De "Hardware Toys" thread is het alternatief, maar die is meer "gear praat" dan
aankondigingen.

**Let op:** DOA zit achter Cloudflare, dus je moet zelf inloggen en posten. Ik kan de thread
niet voor je openen — wel de tekst klaarzetten.

**Titel:**
```
[Open Source] CHOPPAH - an Amen break chopper for the M-VAVE FM-1 (runs in your browser)
```

**Body:**
```
Made this for my M-VAVE FM-1 and thought some of you might want it. It's an Amen break
chopper, open source (MPL-2.0), and it runs in your browser if you want to try it first.

The breaks are the real ones - Amen, Funky Drummer, Cold Sweat, The Worm, Think, Hot Pants,
Apache and Sport, 2 bars each. 16 slices on the white keys, hold a key to loop it and
K1-K4 set that key's loop (length, pitch, start, mode - loop, ping-pong, reverse, one shot).

Black keys are momentary pads: roll, reverse, freeze, tape stop, gate, random, filter throw,
dub throw.

There's a DJ filter on the break (low-pass left, high-pass right) and a 4-slot master FX
chain - filter, crunch, drive, punch, flanger, ring mod, tremolo, reverb, delay, EQ, tape
saturation, multiband comp, clipper - in any order. 16 patterns with a step sequencer, and a
synthesised 4-layer gabber kick, snare and hat on the drum lanes (the kick has SUB / PUNCH /
GRIT / CLICK layers you can design yourself).

Try it in a browser, no FM-1 needed:
https://choppah.app/emu/

Install (Chrome or Edge, FM-1 on USB):
https://choppah.app/install/

Source and manual:
https://github.com/profikid/fm1-break-choppah

Still early (0.x) - looper and song mode are next. Feedback welcome.
```

**Waarom deze tekst en niet de "marketing"-versie uit de Reddit-sectie:**
DOA is een oud, streng forum. Ze haten promo-gesprek. De tekst doet dus:
- geen "I made a great firmware", maar "made this for my FM-1 and thought some of you might
  want it" — bescheiden, community-stijl;
- de muziektechnische details eerst (breaks, slices, pads, DJ filter, FX, kick-lagen), want dat
  is waar de D&B-mensen op af komen;
- de browser-emulator vóór de install-link, zodat niemand iets hoeft te riskeren om het te horen;
- geen "buy", geen prijs, geen hype.

**Twee dingen die je hier wél kunt zeggen** (anders dan op Reddit):
- de UC25HQ80-flash: "units sold since autumn 2026 have a UC25HQ80 instead of the stock Puya,
  and firmwares that only know the Puya can't save or install anything on those. CHOPPAH takes
  both." Dat is een praktisch punt voor kopers in 2026.
- "the kick is a four-layer gabber kick (SUB / PUNCH / GRIT / CLICK) you can design yourself" —
  dat is precies wat D&B-producers zoeken.

**Niet doen:** geen link naar een YouTube-video die nog niet bestaat, geen Discord-link, geen
Reddit-link. Eén plek, één verhaal. En post hem **één keer** — een herhaling in de
"Hardware Toys"-thread of op de homepage telt als spam op DOA.

---

## 6. Blogs en reviews

Redacteuren pakken firmware op als die er is. Dit zijn de FM-1-pagina's die bestaan (2026-11-04):

- **pianoandsynth.com** — "M-VAVE FM-1: custom firmware collection": https://pianoandsynth.com/m-vave-fm-1-custom-firmware-collection/
- **dreyandersson.com** — "M-VAVE FM-1 Firmware: 7 Custom Firmwares Ranked": https://dreyandersson.com/blog/m-vave-fm-1-custom-firmware/
- **thesynthsource.com** — install-gids: https://thesynthsource.com/fm1-custom-firmware-install-guide/
- **synthanatomy.com** — "FM-1 Open: the green light for custom firmware and community hacks": https://synthanatomy.com/2026/10/m-vave-fm-1-open-the-green-light-for-custom-firmware-and-community-hacks.html
- **arstechnica.com** — "From impulse purchase to pocket studio": https://arstechnica.com/gadgets/2026/10/from-impulse-purchase-to-pocket-studio-the-m-vave-fm-1/
- **bedroomproducersblog.com** — over de emulator: https://bedroomproducersblog.com/2026/10/17/m-wave-browser/
- **timetohouse.com** — "Four custom firmwares turn the M-VAVE FM-1 into a groovebox"

Nee, CHOPPAH staat in **geen** van deze blogposts. Ze zijn allemaal geschreven vóór CHOPPAH bestond.

Een mailtje naar deze redacties werkt: "Ik heb CHOPPAH gemaakt, een Amen-chopper voor de FM-1 —
mag ik er iets over schrijven?" Met de emulator-link en de repo.

De redacteuren pikken firmware op als die er is, dus de volgorde is: **eerst de Hub-mail** (dan staat
CHOPPAH in de catalogus die al deze blogs gebruiken), **dan** deze mailtjes.


## 7. GitHub — de Discussions-tab

De Hub toont een "talk"-tabblad op elke kaart (135 van de 151 entries hebben 'm). Die volgt uit je repo. **Discussions staan nu aan** — zet er een eerste bericht in:

**Titel:**
```
Welcome to CHOPPAH
```

**Body:**
```
CHOPPAH is an Amen break chopper for the M-VAVE FM-1. This is the place for questions, bug reports and ideas.

- **Source and issues:** https://github.com/profikid/fm1-break-choppah
- **Manual:** https://choppah.app/manual/
- **Try it in the browser:** https://choppah.app/emu/

Useful things to say: what you play, what breaks you want, what the pads are missing.
```

---

## Wat er al voor je gedaan is (checklist)

- [x] `fmhub.json` correct — 8 breaks, auteur, kaart, manual-link
- [x] `fmhub.json` tekst binnen 300 tekens (297), geen links, geen code
- [x] GitHub-topics gezet: m-vave, fm1, firmware, breakbeat, chopper, dj, midi, open-source, chiptune
- [x] GitHub Discussions aangezet + openingspost geplaatst (discussion #1)
- [x] README: "Where to find CHOPPAH" met de catalogi + issues/discussions
- [x] Release notes ingevuld (v0.69 t/m v0.75) — die waren leeg
- [x] Flash-fix UC25HQ80 in main, v0.71 gebouwd en geverifieerd
- [x] **mutant.cloud**: listing live via `.github/workflows/mutant.yml` → https://mutant.cloud/#/p/choppah
- [x] Repo-beschrijving herschreven (die voedt mutant.cloud, FM1 Manager en de emu-lijst)
- [x] PR #24 in aroum/fm1-custom-fw (366 stars, 90 entries) — rij 91 — **gemerged** 4 nov 16:48
- [x] PR #32 in Lapin/awesome-music-gear-firmware (213 stars)
- [x] PR #141 in joakimeriksson/fm1-emu (148 stars) — de emulator — **gemerged** 4 nov 23:07
- [x] PR #451 in benny-sparra/fm1-dx7-patch-importer (fm1-editor) — **gemerged** 4 nov 09:30
- [x] **Jij**: de echte FM-1-test (6 punten in `docs/hub/SUBMIT.md`) — gedaan 4 nov
- [x] **Jij**: de Hub-mail verstuurd (4 nov 2026) — `docs/hub/SENT.md`
- [x] **De Firmware Hub heeft 'm opgenomen** — live sinds 4 nov 2026 (v0.93), 154 entries
- [ ] **Jij**: het formulier op fm1firmwarehub.online/submit/ invullen
- [ ] **Jij**: Reddit-post(s) + Discord-bericht plaatsen
- [ ] **Jij**: de DOA-post (Dogs on Acid, D&B-forum) in de "Deals/free/opensource CENTRAL" thread — tekst in `docs/promo/POSTS.md` §5b
- [ ] **Jij**: mailtjes naar de blogs (pianoandsynth, dreyandersson)
- [ ] Merges van de PR's (of je stuurt er een ping) — of wachten op de maintainers


---

## Openstaande PR's (stand 2026-11-05, live geverifieerd)

**GEMERGED (3):**
| Wat | Link | Gemerged |
|---|---|---|
| aroum/fm1-custom-fw: rij 91 | https://github.com/aroum/fm1-custom-fw/pull/24 | 4 nov 16:48 |
| fm1-editor: versie + foto | https://github.com/benny-sparra/fm1-dx7-patch-importer/pull/451 | 4 nov 09:30 |
| fm1-emu: de emulator-lijst | https://github.com/joakimeriksson/fm1-emu/pull/141 | 4 nov 23:07 |

**OPEN, mergeable (4 PR's + 2 issues):**
| Wat | Link | Status |
|---|---|---|
| fm1-base: de flash-fix (UC25HQ80) | https://github.com/charlesvestal/fm1-base/pull/35 | OPEN, `mergeable: true`, 0 reviews — Charles moet 'm zelf mergen |
| fm1-base: het issue bij dezelfde chip | https://github.com/charlesvestal/fm1-base/issues/36 | OPEN, 0 comments |
| awesome-fm-1: 8 breaks i.p.v. 17 | https://github.com/cicloid/awesome-fm-1/pull/15 | OPEN, mergeable |
| Atlas: nieuwe entry | https://github.com/wero1414/atlas-fm-1/pull/3 | OPEN, mergeable (entry is goed, staat alleen nog niet in `main`) |
| **awesome-music-gear-firmware: nieuwe entry** | https://github.com/Lapin/awesome-music-gear-firmware/pull/32 | OPEN, mergeable |
| Mooring: signed catalogus | https://github.com/cicloid/awesome-fm-1/issues/16 | OPEN, 3 comments (allemaal van ons), 0 van Gustavo |
| fm1-emu: CHOPPAH op de pagina | https://github.com/joakimeriksson/fm1-emu/pull/145 | OPEN, mergeable — de maintainer wacht op de laatste audio-checks |
| fm1-emu: Hub-nieuwekomers live | https://github.com/joakimeriksson/fm1-emu/pull/146 | OPEN, mergeable — bevat óók de CHOPPAH-entry |

**Let op:** joakimeriksson heeft op #141 wél geantwoord (22:18) — de alias `choppah-latest.fwsc`
is goed bevonden. Hij zegt dat de entry ná de catalogus-refresh (#143, gemerged) in de lijst
komt; dat is PR #145, en #146 doet hetzelfde plus de live Hub-nieuwekomers.

## Waar CHOPPAH nu wel/niet staat (stand 2026-11-07 02:30 UTC, live geverifieerd)

| Catalogus | Status |
|---|---|
| **Firmware Hub** | **wel** ✅ — `id: choppah`, v0.99, `added 2026-11-04`, ★8, 48 installs, `provenance.verified: true`. Catalogus: 161 entries, `updated 2026-11-07 02:03 UTC`. **De sync loopt drie uur achter: v1.0 (met de batterij in de header) wordt binnenkort opgepakt** en dan verdwijnt het `beta: true` (dat hangt aan de 0.x-versie) |
| **mutant.cloud** | **wel** ✅ — https://mutant.cloud/#/p/choppah, **v1.0**, `FM-1_86010000`, sha256 `05eb16c4…`, `listedBy: action:profikid` |
| **fm1-editor** | **wel** ✅ — kaart + slicer-foto (PR #451 gemerged); de release-link loopt soms achter → upstream-patroon (25 entries hebben dezelfde afwijking), niet onze fout |
| **aroum/fm1-custom-fw** | **wel** ✅ — rij 91 (PR #24 gemerged) |
| **Lapin/awesome-music-gear-firmware** | **wel** ✅ — PR #32 gemerged 6 nov 08:17 |
| **altstrument.org** | **wel** ✅ — `data-fw="choppah"`, release-link volgt de Hub |
| **FM1 Manager / FM-SWITCH / FM-1-Swap** | **wel** ✅ — `discovered.json`, id `fm1breakchoppah` (de versie loopt daar traag mee, maar het pakket is er) |
| **fm1-emu (emulator)** | **wel** ✅ — PR #145/#146 gemerged: 'm staat in de **gegenereerde** `web/firmwares.json` met de alias-URL |
| awesome-fm-1 | **wel**, maar zegt nog "17 breaks" → PR #15 (OPEN, schoonheidsklacht) |
| Atlas | **nee** → PR #3 (OPEN, schoonheidsklacht) |
| Mooring | **nee** → issue #16 (3 comments, 0 antwoord van Gustavo) |
| **2bbb/fm1-firmware-collection** | **wel** ✅ — `profikid__fm1-break-choppah` met de hub-versie; draait dagelijks om 03:17 |
| **fm1firmwarehub.online** | **niet** → Netlify-formulier op /submit/ (hieronder) |

### De Hub-listing is binnen — dat haalt de hele keten op

De Hub staat sinds **4 november 2026** live. De afhankelijke catalogi volgen de Hub
zelf: mutant.cloud, FM1 Manager, FM-SWITCH, FM-1-Swap, altstrument, 2bbb en de emulator. Eén
Hub-listing zet CHOPPAH overal neer — dat is de reden dat de mail belangrijker was dan de PR's.

**Nog te doen zonder dat iemand iets hoeft te mergen:** niets. De openstaande PR's zijn
schoonheidsklachten (een stale "17 breaks", een ontbrekende tabel-regel), geen blokkades.

## mutant.cloud — de makkelijkste route, al gelopen

[mutant.cloud](https://mutant.cloud/#/p/choppah) is een zelfbedienende catalogus: makers loggen in met GitHub en
beheren hun eigen listing, niemand hoeft een mail te sturen. Het pakket wordt geverifieerd (sha256, device-ID
in de pakketheader) en vanaf de site over USB-MIDI geïnstalleerd.

De listing is aangemaakt door `.github/workflows/mutant.yml` in de repo. **Dat is er nu in**, dus elke
nieuwe release is er automatisch. Handmatig draaien kan ook:

```
gh workflow run mutant.yml --repo profikid/fm1-break-choppah -f tag=v1.0
```

> Let op: de `release: published`-trigger vuurt nooit, omdat de release door de build-workflow met de
> standaard `GITHUB_TOKEN` gemaakt wordt en events uit `GITHUB_TOKEN` geen andere workflows triggeren.
> Daarom draait de workflow met `workflow_dispatch` en een tag.

## fm1firmwarehub.online — nog een catalogus, met een formulier

De site heeft een vergelijkingsmatrix met 30 firmwares en een **Submit Firmware**-formulier:
https://fm1firmwarehub.online/submit/

Het is een Netlify-formulier met deze velden:

| Veld | Invullen |
|---|---|
| Firmware name | `CHOPPAH` |
| Developer name | `Laurens Profittlich` |
| Link to the developer's release or source page | `https://github.com/profikid/fm1-break-choppah` |
| Price & license | `Free, MPL-2.0` |
| Short description | de `what` uit `fmhub.json` |
| Contact email | **jouw e-mail** — het enige veld dat ik niet kan invullen |

Dat is een van de twee plekken waar alleen jij iets kunt doen (naast de Hub-mail).


## Belangrijk: de Hub stuurt zelf mail

Sven (zvenson, de Hub) mailt alle firmware-makers over de UC25HQ80-flash — dat staat in de release notes van
SLOOP 2.8.5. Firmwares die de fix niet hebben, kunnen op die units niets installeren. CHOPPAH heeft 'm wél.
Dat is het sterkste verkooppunt in de aankondigingen.
