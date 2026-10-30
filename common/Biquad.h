// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include <cmath>

// RBJ cookbook biquads, shared by the audio thread and the response display.
namespace eq
{
    enum BandType { Bell = 0, LowShelf, HighShelf, HighPass, LowPass, Notch, numTypes };

    inline const char* typeName (int t)
    {
        static const char* names[] = { "BELL", "LO SHELF", "HI SHELF", "HI PASS", "LO PASS", "NOTCH" };
        return names[t];
    }

    // gain is meaningless for these types
    inline bool usesGain (int t) { return t == Bell || t == LowShelf || t == HighShelf; }

    struct Coeffs
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;   // a0 normalised to 1

        static Coeffs make (int type, double sr, double freq, double gainDb, double q)
        {
            const double pi = 3.14159265358979323846;
            freq = std::fmin (std::fmax (freq, 10.0), sr * 0.45);
            q = std::fmax (q, 0.05);

            const double A = std::pow (10.0, gainDb / 40.0);
            const double w0 = 2.0 * pi * freq / sr;
            const double cw = std::cos (w0), sw = std::sin (w0);
            const double alpha = sw / (2.0 * q);
            const double sq = 2.0 * std::sqrt (A) * alpha;

            double b0, b1, b2, a0, a1, a2;
            switch (type)
            {
                case LowShelf:
                    b0 =        A * ((A + 1) - (A - 1) * cw + sq);
                    b1 =  2.0 * A * ((A - 1) - (A + 1) * cw);
                    b2 =        A * ((A + 1) - (A - 1) * cw - sq);
                    a0 =             (A + 1) + (A - 1) * cw + sq;
                    a1 = -2.0 *     ((A - 1) + (A + 1) * cw);
                    a2 =             (A + 1) + (A - 1) * cw - sq;
                    break;
                case HighShelf:
                    b0 =        A * ((A + 1) + (A - 1) * cw + sq);
                    b1 = -2.0 * A * ((A - 1) + (A + 1) * cw);
                    b2 =        A * ((A + 1) + (A - 1) * cw - sq);
                    a0 =             (A + 1) - (A - 1) * cw + sq;
                    a1 =  2.0 *     ((A - 1) - (A + 1) * cw);
                    a2 =             (A + 1) - (A - 1) * cw - sq;
                    break;
                case HighPass:
                    b0 = (1 + cw) * 0.5; b1 = -(1 + cw); b2 = b0;
                    a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha;
                    break;
                case LowPass:
                    b0 = (1 - cw) * 0.5; b1 = 1 - cw; b2 = b0;
                    a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha;
                    break;
                case Notch:
                    b0 = 1; b1 = -2 * cw; b2 = 1;
                    a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha;
                    break;
                case Bell:
                default:
                    b0 = 1 + alpha * A; b1 = -2 * cw; b2 = 1 - alpha * A;
                    a0 = 1 + alpha / A; a1 = -2 * cw; a2 = 1 - alpha / A;
                    break;
            }
            return { b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0 };
        }

        // constant 0 dB peak gain band-pass (RBJ), e.g. for sidechain detectors
        static Coeffs makeBandPass (double sr, double freq, double q)
        {
            const double pi = 3.14159265358979323846;
            freq = std::fmin (std::fmax (freq, 10.0), sr * 0.45);
            const double w0 = 2.0 * pi * freq / sr;
            const double alpha = std::sin (w0) / (2.0 * std::fmax (q, 0.05));
            const double a0 = 1.0 + alpha;
            return { alpha / a0, 0.0, -alpha / a0, -2.0 * std::cos (w0) / a0, (1.0 - alpha) / a0 };
        }

        double magnitudeDb (double freq, double sr) const
        {
            const double w = 6.28318530717958647692 * freq / sr;
            const double c1 = std::cos (w), c2 = std::cos (2.0 * w);
            const double num = b0 * b0 + b1 * b1 + b2 * b2 + 2.0 * (b0 * b1 + b1 * b2) * c1 + 2.0 * b0 * b2 * c2;
            const double den = 1.0 + a1 * a1 + a2 * a2 + 2.0 * (a1 + a1 * a2) * c1 + 2.0 * a2 * c2;
            return 10.0 * std::log10 (std::fmax (num, 1.0e-20) / std::fmax (den, 1.0e-20));
        }
    };

    // transposed direct form II
    struct State
    {
        float z1 = 0.0f, z2 = 0.0f;

        float process (float x, const Coeffs& c)
        {
            const float y = (float) c.b0 * x + z1;
            z1 = (float) c.b1 * x - (float) c.a1 * y + z2;
            z2 = (float) c.b2 * x - (float) c.a2 * y;
            return y;
        }
    };
}
