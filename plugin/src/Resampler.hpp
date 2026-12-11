/* SPDX-License-Identifier: MPL-2.0 */
/* A streaming stereo resampler: the engine renders at 44.1 kHz (BRK_SR, fixed through the whole engine), the host
 * runs at its own rate. Windowed sinc (32 taps, Kaiser, 512 phases linearly interpolated), the cutoff at the lower
 * of the two Nyquists. Latency: 16 input samples. No allocation after setup(). */
#pragma once
#include <cmath>
#include <cstring>
#include <vector>

namespace chp {

class Resampler {
public:
    static constexpr int kHalf = 16;
    static constexpr int kTaps = 2 * kHalf;
    static constexpr int kPhases = 512;

    void setup(double inRate, double outRate, int maxOut)
    {
        step_ = inRate / outRate;
        double fc = (outRate < inRate ? outRate / inRate : 1.0) * 0.96;
        table_.assign((size_t)(kPhases + 1) * kTaps, 0.0f);
        for (int p = 0; p <= kPhases; p++) {
            double frac = (double)p / kPhases, sum = 0.0;
            float *t = &table_[(size_t)p * kTaps];
            for (int k = 0; k < kTaps; k++) {
                double d = (double)(k - kHalf + 1) - frac;   /* tap k reads x[floor(t) - kHalf + 1 + k] */
                double s = d == 0.0 ? fc : std::sin(M_PI * fc * d) / (M_PI * d);
                double w = kaiser(d / kHalf, 8.0);
                t[k] = (float)(s * w);
                sum += s * w;
            }
            for (int k = 0; k < kTaps; k++)
                t[k] = (float)(t[k] / sum);
        }
        cap_ = (size_t)(maxOut * step_) + 4 * kTaps + 1024;
        bl_.assign(cap_, 0.0f);
        br_.assign(cap_, 0.0f);
        reset();
    }

    void reset()
    {
        std::fill(bl_.begin(), bl_.end(), 0.0f);
        std::fill(br_.begin(), br_.end(), 0.0f);
        have_ = kHalf;                   /* kHalf zeros ahead of the first real sample */
        pos_ = (double)kHalf - 1.0;
    }

    /* the input frames still to push before n outputs can be pulled */
    int needed(int n) const
    {
        if (n <= 0) return 0;
        long last = (long)std::floor(pos_ + (n - 1) * step_) + kHalf;    /* the highest index read */
        long want = last + 1 - (long)have_;
        return want > 0 ? (int)want : 0;
    }

    void push(const float *l, const float *r, int n)
    {
        if (have_ + (size_t)n > cap_)    /* (can't happen with setup's capacity; drop rather than overrun) */
            n = (int)(cap_ - have_);
        std::memcpy(&bl_[have_], l, sizeof(float) * (size_t)n);
        std::memcpy(&br_[have_], r, sizeof(float) * (size_t)n);
        have_ += (size_t)n;
    }

    void pull(float *l, float *r, int n)
    {
        for (int i = 0; i < n; i++) {
            double fl = std::floor(pos_);
            long base = (long)fl - kHalf + 1;
            double fp = (pos_ - fl) * kPhases;
            int ph = (int)fp;
            float a = (float)(fp - ph);
            const float *t0 = &table_[(size_t)ph * kTaps], *t1 = t0 + kTaps;
            const float *xl = &bl_[(size_t)base], *xr = &br_[(size_t)base];
            float sl = 0.0f, sr = 0.0f;
            for (int k = 0; k < kTaps; k++) {
                float c = t0[k] + (t1[k] - t0[k]) * a;
                sl += c * xl[k];
                sr += c * xr[k];
            }
            l[i] = sl;
            r[i] = sr;
            pos_ += step_;
        }
        long drop = (long)std::floor(pos_) - kHalf;   /* what no later output reads */
        if (drop > (long)have_)                       /* (never more than it holds) */
            drop = (long)have_;
        if (drop > 0) {
            size_t d = (size_t)drop;
            std::memmove(bl_.data(), bl_.data() + d, sizeof(float) * (have_ - d));
            std::memmove(br_.data(), br_.data() + d, sizeof(float) * (have_ - d));
            have_ -= d;
            pos_ -= (double)d;
        }
    }

    double step() const { return step_; }
    int room() const { return (int)(cap_ - have_); }   /* input frames push() can still take */

private:
    static double bessel0(double x)
    {
        double s = 1.0, t = 1.0;
        for (int k = 1; k < 30; k++) {
            t *= (x / (2.0 * k)) * (x / (2.0 * k));
            s += t;
        }
        return s;
    }
    static double kaiser(double x, double beta)
    {
        if (x <= -1.0 || x >= 1.0) return 0.0;
        return bessel0(beta * std::sqrt(1.0 - x * x)) / bessel0(beta);
    }

    double step_ = 1.0, pos_ = 0.0;
    size_t have_ = 0, cap_ = 0;
    std::vector<float> table_, bl_, br_;
};

}  // namespace chp
