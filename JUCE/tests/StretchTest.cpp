#include "../Source/engine/playback/Stretch.h"
#include "../Source/engine/playback/StretchTempo.h"
#include <cmath>
#include <iostream>

// Pitch must not follow speed, and speed must change the source traversal rate.
int main() {
    constexpr int sampleRate=8000, duration=4*sampleRate, loop=sampleRate;
    for (float speed : {0.5f,1.0f,2.0f}) for (float pitch : {1.0f,2.0f}) {
        StretchLane lane; lane.prepare(sampleRate);
        int crossings=0, sourceWraps=0; double previous=-1; float last=0; double energy=0;
        for(int i=0;i<duration;++i) {
            const auto signal=lane.process(loop,false,speed,pitch,[&](int channel,double position) {
                if(channel==0) { if(previous>=0 && position<previous) ++sourceWraps; previous=position; }
                return static_cast<float>(0.4*std::sin(2.0*3.141592653589793*200.0*position/sampleRate));
            })[0];
            if(!std::isfinite(signal)) { std::cerr << "non-finite stretch output\n"; return 1; }
            if(i>=sampleRate) { if(last<=0 && signal>0) ++crossings; energy+=signal*signal; }
            last=signal;
        }
        const int expected=static_cast<int>(600*pitch);
        if(std::abs(crossings-expected)>30 || energy<100.0 || std::abs(sourceWraps-static_cast<int>(4*speed))>1) {
            std::cerr << "stretch failed: speed=" << speed << " pitch=" << pitch << " crossings=" << crossings << " wraps=" << sourceWraps << '\n'; return 1;
        }
    }
    // A one-second loop at 120 BPM fits a quarter note at 2x and a half note at 1x.
    if (std::abs(stretchTempoSpeed(8000,8000,120,10,1)-2.0)>0.00001 ||
        std::abs(stretchTempoSpeed(8000,8000,120,7,1)-1.0)>0.00001 ||
        std::abs(stretchTempoSpeed(8000,8000,60,10,1)-1.0)>0.00001 ||
        std::abs(stretchTempoSpeed(8000,8000,120,10,0)-0.5)>0.00001) {
        std::cerr << "tempo division or depth mapping failed\n"; return 1;
    }
    // Ratios beyond the old 0.25–4x limit must still traverse at the requested rate.
    for(double speed:{0.05,8.0,20.0}) {
        StretchLane lane; lane.prepare(sampleRate); int consumed=0;
        for(int i=0;i<sampleRate;++i) lane.process(loop,false,speed,1,[&](int channel,double pos){ if(channel==0) ++consumed; return float(std::sin(2*3.141592653589793*200*pos/sampleRate)); });
        if(std::abs(consumed-speed*sampleRate)>std::max(2.0,std::ceil(speed*128))) { std::cerr << "extreme speed traversal failed\n"; return 1; }
    }
    // After settling, a locked start at quarter-cycle must track the corresponding
    // position in the source loop, including the stretcher's analysis latency.
    { StretchLane lane; lane.prepare(sampleRate); double inPhase=0, quadrature=0;
      for(int i=0;i<3*sampleRate;++i) {
        const auto y=lane.process(loop,false,1.0,1.0f,[](int,double position) {
          return float((0.55+0.4*std::sin(2*3.141592653589793*position/sampleRate))*std::sin(2*3.141592653589793*200*position/sampleRate));
        },0.25)[0];
        if(i>=sampleRate) { const double angle=2*3.141592653589793*i/sampleRate; inPhase+=y*y*std::cos(angle); quadrature+=y*y*std::sin(angle); }
      }
      if(inPhase<100 || std::abs(quadrature)>inPhase*0.25) { std::cerr << "transport phase alignment failed\n"; return 1; }
    }
    return 0;
}
