/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH VST3: breaks. The factory library (the bundle's Resources/breaks: made by plugin/tools/make_factory.py from
 * breaks/breaks.txt with the firmware's own tools/prep_breaks.py) and the user's own WAVs, prepared the same way
 * (whole bars, the loudness leveled, 16 slices moved onto the hits) at load. */
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
extern "C" {
#include "brk.h"
}

namespace chp {

constexpr int kOverview = 1024;              /* the waveform's columns for the UI */

struct BreakData {                           /* a break ready to play: never changed once made */
    std::vector<int16_t> pcm;
    brk_break_t b{};                         /* b.pcm points into pcm */
    uint8_t roles[BRK_MAX_SLICES]{};         /* the Slice Map (roles_hear) */
    std::string name, category, source;      /* source: the factory index or the user's path */
    float bpm = 0.0f;
    int bars = 0;
    int factoryIndex = -1;                   /* -1: a user WAV */
    uint32_t id = 0;                         /* unique per load (the UI's overview follows it) */
    float peaks[kOverview][2]{};             /* min, max per column */
};

struct LibraryEntry {
    std::string file, name, category;
    float bpm = 0.0f;
    int bars = 0;
    std::vector<uint32_t> slices;
};

class Library {
public:
    static Library &get();
    /* the index from dir (once; later calls with another dir are ignored if one loaded) */
    bool load(const std::string &dir);
    const std::vector<LibraryEntry> &entries() const { return entries_; }
    const std::string &dir() const { return dir_; }
    int count() const { return (int)entries_.size(); }

private:
    std::vector<LibraryEntry> entries_;
    std::string dir_;
    bool loaded_ = false;
};

/* where the factory breaks are: next to the plugin binary, in its bundle (bundlePath may be null) */
std::string findLibraryDir(const char *bundlePath);

bool readWav(const std::string &path, std::vector<float> &mono, uint32_t &rate, std::string *err);
std::unique_ptr<BreakData> loadFactory(int index, std::string *err);
/* barsChoice: 0 auto (the bars that put the tempo nearest 125 BPM), else 1, 2 or 4 */
std::unique_ptr<BreakData> loadUserWav(const std::string &path, int barsChoice, std::string *err);

}  // namespace chp
