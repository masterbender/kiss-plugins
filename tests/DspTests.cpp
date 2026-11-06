// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

// Unit tests for the header-only DSP in common/ (no GUI, no plugin host needed).
#include "Biquad.h"
#include "Dynamics.h"
#include <cstdio>

static int failures = 0;
static int checks = 0;

#define CHECK_NEAR(actual, expected, tol)                                                        \
    do {                                                                                         \
        ++checks;                                                                                \
        const double a_ = (actual), e_ = (expected);                                             \
        if (! (std::abs (a_ - e_) <= (tol))) {                                                   \
            ++failures;                                                                          \
            std::printf ("FAIL %s:%d  %s = %g, expected %g (+-%g)\n", __FILE__, __LINE__, #actual, a_, e_, (double) (tol)); \
        }                                                                                        \
    } while (0)

#define CHECK(cond)                                                                              \
    do {                                                                                         \
        ++checks;                                                                                \
        if (! (cond)) { ++failures; std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

// ---------------------------------------------------------------- compressor

static void testGainComputer()
{
    const float thr = -20.0f, ratio = 4.0f;

    // hard knee
    CHECK_NEAR (rack::compressorOutDb (-40.0f, thr, ratio, 0.0f), -40.0, 1e-4);   // below: unity
    CHECK_NEAR (rack::compressorOutDb (thr,    thr, ratio, 0.0f), thr,   1e-4);   // at threshold
    CHECK_NEAR (rack::compressorOutDb (0.0f,   thr, ratio, 0.0f), -15.0, 1e-4);   // 20 dB over -> 5 dB over

    // soft knee: continuous and monotonic over the whole range, slope 1 -> 1/ratio
    const float knee = 10.0f;
    float prev = rack::compressorOutDb (-60.0f, thr, ratio, knee);
    for (float x = -59.9f; x <= 20.0f; x += 0.1f)
    {
        const float y = rack::compressorOutDb (x, thr, ratio, knee);
        CHECK (y >= prev - 1e-4f);
        CHECK (y - prev < 0.1f + 1e-3f);   // slope never exceeds 1
        prev = y;
    }
    CHECK_NEAR (rack::compressorOutDb (thr - knee, thr, ratio, knee), thr - knee, 1e-4);          // knee start
    CHECK_NEAR (rack::compressorOutDb (thr + knee, thr, ratio, knee), thr + knee / ratio, 1e-3);  // knee end
    const float hi1 = rack::compressorOutDb (10.0f, thr, ratio, knee);
    const float hi2 = rack::compressorOutDb (20.0f, thr, ratio, knee);
    CHECK_NEAR ((hi2 - hi1) / 10.0f, 1.0 / ratio, 1e-4);

    // ratio 1 never changes the level
    for (float x = -80.0f; x <= 0.0f; x += 5.0f)
        CHECK_NEAR (rack::compressorOutDb (x, thr, 1.0f, knee), x, 1e-4);
}

static void testLevelToDb()
{
    CHECK_NEAR (rack::levelToDb (1.0f), 0.0, 1e-4);
    CHECK_NEAR (rack::levelToDb (0.5f), -6.0206, 1e-3);
    CHECK_NEAR (rack::levelToDb (0.0f), rack::dynamicsFloorDb, 1e-4);
    CHECK (std::isfinite (rack::levelToDb (1.0e-30f)));
    CHECK (rack::levelToDb (1.0e-30f) >= rack::dynamicsFloorDb);
}

static void testBallistics()
{
    const double sr = 48000.0;
    const float ms = 10.0f;
    const float c = rack::ballisticsCoef (ms, sr);
    CHECK (c > 0.0f && c < 1.0f);

    // step response reaches 1 - 1/e (63.2%) after one time constant
    rack::GainSmoother s;
    const int n = (int) (0.001 * ms * sr);
    float v = 0.0f;
    for (int i = 0; i < n; ++i) v = s.process (-10.0f, c, c);
    CHECK_NEAR (v / -10.0f, 1.0 - std::exp (-1.0), 0.01);

    // converges to the target
    for (int i = 0; i < (int) sr; ++i) v = s.process (-10.0f, c, c);
    CHECK_NEAR (v, -10.0, 1e-3);

    // attack is used while reduction grows, release while it falls
    rack::GainSmoother a;
    const float fast = rack::ballisticsCoef (1.0f, sr), slow = rack::ballisticsCoef (500.0f, sr);
    const float down = a.process (-10.0f, fast, slow);   // growing -> fast
    rack::GainSmoother b;
    const float down2 = b.process (-10.0f, slow, fast);
    CHECK (down < down2);                                // fast attack moves further
    for (int i = 0; i < 4800; ++i) a.process (-10.0f, fast, slow);   // settle at -10
    const float up = a.process (0.0f, fast, slow);                    // falling -> slow release
    CHECK (up < -9.9f);
}

// -------------------------------------------------------------------- biquad

static void testBiquadResponse()
{
    const double rates[] = { 44100.0, 48000.0, 96000.0 };
    for (double sr : rates)
    {
        // bell: exact gain at the centre, ~0 dB far away
        for (double g : { -12.0, -3.0, 6.0, 15.0 })
        {
            auto c = eq::Coeffs::make (eq::Bell, sr, 1000.0, g, 1.0);
            CHECK_NEAR (c.magnitudeDb (1000.0, sr), g, 0.01);
            CHECK_NEAR (c.magnitudeDb (20.0, sr), 0.0, 0.5);
        }

        // shelves: full gain on the shelf side, 0 dB on the other
        auto ls = eq::Coeffs::make (eq::LowShelf, sr, 200.0, 9.0, 0.707);
        CHECK_NEAR (ls.magnitudeDb (10.0, sr), 9.0, 0.1);
        CHECK_NEAR (ls.magnitudeDb (sr * 0.4, sr), 0.0, 0.1);
        CHECK_NEAR (ls.magnitudeDb (200.0, sr), 4.5, 0.1);   // midpoint at the corner

        auto hs = eq::Coeffs::make (eq::HighShelf, sr, 5000.0, -9.0, 0.707);
        CHECK_NEAR (hs.magnitudeDb (20.0, sr), 0.0, 0.1);
        CHECK_NEAR (hs.magnitudeDb (5000.0, sr), -4.5, 0.1);

        // high/low pass: -3 dB at the corner for Q = 1/sqrt(2), flat in the passband
        auto hp = eq::Coeffs::make (eq::HighPass, sr, 100.0, 0.0, 0.70710678);
        CHECK_NEAR (hp.magnitudeDb (100.0, sr), -3.01, 0.05);
        CHECK_NEAR (hp.magnitudeDb (5000.0, sr), 0.0, 0.1);
        CHECK (hp.magnitudeDb (10.0, sr) < -35.0);

        auto lp = eq::Coeffs::make (eq::LowPass, sr, 8000.0, 0.0, 0.70710678);
        CHECK_NEAR (lp.magnitudeDb (8000.0, sr), -3.01, 0.05);
        CHECK_NEAR (lp.magnitudeDb (100.0, sr), 0.0, 0.1);

        // notch: deep cut at the centre, flat away from it
        auto n = eq::Coeffs::make (eq::Notch, sr, 1000.0, 0.0, 4.0);
        CHECK (n.magnitudeDb (1000.0, sr) < -60.0);
        CHECK_NEAR (n.magnitudeDb (100.0, sr), 0.0, 0.2);

        // band-pass has 0 dB peak at the centre
        auto bp = eq::Coeffs::makeBandPass (sr, 1000.0, 2.0);
        CHECK_NEAR (bp.magnitudeDb (1000.0, sr), 0.0, 0.01);
        CHECK (bp.magnitudeDb (50.0, sr) < -20.0);
    }
}

// poles of z^2 + a1 z + a2 are inside the unit circle iff |a2| < 1 and |a1| < 1 + a2
static bool stable (const eq::Coeffs& c)
{
    return std::isfinite (c.a1) && std::isfinite (c.a2) && std::abs (c.a2) < 1.0 && std::abs (c.a1) < 1.0 + c.a2;
}

static void testBiquadStability()
{
    int unstable = 0;
    for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (int type = 0; type < eq::numTypes; ++type)
            for (double f : { 1.0, 20.0, 1000.0, 20000.0, 30000.0, 1.0e6 })
                for (double g : { -24.0, 0.0, 24.0 })
                    for (double q : { 0.0, 0.1, 0.707, 10.0, 100.0 })
                    {
                        auto c = eq::Coeffs::make (type, sr, f, g, q);
                        if (! stable (c)) ++unstable;
                        CHECK (std::isfinite (c.magnitudeDb (1000.0, sr)));
                    }
    CHECK (unstable == 0);
}

static void testBiquadProcessMatchesResponse()
{
    // run a sine through the time-domain filter and compare with magnitudeDb
    const double sr = 48000.0, f = 2000.0;
    auto c = eq::Coeffs::make (eq::Bell, sr, f, 8.0, 1.5);
    eq::State s;
    double peak = 0.0;
    for (int i = 0; i < 48000; ++i)
    {
        const float x = (float) std::sin (6.283185307179586 * f * i / sr);
        const float y = s.process (x, c);
        if (i > 24000) peak = std::fmax (peak, std::abs ((double) y));
    }
    CHECK_NEAR (20.0 * std::log10 (peak), c.magnitudeDb (f, sr), 0.05);
}

int main()
{
    testGainComputer();
    testLevelToDb();
    testBallistics();
    testBiquadResponse();
    testBiquadStability();
    testBiquadProcessMatchesResponse();

    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
