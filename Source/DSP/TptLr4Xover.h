#pragma once
#include <cmath>
#include <algorithm>

namespace sylredhel::origami
{

class TptLr4Xover
{
public:
    void prepare(double sampleRate)
    {
        fs = std::max(sampleRate, 8000.0);
        invFs = 1.0 / fs;
        reset();
    }

    void reset()
    {
        lastFc = -1.0;
        for (int ch = 0; ch < 2; ++ch)
        {
            lp1[ch].reset(); lp2[ch].reset();
            hp1[ch].reset(); hp2[ch].reset();
            apSat[ch].reset();
            apDry[ch].reset();
        }
    }

    inline void processStereoSample(double inL, double inR, double fcHz,
                                    double& lowL, double& lowR,
                                    double& highL, double& highR) noexcept
    {
        updateCoeffs(fcHz);
        lowL  = lp2[0].processLP(lp1[0].processLP(inL, a1, a2, a3), a1, a2, a3);
        lowR  = lp2[1].processLP(lp1[1].processLP(inR, a1, a2, a3), a1, a2, a3);
        highL = hp2[0].processHP(hp1[0].processHP(inL, kVal, a1, a2, a3), kVal, a1, a2, a3);
        highR = hp2[1].processHP(hp1[1].processHP(inR, kVal, a1, a2, a3), kVal, a1, a2, a3);
    }

    inline void processHighPassOnly(double inL, double inR, double fcHz,
                                    double& highL, double& highR) noexcept
    {
        updateCoeffs(fcHz);
        highL = hp2[0].processHP(hp1[0].processHP(inL, kVal, a1, a2, a3), kVal, a1, a2, a3);
        highR = hp2[1].processHP(hp1[1].processHP(inR, kVal, a1, a2, a3), kVal, a1, a2, a3);
    }

    // Exact 2nd-order LR4 phase-matching allpass: A(s) = H_LP_LR4(s) + H_HP_LR4(s)
    // Guarantees 0.000-deg phase lock between sat and LR4-highpassed detail (zero 180-deg dip at fc!)
    inline void processSatAllPass(double& l, double& r, double fcHz) noexcept
    {
        updateCoeffs(fcHz);
        l = apSat[0].processAP(l, kVal, a1, a2, a3);
        r = apSat[1].processAP(r, kVal, a1, a2, a3);
    }

    inline void processDryAllPass(double& l, double& r, double fcHz) noexcept
    {
        updateCoeffs(fcHz);
        l = apDry[0].processAP(l, kVal, a1, a2, a3);
        r = apDry[1].processAP(r, kVal, a1, a2, a3);
    }

private:
    static constexpr double kVal = 1.4142135623730951;

    inline void updateCoeffs(double fcHz) noexcept
    {
        const double fc = std::clamp(fcHz, 80.0, 0.42 * fs);
        if (std::abs(fc - lastFc) > 1e-4)
        {
            lastFc = fc;
            const double g = std::tan(3.14159265358979323846 * fc * invFs);
            a1 = 1.0 / (1.0 + g * (g + kVal));
            a2 = g * a1;
            a3 = g * a2;
        }
    }

    struct SvfCore
    {
        double ic1 = 0.0, ic2 = 0.0;
        void reset() noexcept { ic1 = 0.0; ic2 = 0.0; }

        inline double processLP(double x, double a1In, double a2In, double a3In) noexcept
        {
            const double v3 = x - ic2;
            const double v1 = a1In * ic1 + a2In * v3;
            const double v2 = ic2 + a2In * ic1 + a3In * v3;
            ic1 = 2.0 * v1 - ic1;
            ic2 = 2.0 * v2 - ic2;
            return v2;
        }

        inline double processHP(double x, double kIn, double a1In, double a2In, double a3In) noexcept
        {
            const double v3 = x - ic2;
            const double v1 = a1In * ic1 + a2In * v3;
            const double v2 = ic2 + a2In * ic1 + a3In * v3;
            ic1 = 2.0 * v1 - ic1;
            ic2 = 2.0 * v2 - ic2;
            return x - kIn * v1 - v2;
        }

        inline double processAP(double x, double kIn, double a1In, double a2In, double a3In) noexcept
        {
            const double v3 = x - ic2;
            const double v1 = a1In * ic1 + a2In * v3;
            const double v2 = ic2 + a2In * ic1 + a3In * v3;
            ic1 = 2.0 * v1 - ic1;
            ic2 = 2.0 * v2 - ic2;
            return x - 2.0 * kIn * v1;
        }
    };

    double fs = 48000.0;
    double invFs = 1.0 / 48000.0;
    double lastFc = -1.0;
    double a1 = 1.0, a2 = 0.0, a3 = 0.0;
    SvfCore lp1[2], lp2[2], hp1[2], hp2[2], apSat[2], apDry[2];
};

} // namespace sylredhel::origami
