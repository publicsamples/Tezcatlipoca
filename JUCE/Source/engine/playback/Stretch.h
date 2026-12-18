#pragma once
#include "../../../third_party/signalsmith/signalsmith-stretch.h"
#include <array>
#include <cmath>
#include <vector>
#include <limits>

// One streaming stretcher per lane. All storage is allocated during prepare.
class StretchLane {
    static constexpr int chunk = 128, maxInput = 8192;
    signalsmith::stretch::SignalsmithStretch<float> stretch{12345};
    std::array<std::array<float, maxInput>, 2> input{};
    std::array<std::array<float, chunk>, 2> output{};
    std::array<std::vector<float>,2> seekInput;
    double lastOffset=std::numeric_limits<double>::quiet_NaN();
    int remaining = 0, index = 0, lastLength = 0, seekCountdown = 0;
    double read = 0, fractional = 0;
    bool lastReverse = false, valid = false;
public:
    void prepare(double sampleRate) { stretch.presetCheaper(2, static_cast<float>(sampleRate)); for(auto& channel:seekInput) channel.resize((size_t)stretch.seekLength()); invalidate(); }
    void invalidate() noexcept { valid = false; remaining = 0; seekCountdown=0; lastOffset=std::numeric_limits<double>::quiet_NaN(); }
    bool needsStart(int length, bool reverse) const noexcept { return !valid || length != lastLength || reverse != lastReverse; }
    template<class Reader>
    std::array<float, 2> process(int length, bool reverse, double speed, float pitchRatio, Reader&& sample, double phase = -1.0, bool scrub=false, double offset=0.0, int scrubQuality=0) {
        if (!valid || length != lastLength || reverse != lastReverse) {
            stretch.reset(); read = reverse ? length - 1.0 : 0.0; fractional = 0;
            if (phase >= 0.0) {
                // The library delays output: start reading ahead so the signal
                // converges on the transport position after its initial latency.
                const double offset = stretch.inputLatency() + speed*stretch.outputLatency();
                read = std::fmod((reverse ? (1.0-phase)*length-offset : phase*length+offset), static_cast<double>(length));
                if (read < 0) read += length;
            }
            remaining = 0; lastLength = length; lastReverse = reverse; valid = true; lastOffset=std::numeric_limits<double>::quiet_NaN();
        }
        if (remaining == 0) {
            const int outputCount = std::max(1, static_cast<int>(std::min(static_cast<double>(chunk), (maxInput-1)/std::max(speed, 0.000000001))));
            if(scrub && (!std::isfinite(lastOffset) || (seekCountdown<=0 && std::abs(offset-lastOffset)*length >= 4.0))) {
                const int count=(int)seekInput[0].size();
                const double direction=reverse?-1.0:1.0;
                for(int n=0;n<count;++n) {
                    double source=std::fmod(read+offset*length+direction*(n-count),(double)length);
                    if(source<0) source+=length;
                    for(int c=0;c<2;++c) seekInput[(size_t)c][(size_t)n]=sample(c,source);
                }
                std::array<float*,2> history{seekInput[0].data(),seekInput[1].data()};
                stretch.seek(history,count,std::max(speed,0.001));
                lastOffset=offset; seekCountdown=chunk*(1 << (std::clamp(scrubQuality,0,2)*2));
            }
            seekCountdown=std::max(0,seekCountdown-outputCount);
            const double exact = outputCount * speed + fractional;
            const int count = std::max(0, std::min(maxInput, static_cast<int>(exact)));
            fractional = exact - count;
            for (int n = 0; n < count; ++n) {
                for (int c = 0; c < 2; ++c) input[(size_t)c][(size_t)n] = sample(c, scrub?std::fmod(read+offset*length+length,(double)length):read);
                read += reverse ? -1.0 : 1.0;
                if (read >= length) read -= length;
                if (read < 0) read += length;
            }
            stretch.setTransposeFactor(pitchRatio);
            std::array<float*, 2> in{input[0].data(), input[1].data()}, out{output[0].data(), output[1].data()};
            stretch.process(in, count, out, outputCount);
            index = 0; remaining = outputCount;
        }
        --remaining;
        const int at = index++;
        return {output[0][(size_t)at], output[1][(size_t)at]};
    }
};
