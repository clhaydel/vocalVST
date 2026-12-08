// Shared waveshaper for the clipping modules (Overload, Starved Fuzz).
#pragma once
#include "../Common.h"

namespace hv
{
/** Clipper with positive ceiling `a` and negative ceiling `b` (both > 0), blended soft (tanh) -> hard. */
struct Clipper
{
    double a = 1.0, b = 1.0, h = 1.0;

    static double logCosh (double u) noexcept
    {
        const double v = std::abs (u);
        return v + std::log1p (std::exp (-2.0 * v)) - 0.69314718055994530942;
    }
    double f (double x) const noexcept
    {
        const double c = x >= 0.0 ? a : b;
        const double soft = c * std::tanh (x / c);
        const double hard = std::clamp (x, -b, a);
        return soft + h * (hard - soft);
    }
    /** Antiderivative of f, continuous at 0 and at both ceilings. */
    double F (double x) const noexcept
    {
        const double c = x >= 0.0 ? a : b;
        const double soft = c * c * logCosh (x / c);
        const double hard = x > a ? a * x - 0.5 * a * a : x < -b ? -b * x - 0.5 * b * b : 0.5 * x * x;
        return soft + h * (hard - soft);
    }
    /** First-order ADAA step from the previous input x1 to x. */
    double step (double x, double x1) const noexcept
    {
        const double d = x - x1;
        return std::abs (d) > 1.0e-6 ? (F (x) - F (x1)) / d : f (0.5 * (x + x1));
    }
};
} // namespace hv
