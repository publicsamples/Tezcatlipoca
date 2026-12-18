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
    if (std::abs(stretchTempoSpeed(8000,8000,120,12,1)-2.0)>0.00001 ||
        std::abs(stretchTempoSpeed(8000,8000,120,9,1)-1.0)>0.00001 ||
        std::abs(stretchTempoSpeed(8000,8000,60,12,1)-1.0)>0.00001 ||
        std::abs(stretchTempoSpeed(8000,8000,120,12,0)-(2.0/512.0))>0.00001) {
        std::cerr << "tempo division or depth mapping failed\n"; return 1;
    }
    for(float depth : {0.0f,0.25f,0.5f,1.0f}) if(stretchTempoBeats(0,depth)!=512.0) { std::cerr<<"lowest division changed with depth\n"; return 1; }
    if(stretchTempoBeats(12,1)!=1.0 || stretchTempoBeats(12,0)!=512.0 || migrateStretchDivision(5)!=7 || migrateStretchDivision(10)!=12 || migrateStretchDivision(23)!=12) { std::cerr<<"stretch range or migration failed\n"; return 1; }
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
    // A frozen Signalsmith scrub must stay audible and respond to position.
    { StretchLane lane; lane.prepare(sampleRate); auto read=[](int,double p){return float((p<4000?0.2:0.8)*std::sin(2*3.141592653589793*200*p/sampleRate));}; double energy[3]={}; const double positions[3]={0.25,0.75,0.25}; for(int k=0;k<3;++k) for(int n=0;n<16000;++n) { const float y=lane.process(8000,false,0,1,read,-1,true,positions[k])[0]; if(n>=8000) energy[k]+=y*y; } if(!(energy[1]>energy[0]*5 && energy[1]>energy[2]*5 && energy[0]>1)) { std::cerr<<"frozen spectral scrub position failed\n"; return 1; } }
    // Scrub quality limits analysis refreshes without changing the selected
    // position for a stationary scrub.
    { int reads[3]={}; for(int quality=0;quality<3;++quality) { StretchLane lane; lane.prepare(sampleRate); for(int n=0;n<8192;++n) { const double position=0.2*std::sin(2*3.141592653589793*n/8000.0); auto y=lane.process(8000,false,0,1,[&](int,double p){++reads[quality]; return float(std::sin(2*3.141592653589793*200*p/8000));},-1,true,position,quality); if(!std::isfinite(y[0])) return 1; } } if(!(reads[0]>reads[1]*2 && reads[1]>reads[2]*2)) { std::cerr<<"scrub quality did not reduce analysis refreshes\n"; return 1; } }
    return 0;
}
