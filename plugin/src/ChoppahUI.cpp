/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH VST3: the editor. The break on top (its slices, the playhead, the key looping), the FM-1's keyboard (16
 * white keys = slices, 11 black keys = the performance pads), then four pages: PLAY, FX CHAIN, PADS, KEY + SLICE.
 * Drawn with NanoVG in CHOPPAH's own colours (app/site/site.css). Immediate mode: each frame lays out its hit
 * regions, the mouse acts on them. */
#include "DistrhoUI.hpp"
#include "ChoppahPlugin.hpp"
#include "DistrhoStandaloneUtils.hpp"
#include "DistrhoPluginUtils.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

START_NAMESPACE_DISTRHO

using namespace chp;

namespace {
constexpr float W = DISTRHO_UI_DEFAULT_WIDTH, H = DISTRHO_UI_DEFAULT_HEIGHT;
const Color BG(14, 13, 11), PANEL(23, 21, 16), RAISE(32, 29, 22), LINE(47, 42, 32);
const Color FG(237, 230, 212), DIM(163, 154, 133), FAINT(107, 99, 83);
const Color AMBER(255, 178, 26), AMBER_SOFT(255, 178, 26, 0.16f), HOT(255, 243, 211), PADC(159, 176, 208);
const Color ROLE_C[N_ROLES] = {Color(255, 178, 26), Color(226, 96, 58), Color(159, 176, 208), Color(97, 148, 131)};
const char ROLE_L[N_ROLES] = {'K', 'S', 'H', 'P'};

enum Act {
    A_NONE, A_KNOB, A_TOGGLE, A_BREAK_PREV, A_BREAK_NEXT, A_BREAK_OPEN, A_LOAD, A_PLAYMODE, A_TAB, A_WHITE, A_BLACK,
    A_SLICE, A_BROWSE_ITEM, A_BROWSE_CLOSE, A_USERBARS, A_SELECT, A_FXTYPE, A_POPUP_ITEM, A_POPUP_CLOSE, A_TEMPOSRC,
    A_FREEPLAY, A_CTX_ITEM, A_CTX_CLOSE, A_SA_MIDI, A_SA_BUFFER
};
enum { CTX_LEARN, CTX_FORGET, CTX_CANCEL, CTX_DEFAULT };
struct Region {
    float x, y, w, h;
    Act act;
    int arg;
};
enum { PAGE_PLAY, PAGE_FX, PAGE_PADS, PAGE_KEY, NPAGES };
const char *const PAGE_NAMES[NPAGES] = {"PLAY", "FX CHAIN", "PADS", "KEY + SLICE"};
/* the FM-1's 16 white keys (F3..G5): the black key after white key i */
const int BLACK_AFTER[BRK_NPADS] = {0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14};
}  // namespace

class ChoppahUI : public UI {
public:
    ChoppahUI() : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT)
    {
        loadSharedResources();
        for (uint32_t i = 0; i < pCount; i++) {
            values_[i] = param(i).def;
            ccOf_[i] = -1;
        }
        const double sf = getScaleFactor();
        setGeometryConstraints((uint)(W * 0.6 * sf), (uint)(H * 0.6 * sf), true, false);
        if (sf != 1.0)
            setSize((uint)(W * sf), (uint)(H * sf));
        dsp_ = static_cast<ChoppahPlugin *>(getPluginInstancePointer());
    }

protected:
    /* ------------------------------------------------------------------------------------------ from the DSP --- */
    void parameterChanged(uint32_t index, float value) override
    {
        if (index < pCount) {
            values_[index] = value;
            repaint();
        }
    }
    void stateChanged(const char *, const char *) override {}

    void uiIdle() override
    {
        if (dsp_) {
            /* MIDI learn: the map for the knobs' tags; a change to it saved with the project ("midimap" state) */
            for (auto &c : ccOf_)
                c = -1;
            for (int cc = 0; cc < 128; cc++) {
                const int p = dsp_->uiParamOfCc(cc);
                if (p >= 0 && p < (int)pCount) {
                    ccOf_[p] = (int8_t)cc;
                    values_[p] = dsp_->uiParamValue((uint32_t)p);   /* (a CC moves it: show where it is) */
                }
            }
            if (dsp_->uiLearnSeq() != learnSeq_) {
                learnSeq_ = dsp_->uiLearnSeq();
                setState("midimap", dsp_->midiMapString().c_str());
            }
            learning_ = dsp_->uiLearning();
            if (!standaloneSetup_ && std::strstr(getPluginFormatName(), "Standalone")) {   /* no DAW: its own transport */
                standaloneSetup_ = true;
                setParam(pPlayMode, (float)PLAY_FREE);
                setParam(pFreePlay, 0.0f);
                setParam(pTempoSrc, (float)TEMPO_MANUAL);
                if (supportsMIDI() && !isMIDIEnabled())
                    requestMIDI();
            }
            dsp_->uiStatus(st_);
            if (st_.hasBreak && st_.breakId != peaksId_ && dsp_->uiPeaks(st_.breakId, peaks_))
                peaksId_ = st_.breakId;
        }
        repaint();
    }

    void uiFileBrowserSelected(const char *filename) override
    {
        if (!filename)
            return;
        setState("userwav", filename);
        setParam(pBreak, (float)Library::get().count());
        browser_ = false;
    }

    /* ---------------------------------------------------------------------------------------------- drawing --- */
    void onNanoDisplay() override
    {
        regions_.clear();
        const float s = (float)getWidth() / W;
        scale(s, s);
        beginPath();
        rect(0, 0, W, H);
        fillColor(BG);
        fill();
        fontFace(NANOVG_DEJAVU_SANS_TTF);

        drawHeader();
        drawWave(20, 66, 1000, 172);
        drawKeys(20, 250, 1000, 112);
        drawTabs(20, 374);
        switch (page_) {
        case PAGE_PLAY: drawPlay(20, 410); break;
        case PAGE_FX: drawFx(20, 410); break;
        case PAGE_PADS: drawPads(20, 410); break;
        case PAGE_KEY: drawKey(20, 410); break;
        }
        if (browser_)
            drawBrowser();
        if (popupParam_ >= 0)
            drawPopup();
        if (ctxParam_ >= 0)
            drawContext();
    }

    void drawContext()                         /* the right-click menu: MIDI learn and the default */
    {
        const ParamInfo &p = param((uint32_t)ctxParam_);
        std::vector<std::pair<int, std::string>> items;
        if (learning_ == ctxParam_)
            items.push_back({CTX_CANCEL, "CANCEL LEARN"});
        else
            items.push_back({CTX_LEARN, "MIDI LEARN"});
        if (ccOf_[ctxParam_] >= 0)
            items.push_back({CTX_FORGET, "FORGET CC " + std::to_string(ccOf_[ctxParam_])});
        items.push_back({CTX_DEFAULT, "RESET TO DEFAULT"});
        const float w = 170, rh = 22, h = 26 + items.size() * rh + 6;
        float x = std::min(ctxX_, W - w - 4), y = std::min(ctxY_, H - h - 4);
        addRegion(0, 0, W, H, A_CTX_CLOSE);
        box(x, y, w, h, PANEL, 5);
        outline(x, y, w, h, AMBER, 5);
        label(x + 10, y + 13, p.name, 9, FAINT);
        for (size_t i = 0; i < items.size(); i++) {
            const float iy = y + 24 + i * rh;
            label(x + 12, iy + rh / 2, items[i].second.c_str(), 10.5f, FG);
            addRegion(x + 4, iy, w - 8, rh, A_CTX_ITEM, items[i].first);
        }
    }

    /* text helpers */
    void label(float x, float y, const char *t, float size, const Color &c, int align = ALIGN_LEFT | ALIGN_MIDDLE)
    {
        fontSize(size);
        fillColor(c);
        textAlign(align);
        text(x, y, t, nullptr);
    }
    void box(float x, float y, float w, float h, const Color &f, float r = 4.0f)
    {
        beginPath();
        roundedRect(x, y, w, h, r);
        fillColor(f);
        fill();
    }
    void outline(float x, float y, float w, float h, const Color &c, float r = 4.0f, float sw = 1.0f)
    {
        beginPath();
        roundedRect(x + 0.5f, y + 0.5f, w - 1.0f, h - 1.0f, r);
        strokeColor(c);
        strokeWidth(sw);
        stroke();
    }
    void addRegion(float x, float y, float w, float h, Act a, int arg = 0) { regions_.push_back({x, y, w, h, a, arg}); }

    void drawHeader()
    {
        label(20, 24, "CHOPPAH", 27, AMBER);
        label(21, 46, "BREAKBEAT INSTRUMENT", 9.5f, FAINT);

        /* the break: < NAME > */
        const float bx = 214, bw = 400;
        box(bx, 10, bw, 42, PANEL);
        outline(bx, 10, bw, 42, LINE);
        label(bx + 16, 31, "<", 18, DIM, ALIGN_CENTER | ALIGN_MIDDLE);
        label(bx + bw - 16, 31, ">", 18, DIM, ALIGN_CENTER | ALIGN_MIDDLE);
        addRegion(bx, 10, 32, 42, A_BREAK_PREV);
        addRegion(bx + bw - 32, 10, 32, 42, A_BREAK_NEXT);
        addRegion(bx + 32, 10, bw - 64, 42, A_BREAK_OPEN);
        char line[96];
        if (st_.hasBreak) {
            label(bx + 40, 24, st_.name, 16, FG);
            std::snprintf(line, sizeof line, "%s  |  %.2f BPM  |  %d BAR%s  |  %u SLICES", st_.category, st_.bpm,
                          st_.bars, st_.bars == 1 ? "" : "S", st_.nslices);
            label(bx + 40, 42, line, 9.5f, DIM);
        } else
            label(bx + 40, 31, st_.engineOk ? "NO BREAK" : "16 CHOPPAH INSTANCES AT MOST", 13, DIM);
        if (st_.loading)
            label(bx + bw - 40, 24, "LOADING", 9, AMBER, ALIGN_RIGHT | ALIGN_MIDDLE);

        /* LOAD WAV */
        box(624, 10, 92, 42, RAISE);
        outline(624, 10, 92, 42, LINE);
        label(670, 31, "LOAD WAV", 11, FG, ALIGN_CENTER | ALIGN_MIDDLE);
        addRegion(624, 10, 92, 42, A_LOAD);

        /* play mode */
        const float px = 730, pw = 290;
        const int mode = (int)values_[pPlayMode];
        static const char *const PM[3] = {"HOST SYNC", "KEYS ONLY", "FREE RUN"};
        for (int i = 0; i < 3; i++) {
            const float x = px + i * (pw / 3);
            box(x + 1, 10, pw / 3 - 2, 22, i == mode ? AMBER : RAISE, 3);
            label(x + pw / 6, 21, PM[i], 9.5f, i == mode ? BG : DIM, ALIGN_CENTER | ALIGN_MIDDLE);
            addRegion(x, 10, pw / 3, 22, A_PLAYMODE, i);
        }
        const bool running = st_.st.playing;
        if (mode == PLAY_FREE) {               /* FREE RUN's own PLAY / STOP (the space bar too, standalone) */
            const bool on = values_[pFreePlay] >= 0.5f;
            const float bx2 = px + pw - 92, by = 35;
            box(bx2, by, 92, 19, on ? AMBER : RAISE, 3);
            beginPath();
            if (on)
                rect(bx2 + 10, by + 5, 9, 9);
            else {
                moveTo(bx2 + 10, by + 4);
                lineTo(bx2 + 19, by + 9.5f);
                lineTo(bx2 + 10, by + 15);
                closePath();
            }
            fillColor(on ? BG : AMBER);
            fill();
            label(bx2 + 56, by + 10, on ? "STOP" : "PLAY", 10, on ? BG : FG, ALIGN_CENTER | ALIGN_MIDDLE);
            addRegion(bx2, by, 92, 19, A_FREEPLAY);
        }
        std::snprintf(line, sizeof line, "%.1f BPM", st_.tempo);
        label(px + 2, 44, line, 12, FG);
        std::snprintf(line, sizeof line, "TEMPO: %s", (int)values_[pTempoSrc] == TEMPO_HOST ? "HOST" : "MANUAL");
        label(px + 86, 44, line, 9.5f, DIM);
        addRegion(px + 80, 36, 100, 16, A_TEMPOSRC);
        if (mode != PLAY_FREE) {
            beginPath();
            circle(px + pw - 8, 44, 4.5f);
            fillColor(running ? AMBER : LINE);
            fill();
            label(px + pw - 18, 44, running ? "RUNNING" : "STOPPED", 9.5f, running ? AMBER : FAINT,
                  ALIGN_RIGHT | ALIGN_MIDDLE);
        }
        if (st_.error[0])
            label(bx, 60, st_.error, 9.5f, ROLE_C[1]);
    }

    void drawWave(float x, float y, float w, float h)
    {
        box(x, y, w, h, PANEL, 6);
        outline(x, y, w, h, LINE, 6);
        if (!st_.hasBreak || !st_.len)
            return;
        const float top = y + 18, bot = y + h - 18, mid = (top + bot) * 0.5f, amp = (bot - top) * 0.5f - 2;
        const float len = (float)st_.len;
        auto X = [&](float smp) { return x + w * smp / len; };
        const int ns = (int)st_.nslices;

        /* the slice playing, the key's loop window, the selected slice */
        if (st_.st.slice >= 0 && st_.st.slice < ns) {
            const float a = X((float)st_.slices[st_.st.slice]), b = X((float)st_.slices[st_.st.slice + 1]);
            beginPath();
            rect(a, top, b - a, bot - top);
            fillColor(AMBER_SOFT);
            fill();
        }
        if (st_.st.key >= 0 && st_.st.key_w > 1.0f) {
            float a = X(st_.st.key_lo), b = X(st_.st.key_lo + st_.st.key_w);
            beginPath();
            rect(a, top - 4, std::min(b, x + w) - a, 3);
            if (b > x + w)
                rect(x, top - 4, b - (x + w), 3);
            fillColor(HOT);
            fill();
        }
        if (sel_ >= 0 && sel_ < ns) {
            const float a = X((float)st_.slices[sel_]), b = X((float)st_.slices[sel_ + 1]);
            outline(a, top, b - a, bot - top, AMBER, 0, 1.5f);
        }

        /* the waveform */
        if (peaksId_ == st_.breakId) {
            beginPath();
            for (int c = 0; c < kOverview; c++) {
                const float px = x + w * (c + 0.5f) / kOverview;
                moveTo(px, mid - peaks_[c][1] * amp);
                lineTo(px, mid - peaks_[c][0] * amp + 0.5f);
            }
            strokeColor(Color(237, 230, 212, 0.75f));
            strokeWidth(w / kOverview + 0.2f);
            stroke();
        }

        /* the slices: their lines, numbers, roles; a click auditions and selects */
        for (int i = 0; i < ns; i++) {
            const float a = X((float)st_.slices[i]), b = X((float)st_.slices[i + 1]);
            if (i) {
                beginPath();
                moveTo(a + 0.5f, top);
                lineTo(a + 0.5f, bot);
                strokeColor(LINE);
                strokeWidth(1);
                stroke();
            }
            char n[4];
            std::snprintf(n, sizeof n, "%d", i + 1);
            label((a + b) * 0.5f, y + 9, n, 9.5f, i == st_.st.slice ? AMBER : FAINT, ALIGN_CENTER | ALIGN_MIDDLE);
            for (int r = 0, k = 0; r < N_ROLES; r++)
                if (st_.roles[i] >> r & 1u) {
                    char t[2] = {ROLE_L[r], 0};
                    label((a + b) * 0.5f + (k++ - 0.5f * (__builtin_popcount(st_.roles[i]) - 1)) * 10, y + h - 9, t, 9.5f,
                          ROLE_C[r], ALIGN_CENTER | ALIGN_MIDDLE);
                }
            if (i < kKeys)
                addRegion(a, top, b - a, bot - top, A_SLICE, i);
        }

        /* the playhead */
        if (st_.st.pos >= 0.0f && (st_.st.playing || st_.st.key >= 0)) {
            const float px = X(std::fmod(st_.st.pos, len));
            beginPath();
            moveTo(px, top);
            lineTo(px, bot);
            strokeColor(AMBER);
            strokeWidth(1.5f);
            stroke();
        }
    }

    void drawKeys(float x, float y, float w, float h)
    {
        const float kw = w / 16.0f;
        /* the pattern's 16th in the bar, a dot over each key */
        for (int i = 0; i < 16; i++) {
            beginPath();
            circle(x + (i + 0.5f) * kw, y - 7, 2.2f);
            fillColor(st_.st.playing && st_.st.bar16 == i ? AMBER : LINE);
            fill();
        }
        for (int i = 0; i < 16; i++) {
            const bool lit = (st_.heldKeys >> i & 1u) || pressedWhite_ == i || st_.st.key == i;
            const bool sounding = st_.st.slice == i;
            const float kx = x + i * kw;
            box(kx + 1, y, kw - 2, h, lit ? AMBER : sounding ? Color(60, 52, 36) : RAISE, 4);
            if (i == sel_)
                outline(kx + 1, y, kw - 2, h, AMBER, 4, 1.5f);
            char n[4];
            std::snprintf(n, sizeof n, "%d", i + 1);
            label(kx + kw * 0.5f, y + h - 13, n, 12, lit ? BG : DIM, ALIGN_CENTER | ALIGN_MIDDLE);
            char nn[8];
            noteName(noteOfKey((int)values_[pKeyLayout], (int)values_[pOctave], i), nn, sizeof nn);
            label(kx + kw * 0.5f, y + h - 30, nn, 8.5f, lit ? BG : FAINT, ALIGN_CENTER | ALIGN_MIDDLE);
            addRegion(kx, y + h * 0.58f, kw, h * 0.42f, A_WHITE, i);
        }
        for (int p = 0; p < (int)BRK_NPADS; p++) {
            const float cx = x + (BLACK_AFTER[p] + 1) * kw, bw = kw * 0.74f, bh = h * 0.58f;
            const bool lit = (st_.st.pads >> p & 1u) || (st_.heldPads >> p & 1u) || pressedBlack_ == p;
            box(cx - bw / 2, y - 2, bw, bh, lit ? PADC : BG, 4);
            outline(cx - bw / 2, y - 2, bw, bh, lit ? PADC : LINE, 4);
            label(cx, y + 16, PAD_SHORT[p], 9.5f, lit ? BG : FG, ALIGN_CENTER | ALIGN_MIDDLE);
            if (p < 3) {
                char d[12];
                formatValue(pRollDiv1 + (uint32_t)p, values_[pRollDiv1 + p], d, sizeof d);
                label(cx, y + 31, d, 9, lit ? BG : DIM, ALIGN_CENTER | ALIGN_MIDDLE);
            }
            char nn[8];
            noteName(noteOfKey((int)values_[pKeyLayout], (int)values_[pOctave], 16 + p), nn, sizeof nn);
            label(cx, y + bh - 10, nn, 8.5f, lit ? BG : FAINT, ALIGN_CENTER | ALIGN_MIDDLE);
            addRegion(cx - bw / 2, y - 2, bw, bh, A_BLACK, p);
        }
    }

    void drawTabs(float x, float y)
    {
        float tx = x;
        for (int i = 0; i < NPAGES; i++) {
            const float tw = 120;
            box(tx, y, tw - 4, 26, i == page_ ? AMBER : PANEL, 3);
            label(tx + (tw - 4) / 2, y + 13, PAGE_NAMES[i], 10.5f, i == page_ ? BG : DIM, ALIGN_CENTER | ALIGN_MIDDLE);
            addRegion(tx, y, tw - 4, 26, A_TAB, i);
            tx += tw;
        }
        if (isUsingNativeAudio()) {            /* the standalone: MIDI in and the audio buffer */
            char t[48];
            const bool midiOn = isMIDIEnabled();
            std::snprintf(t, sizeof t, "MIDI IN: %s", midiOn ? "ON" : supportsMIDI() ? "OFF (CLICK)" : "NONE");
            box(x + 640, y + 2, 170, 22, midiOn ? Color(60, 52, 36) : RAISE, 3);
            label(x + 725, y + 13, t, 9.5f, midiOn ? AMBER : DIM, ALIGN_CENTER | ALIGN_MIDDLE);
            if (supportsMIDI() && !midiOn)
                addRegion(x + 640, y + 2, 170, 22, A_SA_MIDI);
            std::snprintf(t, sizeof t, "BUFFER: %u", getBufferSize());
            box(x + 820, y + 2, 180, 22, RAISE, 3);
            label(x + 910, y + 13, t, 9.5f, supportsBufferSizeChanges() ? FG : DIM, ALIGN_CENTER | ALIGN_MIDDLE);
            if (supportsBufferSizeChanges())
                addRegion(x + 820, y + 2, 180, 22, A_SA_BUFFER);
        } else
            label(x + 1000, y + 13, keysHint().c_str(), 9, FAINT, ALIGN_RIGHT | ALIGN_MIDDLE);
    }

    /* where the keys are on a MIDI keyboard, in the layout chosen */
    std::string keysHint() const
    {
        const int lay = (int)values_[pKeyLayout], oct = (int)values_[pOctave];
        char lo[8], hi[8], plo[8], phi[8], t[160];
        noteName(noteOfKey(lay, oct, 0), lo, sizeof lo);
        noteName(noteOfKey(lay, oct, 15), hi, sizeof hi);
        noteName(noteOfKey(lay, oct, 16), plo, sizeof plo);
        noteName(noteOfKey(lay, oct, 26), phi, sizeof phi);
        if (lay == LAYOUT_CHROMATIC)
            std::snprintf(t, sizeof t, "MIDI: %s-%s SLICES  |  %s-%s PADS  |  OTHER NOTES OFF", lo, hi, plo, phi);
        else
            std::snprintf(t, sizeof t, "MIDI: WHITE KEYS %s-%s SLICES  |  BLACK KEYS PADS  |  OTHER NOTES OFF", lo, hi);
        return t;
    }

    void section(float x, float y, float w, const char *t)
    {
        label(x, y, t, 9.5f, AMBER);
        beginPath();
        moveTo(x, y + 8);
        lineTo(x + w, y + 8);
        strokeColor(LINE);
        strokeWidth(1);
        stroke();
    }

    /* a knob: cw wide, its label above, its value below; a click on a choice steps it, a drag turns it */
    /* MIDI learn's mark on a control: LEARN while it waits for a CC, the CC once it has one */
    void learnTag(float x, float y, float cw, uint32_t pi)
    {
        if (learning_ == (int)pi) {
            box(x + 2, y - 2, cw - 4, 66, Color(255, 178, 26, 0.10f), 4);
            outline(x + 2, y - 2, cw - 4, 66, AMBER, 4, 1.5f);
            label(x + cw - 5, y + 4, "LEARN", 8, AMBER, ALIGN_RIGHT | ALIGN_MIDDLE);
        } else if (ccOf_[pi] >= 0) {
            char t[8];
            std::snprintf(t, sizeof t, "CC%d", ccOf_[pi]);
            label(x + cw - 5, y + 4, t, 8, PADC, ALIGN_RIGHT | ALIGN_MIDDLE);
        }
    }

    void knob(float x, float y, uint32_t pi, float cw = 78, float r = 17, const char *name = nullptr)
    {
        learnTag(x, y, cw, pi);
        const ParamInfo &p = param(pi);
        const float cx = x + cw / 2, cy = y + 30;
        label(cx, y + 6, name ? name : p.shortName, 9, DIM, ALIGN_CENTER | ALIGN_MIDDLE);
        if (p.kind == K_BOOL) {
            const bool on = values_[pi] >= 0.5f;
            box(cx - 22, cy - 11, 44, 22, on ? AMBER : RAISE, 11);
            label(cx, cy, on ? "ON" : "OFF", 10, on ? BG : DIM, ALIGN_CENTER | ALIGN_MIDDLE);
            addRegion(x, y, cw, 64, A_TOGGLE, (int)pi);
            return;
        }
        const float lo = 0.75f * (float)M_PI, hi = 2.25f * (float)M_PI;
        float mx = pi == pBreak ? (float)Library::get().count() : p.max;
        float t = (values_[pi] - p.min) / (mx - p.min);
        t = std::max(0.0f, std::min(1.0f, t));
        beginPath();
        arc(cx, cy, r, lo, hi, CW);
        strokeColor(LINE);
        strokeWidth(4);
        lineCap(ROUND);
        stroke();
        const float a0 = p.min < 0.0f && p.kind != K_CHOICE ? lo + (hi - lo) * (-p.min / (mx - p.min)) : lo;
        const float a1 = lo + (hi - lo) * t;
        if (std::fabs(a1 - a0) > 0.01f) {
            beginPath();
            arc(cx, cy, r, std::min(a0, a1), std::max(a0, a1), CW);
            strokeColor(drag_ == (int)pi ? HOT : AMBER);
            strokeWidth(4);
            stroke();
        }
        beginPath();
        moveTo(cx + std::cos(a1) * (r - 7), cy + std::sin(a1) * (r - 7));
        lineTo(cx + std::cos(a1) * (r + 1), cy + std::sin(a1) * (r + 1));
        strokeColor(FG);
        strokeWidth(2);
        stroke();
        char v[32];
        formatValue(pi, values_[pi], v, sizeof v);
        label(cx, cy + r + 10, v, 9.5f, FG, ALIGN_CENTER | ALIGN_MIDDLE);
        addRegion(x, y, cw, 64, A_KNOB, (int)pi);
    }

    void drawPlay(float x, float y)
    {
        section(x, y, 640, "BREAK");
        const uint32_t row1[] = {pPitch, pPitchMode, pGrain, pSwing, pGate, pSnap, pBreakLevel, pVelocity};
        for (int i = 0; i < 8; i++)
            knob(x + i * 80, y + 18, row1[i]);
        section(x + 680, y, 320, "MASTER");
        const uint32_t row1b[] = {pFxWet, pDj, pOutput};
        for (int i = 0; i < 3; i++)
            knob(x + 680 + i * 80, y + 18, row1b[i]);
        knob(x + 680 + 3 * 80, y + 18, pTempo, 78, 17, values_[pTempoSrc] >= 0.5f ? "MANUAL BPM" : "MANUAL BPM (OFF)");
        section(x, y + 118, 400, "GENERATOR");
        const uint32_t row2[] = {pComplexity, pAnchor, pRoll, pFill, pPhrase};
        for (int i = 0; i < 5; i++)
            knob(x + i * 80, y + 136, row2[i]);
        section(x + 430, y + 118, 160, "KEYBOARD");
        knob(x + 430, y + 136, pKeyLayout);
        knob(x + 510, y + 136, pOctave);
        section(x + 630, y + 118, 370, "NOTES");
        const bool fm1 = (int)values_[pKeyLayout] == LAYOUT_FM1;
        const char *const NOTE[] = {
            fm1 ? "White keys play the 16 slices, black keys the 11 pads," : "Chromatic (the firmware's MIDI notes):",
            fm1 ? "as on the FM-1. OCTAVE moves them on your keyboard." : "C3-D#4 the slices, E4-D5 the pads.",
            "Right-click any knob for MIDI LEARN. Hold a white key to loop.",
            "COMPLEX above 0: the generator rearranges the loop.",
            "Notes outside the keyboard above do nothing.",
            "Mod wheel: the record under TAPE STOP's SCRATCH.",
        };
        for (int i = 0; i < 6; i++)
            label(x + 630, y + 140 + i * 16, NOTE[i], 9.5f, i < 2 ? FG : DIM);
    }

    void drawFx(float x, float y)
    {
        const float cw = 1000.0f / kSlots;
        for (int s = 0; s < kSlots; s++) {
            const float sx = x + s * cw;
            const int type = (int)values_[slotParam(s, SL_TYPE)];
            box(sx + 2, y, cw - 4, 232, PANEL, 6);
            char n[8];
            std::snprintf(n, sizeof n, "%d", s + 1);
            label(sx + 14, y + 16, n, 13, AMBER);
            box(sx + 28, y + 6, cw - 82, 22, RAISE, 3);
            label(sx + 36, y + 17, FXT_NAMES[type], 10.5f, type ? FG : FAINT);
            label(sx + cw - 60, y + 17, "v", 9, DIM, ALIGN_CENTER | ALIGN_MIDDLE);
            addRegion(sx + 28, y + 6, cw - 82, 22, A_FXTYPE, s);
            const uint32_t on = slotParam(s, SL_ON);
            const bool isOn = values_[on] >= 0.5f;
            box(sx + cw - 48, y + 6, 40, 22, isOn && type ? AMBER : RAISE, 11);
            label(sx + cw - 28, y + 17, isOn ? "ON" : "OFF", 9.5f, isOn && type ? BG : DIM, ALIGN_CENTER | ALIGN_MIDDLE);
            addRegion(sx + cw - 48, y + 6, 40, 22, A_TOGGLE, (int)on);
            if (ccOf_[on] >= 0 || learning_ == (int)on) {
                char t[8];
                std::snprintf(t, sizeof t, learning_ == (int)on ? "LEARN" : "CC%d", ccOf_[on]);
                label(sx + cw - 28, y + 34, t, 8, learning_ == (int)on ? AMBER : PADC, ALIGN_CENTER | ALIGN_MIDDLE);
            }
            if (!type) {
                label(sx + cw / 2, y + 120, "EMPTY SLOT", 10, FAINT, ALIGN_CENTER | ALIGN_MIDDLE);
                continue;
            }
            for (int j = 0; j < 4; j++) {
                const char *nm = FXT_PARAM_NAMES[type][j];
                if (nm[0] == '-')
                    continue;
                knob(sx + 6 + (j % 2) * (cw - 12) / 2, y + 40 + (j / 2) * 92, slotParam(s, SL_P1 + j), (cw - 12) / 2, 19,
                     nm);
            }
        }
    }

    void drawPads(float x, float y)
    {
        struct G { const char *name; std::vector<uint32_t> p; };
        const G row1[] = {{"ROLL", {pRollDiv1, pRollDiv2, pRollDiv3, pRollLevel, pRollDecay, pRollPitch}},
                          {"REVERSE", {pRevSpeed}},
                          {"HALF SPEED", {pHalfMode, pHalfSpeed, pHalfPitch, pDblMode, pDblRate, pDblPitch}},
                          {"TAPE STOP", {pStopMode, pStopBeats, pSpinSteps}}};
        const G row2[] = {{"GATE", {pGateDiv, pGateLen}},
                          {"RANDOM", {pRndMode, pRndAmount, pRndPitch, pRndRange, pRndTwist}},
                          {"GLITCH", {pGltGrid, pGltBars, pGltAmount, pGltVar}},
                          {"FILTER", {pFltTarget, pFltRes, pFltSpeed}},
                          {"DUB", {pDubDiv, pDubFb, pDubTone, pDubMix}}};
        const float cw = 55.5f;
        float gx = x;
        for (const G &g : row1) {
            section(gx, y, g.p.size() * cw - 8, g.name);
            for (size_t i = 0; i < g.p.size(); i++)
                knob(gx + i * cw, y + 16, g.p[i], cw, 14);
            gx += g.p.size() * cw + 4;
        }
        gx = x;
        for (const G &g : row2) {
            section(gx, y + 118, g.p.size() * cw - 8, g.name);
            for (size_t i = 0; i < g.p.size(); i++)
                knob(gx + i * cw, y + 134, g.p[i], cw, 14);
            gx += g.p.size() * cw + 4;
        }
    }

    void drawKey(float x, float y)
    {
        const int k = sel_ < 0 ? 0 : sel_;
        label(x, y + 22, "SLICE", 10, DIM);
        char n[12];
        std::snprintf(n, sizeof n, "%d", k + 1);
        label(x, y + 62, n, 44, AMBER);
        for (int i = 0; i < 16; i++) {          /* pick a slice */
            const float bx = x + (i % 4) * 26, by = y + 98 + (i / 4) * 26;
            box(bx, by, 23, 23, i == k ? AMBER : RAISE, 3);
            std::snprintf(n, sizeof n, "%d", i + 1);
            label(bx + 11.5f, by + 11.5f, n, 9.5f, i == k ? BG : DIM, ALIGN_CENTER | ALIGN_MIDDLE);
            addRegion(bx, by, 23, 23, A_SELECT, i);
        }
        section(x + 140, y, 330, "WHITE KEY (HELD: LOOPS THIS WINDOW)");
        for (int f = 0; f < 4; f++)
            knob(x + 140 + f * 82, y + 18, keyParam(k, f), 82);
        section(x + 500, y, 330, "SLICE FX (WHENEVER THIS SLICE PLAYS)");
        for (int f = 0; f < 4; f++)
            knob(x + 500 + f * 82, y + 18, slxParam(k, f), 82);
        static const char *const HELP[] = {
            "LENGTH: the loop window in slices (1/8 .. 16), from START sixteenths into the slice, at PITCH.",
            "MODE: LOOP, PINGPONG, REVERSE or ONESHOT. The loop restarts on the tempo's grid, playing or stopped.",
            "SLICE FX: a filter, crunch, drive or ring mod on this slice alone, or a throw into the DELAY (ECHO) or REVERB (VERB).",
            "Click a slice in the waveform (or a white key) to hear it and edit it here.",
        };
        for (int i = 0; i < 4; i++)
            label(x + 140, y + 128 + i * 22, HELP[i], 9.5f, DIM);
    }

    void drawBrowser()
    {
        const float x = 20, y = 62, w = 1000, h = 588;
        box(x, y, w, h, BG, 6);
        outline(x, y, w, h, AMBER, 6);
        addRegion(0, 0, W, H, A_BROWSE_CLOSE);       /* (outside the list closes it: found last) */
        addRegion(x, y, w, h, A_NONE);
        label(x + 16, y + 20, "BREAKS", 13, AMBER);
        label(x + 90, y + 20, "Click a break to play it. It comes in on the next 16th while the loop runs.", 9.5f, DIM);
        label(x + w - 16, y + 20, "CLOSE  x", 10, DIM, ALIGN_RIGHT | ALIGN_MIDDLE);
        addRegion(x + w - 80, y + 6, 72, 28, A_BROWSE_CLOSE);
        const Library &lib = Library::get();
        const int cur = st_.factoryIndex;
        const float colW = w / 4, rowH = 19.5f, y0 = y + 46;
        const int rows = 25;
        int slot = 0;
        std::string lastCat;
        std::vector<int> order;                  /* by category (as they first come), the catalogue's order within */
        std::vector<std::string> cats;
        for (const LibraryEntry &e : lib.entries())
            if (std::find(cats.begin(), cats.end(), e.category) == cats.end())
                cats.push_back(e.category);
        for (const std::string &c : cats)
            for (int i = 0; i < lib.count(); i++)
                if (lib.entries()[i].category == c)
                    order.push_back(i);
        auto place = [&](float &ix, float &iy) {
            ix = x + 12 + (slot / rows) * colW;
            iy = y0 + (slot % rows) * rowH;
            slot++;
        };
        for (int i : order) {
            const LibraryEntry &e = lib.entries()[i];
            float ix, iy;
            if (e.category != lastCat) {
                if (slot % rows == rows - 1)
                    slot++;
                place(ix, iy);
                label(ix, iy + rowH / 2, e.category.c_str(), 9, FAINT);
                lastCat = e.category;
            }
            place(ix, iy);
            if (i == cur)
                box(ix - 4, iy + 1, colW - 16, rowH - 2, AMBER, 3);
            char t[64];
            std::snprintf(t, sizeof t, "%s", e.name.c_str());
            label(ix + 2, iy + rowH / 2, t, 10.5f, i == cur ? BG : FG);
            std::snprintf(t, sizeof t, "%.0f", e.bpm);
            label(ix + colW - 24, iy + rowH / 2, t, 9, i == cur ? BG : FAINT, ALIGN_RIGHT | ALIGN_MIDDLE);
            addRegion(ix - 4, iy, colW - 16, rowH, A_BROWSE_ITEM, i);
        }
        /* the user's WAV */
        const float uy = y + h - 40;
        box(x + 12, uy, 120, 28, RAISE, 4);
        label(x + 72, uy + 14, "LOAD WAV...", 10.5f, FG, ALIGN_CENTER | ALIGN_MIDDLE);
        addRegion(x + 12, uy, 120, 28, A_LOAD);
        char t[48];
        formatValue(pUserBars, values_[pUserBars], t, sizeof t);
        std::string b = std::string("WAV BARS: ") + t;
        box(x + 142, uy, 130, 28, RAISE, 4);
        label(x + 207, uy + 14, b.c_str(), 10.5f, FG, ALIGN_CENTER | ALIGN_MIDDLE);
        addRegion(x + 142, uy, 130, 28, A_USERBARS);
        if (st_.factoryIndex < 0 && st_.hasBreak) {
            box(x + 282, uy, 240, 28, AMBER, 4);
            std::string u = std::string("PLAYING YOUR WAV: ") + st_.name;
            label(x + 292, uy + 14, u.c_str(), 10.5f, BG);
        }
        label(x + w - 16, uy + 14, "Your loop is taken as whole bars (AUTO: nearest 125 BPM), leveled, cut into 16 slices.",
              9, FAINT, ALIGN_RIGHT | ALIGN_MIDDLE);
    }

    void drawPopup()
    {
        const ParamInfo &p = param((uint32_t)popupParam_);
        const int n = (int)p.max + 1;
        const float w = 150, rh = 20, h = n * rh + 8;
        float x = popupX_, y = popupY_;
        if (y + h > H - 4) y = H - 4 - h;
        addRegion(0, 0, W, H, A_POPUP_CLOSE);
        box(x, y, w, h, PANEL, 5);
        outline(x, y, w, h, AMBER, 5);
        const int cur = (int)values_[popupParam_];
        for (int i = 0; i < n; i++) {
            const float iy = y + 4 + i * rh;
            if (i == cur)
                box(x + 4, iy, w - 8, rh, AMBER_SOFT, 3);
            label(x + 12, iy + rh / 2, p.choices[i], 10.5f, i == cur ? AMBER : FG);
            addRegion(x + 4, iy, w - 8, rh, A_POPUP_ITEM, i);
        }
    }

    /* -------------------------------------------------------------------------------------------------- input --- */
    const Region *hit(float x, float y) const
    {
        for (size_t i = regions_.size(); i-- > 0;)    /* (the last drawn is on top) */
            if (x >= regions_[i].x && x < regions_[i].x + regions_[i].w && y >= regions_[i].y &&
                y < regions_[i].y + regions_[i].h)
                return &regions_[i];
        return nullptr;
    }

    void setParam(uint32_t i, float v)
    {
        values_[i] = v;
        editParameter(i, true);
        setParameterValue(i, v);
        editParameter(i, false);
        repaint();
    }

    void pressKey(int key, bool on)            /* 0..15 a white key (slice), 16..26 a black key (pad) */
    {
        if (dsp_)
            dsp_->uiKey(key, on);
    }

    void stepBreak(int d)
    {
        const int n = Library::get().count();
        if (n <= 0) return;
        int cur = (int)values_[pBreak];          /* (the break asked for: the engine may not have it yet) */
        if (cur >= n)
            cur = d > 0 ? -1 : 0;                /* (from USER WAV: to the first or the last) */
        cur = ((cur + d) % n + n) % n;
        setParam(pBreak, (float)cur);
    }

    void openLoad()
    {
        FileBrowserOptions o;
        o.title = "CHOPPAH: load a break (WAV)";
        openFileBrowser(o);
    }

    /* A point in the window -> the 1040x660 design. The picture is drawn on a canvas of the widget's size (scaled by
     * getWidth() / W) and DPF shows that canvas stretched over the window's real size. Some hosts (Windows with display
     * scaling, among others) give the window a size the widget hasn't been told of until the user resizes it: the
     * picture still fills the window, so clicks are mapped through the same two steps, not through getWidth() alone. */
    void toDesign(double px, double py, float &x, float &y) const
    {
        const float cw = (float)std::max(1u, getWidth()), ch = (float)std::max(1u, getHeight());
        const Size<uint> ws = getWindow().getSize();
        const float ww = ws.getWidth() ? (float)ws.getWidth() : cw, wh = ws.getHeight() ? (float)ws.getHeight() : ch;
        const float s = cw / W;                  /* the drawing's own scale, on the canvas */
        x = (float)px * (cw / ww) / s;
        y = (float)py * (ch / wh) / s;
    }

    bool onMouse(const MouseEvent &ev) override
    {
        float mx, my;
        toDesign(ev.pos.getX(), ev.pos.getY(), mx, my);
        if (ev.button == 2 && ev.press) {      /* right click: MIDI learn for that control */
            const Region *r = hit(mx, my);
            if (r && (r->act == A_KNOB || r->act == A_TOGGLE) && r->arg != (int)pBreak) {
                ctxParam_ = r->arg;
                ctxX_ = mx;
                ctxY_ = my;
            } else
                ctxParam_ = -1;
            repaint();
            return true;
        }
        if (ev.button != 1)
            return false;
        if (!ev.press) {
            if (drag_ >= 0) {
                if (!dragMoved_) {
                    const ParamInfo &p = param((uint32_t)drag_);
                    if (p.kind == K_CHOICE) {    /* a click on a choice steps it */
                        float v = values_[drag_] + 1.0f;
                        if (v > p.max) v = p.min;
                        setParameterValue((uint32_t)drag_, v);
                        values_[drag_] = v;
                    }
                }
                editParameter((uint32_t)drag_, false);
                drag_ = -1;
            }
            if (pressedWhite_ >= 0) {
                pressKey(pressedWhite_, false);
                pressedWhite_ = -1;
            }
            if (pressedBlack_ >= 0) {
                pressKey(16 + pressedBlack_, false);
                pressedBlack_ = -1;
            }
            repaint();
            return true;
        }
        const Region *r = hit(mx, my);
        if (!r)
            return false;
        switch (r->act) {
        case A_KNOB: {
            const auto now = std::chrono::steady_clock::now();
            const bool dbl = lastClickParam_ == r->arg &&
                             std::chrono::duration<double>(now - lastClick_).count() < 0.32;
            lastClick_ = now;
            lastClickParam_ = r->arg;
            if (dbl) {                           /* a double click: its default */
                setParam((uint32_t)r->arg, param((uint32_t)r->arg).def);
                lastClickParam_ = -1;
                break;
            }
            drag_ = r->arg;
            dragMoved_ = false;
            dragY_ = my;
            dragV_ = values_[r->arg];
            editParameter((uint32_t)r->arg, true);
            break;
        }
        case A_TOGGLE: setParam((uint32_t)r->arg, values_[r->arg] >= 0.5f ? 0.0f : 1.0f); break;
        case A_BREAK_PREV: stepBreak(-1); break;
        case A_BREAK_NEXT: stepBreak(1); break;
        case A_BREAK_OPEN: browser_ = true; break;
        case A_BROWSE_CLOSE: browser_ = false; break;
        case A_BROWSE_ITEM: setParam(pBreak, (float)r->arg); break;
        case A_LOAD: openLoad(); break;
        case A_USERBARS: setParam(pUserBars, (float)(((int)values_[pUserBars] + 1) % 4)); break;
        case A_PLAYMODE: setParam(pPlayMode, (float)r->arg); break;
        case A_TEMPOSRC: setParam(pTempoSrc, values_[pTempoSrc] >= 0.5f ? 0.0f : 1.0f); break;
        case A_TAB: page_ = r->arg; break;
        case A_WHITE:
        case A_SLICE:
            sel_ = r->arg;
            pressedWhite_ = r->arg;
            pressKey(r->arg, true);
            break;
        case A_BLACK:
            pressedBlack_ = r->arg;
            pressKey(16 + r->arg, true);
            break;
        case A_SELECT: sel_ = r->arg; break;
        case A_FXTYPE:
            popupParam_ = (int)slotParam(r->arg, SL_TYPE);
            popupSlot_ = r->arg;
            popupX_ = r->x;
            popupY_ = r->y + r->h + 2;
            break;
        case A_POPUP_ITEM: {                     /* a new effect in the slot: its own starting settings, on */
            const int s = popupSlot_;
            brk_fxslot_t d;
            chp_engine_api(0)->p_brk_fx_slot_defaults(&d, r->arg);
            setParam(slotParam(s, SL_TYPE), (float)r->arg);
            setParam(slotParam(s, SL_P1), std::round(d.p[0] * 10000.0f) / 100.0f);
            setParam(slotParam(s, SL_P2), std::round(d.p[1] * 10000.0f) / 100.0f);
            setParam(slotParam(s, SL_P3), std::round(d.p[2] * 10000.0f) / 100.0f);
            setParam(slotParam(s, SL_MIX), std::round(d.mix * 10000.0f) / 100.0f);
            setParam(slotParam(s, SL_ON), r->arg ? 1.0f : 0.0f);
            popupParam_ = -1;
            break;
        }
        case A_POPUP_CLOSE: popupParam_ = -1; break;
        case A_CTX_CLOSE: ctxParam_ = -1; break;
        case A_CTX_ITEM:
            if (dsp_) {
                if (r->arg == CTX_LEARN) dsp_->uiLearn(ctxParam_);
                else if (r->arg == CTX_CANCEL) dsp_->uiLearn(-1);
                else if (r->arg == CTX_FORGET) dsp_->uiForget((uint32_t)ctxParam_);
            }
            if (r->arg == CTX_DEFAULT)
                setParam((uint32_t)ctxParam_, param((uint32_t)ctxParam_).def);
            ctxParam_ = -1;
            break;
        case A_FREEPLAY: setParam(pFreePlay, values_[pFreePlay] >= 0.5f ? 0.0f : 1.0f); break;
        case A_SA_MIDI: requestMIDI(); break;
        case A_SA_BUFFER: {
            static const uint SIZES[] = {64, 128, 256, 512, 1024, 2048};
            const uint cur = getBufferSize();
            uint next = SIZES[0];
            for (uint sz : SIZES)
                if (sz > cur) { next = sz; break; }
            requestBufferSizeChange(next);
            break;
        }
        case A_NONE: break;
        }
        repaint();
        return true;
    }

    bool onMotion(const MotionEvent &ev) override
    {
        if (drag_ < 0)
            return false;
        float mx, my;
        toDesign(ev.pos.getX(), ev.pos.getY(), mx, my);
        (void)mx;
        const ParamInfo &p = param((uint32_t)drag_);
        const float range = (drag_ == (int)pBreak ? (float)Library::get().count() : p.max) - p.min;
        const float px = (ev.mod & kModifierShift) ? 600.0f : (p.kind == K_CHOICE ? 90.0f : 180.0f);
        if (std::fabs(my - dragY_) > 2.0f)
            dragMoved_ = true;
        if (!dragMoved_)
            return true;
        float v = dragV_ + (dragY_ - my) / px * range;
        v = clampParam((uint32_t)drag_, v);
        if (v != values_[drag_]) {
            values_[drag_] = v;
            setParameterValue((uint32_t)drag_, v);
            repaint();
        }
        return true;
    }

    bool onKeyboard(const KeyboardEvent &ev) override
    {
        if (ev.press && ev.key == ' ' && (int)values_[pPlayMode] == PLAY_FREE) {
            setParam(pFreePlay, values_[pFreePlay] >= 0.5f ? 0.0f : 1.0f);
            return true;
        }
        if (ev.press && ev.key == kKeyEscape && dsp_ && learning_ >= 0) {
            dsp_->uiLearn(-1);
            return true;
        }
        return false;
    }

    bool onScroll(const ScrollEvent &ev) override
    {
        float mx, my;
        toDesign(ev.pos.getX(), ev.pos.getY(), mx, my);
        const Region *r = hit(mx, my);
        if (!r || r->act != A_KNOB)
            return false;
        const uint32_t i = (uint32_t)r->arg;
        const ParamInfo &p = param(i);
        const float step = p.kind == K_FLOAT ? (p.max - p.min) / 100.0f : 1.0f;
        setParam(i, clampParam(i, values_[i] + (ev.delta.getY() > 0 ? step : -step)));
        return true;
    }

private:
    ChoppahPlugin *dsp_ = nullptr;
    ChoppahStatus st_;
    float peaks_[kOverview][2]{};
    uint32_t peaksId_ = 0;
    float values_[pCount];
    std::vector<Region> regions_;
    int page_ = PAGE_PLAY;
    int sel_ = 0;
    bool browser_ = false;
    int drag_ = -1;
    bool dragMoved_ = false;
    float dragY_ = 0, dragV_ = 0;
    int pressedWhite_ = -1, pressedBlack_ = -1;
    int popupParam_ = -1, popupSlot_ = 0;
    float popupX_ = 0, popupY_ = 0;
    std::chrono::steady_clock::time_point lastClick_{};
    int8_t ccOf_[pCount];                      /* MIDI learn: each parameter's CC, -1 none */
    int learning_ = -1;
    uint32_t learnSeq_ = 0;
    int ctxParam_ = -1;
    float ctxX_ = 0, ctxY_ = 0;
    bool standaloneSetup_ = false;
    int lastClickParam_ = -1;

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChoppahUI)
};

UI *createUI() { return new ChoppahUI(); }

END_NAMESPACE_DISTRHO
