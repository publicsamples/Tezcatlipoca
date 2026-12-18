#include "../Source/engine/playback/Granular.h"
#include "../Source/engine/playback/GrainTraversal.h"
#include "../Source/engine/playback/Pitch.h"
#include <cmath>
#include <iostream>
int main()
{
    // At zero density a single centred grain moves in the selected direction.
    double fp=0,rp=0,hi=0,lo=0; auto fRead=[&](int,double p){fp=p;return 0.5f;}; auto rRead=[&](int,double p){rp=p;return 0.5f;}; auto hiRead=[&](int,double p){hi=p;return 0.5f;}; auto loRead=[&](int,double p){lo=p;return 0.5f;};
    GranularLane forward,reverse,pitched,normal;
    for(int i=0;i<20;++i) { forward.process(1000,100,0.5f,1,false,0,8,0,fRead); reverse.process(1000,100,0.5f,1,true,0,8,0,rRead); pitched.process(1000,100,0.5f,2,false,0,8,0,hiRead); normal.process(1000,100,0.5f,1,false,0,8,0,loRead); }
    if(!(fp>400 && fp<500 && rp>500 && rp<600 && hi>350 && lo>400)) { std::cerr<<"centred grain direction/pitch placement failed\n"; return 1; }
    const auto f0=fp, r0=rp, h0=hi, l0=lo; forward.process(1000,100,0.5f,1,false,0,8,0,fRead); reverse.process(1000,100,0.5f,1,true,0,8,0,rRead); pitched.process(1000,100,0.5f,2,false,0,8,0,hiRead); normal.process(1000,100,0.5f,1,false,0,8,0,loRead);
    if(!(fp-f0>0.9 && rp-r0< -0.9 && hi-h0>1.9 && lo-l0>0.9)) { std::cerr<<"grain direction or pitch rate failed\n"; return 1; }
    GranularLane hann,triangle; auto constant=[](int,double){return 0.5f;}; std::array<float,2> f{},r{};
    for(int i=0;i<13;++i) { f=hann.process(100,100,0.5f,1,false,0,8,0,constant); r=triangle.process(100,100,0.5f,1,false,0,8,1,constant); }
    if(!(r[0]>f[0]+0.01f)) { std::cerr<<"window selection did not change grain envelope\n"; return 1; }
    for(int cap : {4,8,16,32}) { GranularLane dense; int reads=0,maximum=0; auto count=[&](int,double){++reads; return 0.25f;}; for(int i=0;i<3000;++i) { reads=0; auto v=dense.process(1000,1024,0.5f,1,false,1,cap,0,count); maximum=std::max(maximum,reads/2); if(!std::isfinite(v[0]) || std::abs(v[0])>0.501f) return 1; } if(maximum!=cap) { std::cerr<<"normalised density did not reach cap "<<cap<<"\n"; return 1; } }
    // All windows start and end at zero, and their shapes remain finite.
    for(int window=0;window<5;++window) { GranularLane voice; float first=0,last=0,peak=0; for(int i=0;i<128;++i) { const auto out=voice.process(1000,128,0.5f,1,false,0,4,window,constant); if(i==0) first=out[0]; if(i==127) last=out[0]; peak=std::max(peak,std::abs(out[0])); if(!std::isfinite(out[0])) return 1; } if(std::abs(first)>1e-5f || std::abs(last)>1e-5f || peak<0.45f) { std::cerr<<"grain window endpoints or peak failed "<<window<<"\n"; return 1; } }
    // At maximum overlap coherent input remains bounded; uncorrelated material
    // retains more energy than the original weighted-average normalisation.
    { std::array<float,4096> noise{}; std::uint32_t seed=123; for(auto& sample:noise) { seed=seed*1664525u+1013904223u; sample=(float)((seed>>8)/8388608.0-1.0)*0.2f; } auto reader=[&](int,double position) { return noise[(size_t)((int)position%4096)]; }; for(int cap:{4,8,16,32}) for(int window=0;window<5;++window) for(float density:{0.0f,0.5f,1.0f}) { GranularLane lane; double energy=0; int count=0; for(int i=0;i<12000;++i) { const auto out=lane.process(4096,512,0.5f,1,false,density,cap,window,reader); if(!std::isfinite(out[0])) return 1; if(i>1024) {energy+=(double)out[0]*out[0]; ++count;} } const double rms=std::sqrt(energy/count); if(rms<0.025 || rms>0.4) { std::cerr<<"granular density level out of range "<<cap<<" window "<<window<<" density "<<density<<" rms "<<rms<<"\n"; return 1; } } }
    // Wrapped position 0 and 1 meet at the seam, without clamping all
    // grains to an endpoint. Same seed makes their output comparable.
    GranularLane start,end; bool below=false,above=false; auto inspect=[&](int c,double p){ if(c==0){below|=p<100;above|=p>900;} return (float)(p/1000.0); }; auto ramp=[](int,double p){return (float)(p/1000.0);};
    for(int i=0;i<2000;++i) { auto x=start.process(1000,320,0,1,false,1,8,0,inspect); auto y=end.process(1000,320,1,1,false,1,8,0,ramp); if(std::abs(x[0]-y[0])>0.00001f) { std::cerr<<"wrapped position endpoints do not meet\n"; return 1; } } if(!below || !above) { std::cerr<<"grains did not wrap across boundary\n"; return 1; }
    GranularLane audible,muted; int silentReads=0; auto silentReader=[&](int,double){++silentReads;return 0.5f;}; for(int i=0;i<500;++i) { audible.process(1000,100,0.5f,1,false,0,8,0,constant); muted.process(1000,100,0.5f,1,false,0,8,0,silentReader,false); } auto a=audible.process(1000,100,0.5f,1,false,0,8,0,constant); auto b=muted.process(1000,100,0.5f,1,false,0,8,0,silentReader); if(silentReads!=2 || std::abs(a[0]-b[0])>0.00001f) return 1;
    if(std::abs(quantisePitch(1.6f,0)-1.6f)>0.0001f || quantisePitch(1.6f,1)!=2 || quantisePitch(3.8f,2)!=4 || quantisePitch(-1.0f,2)!=-1 || quantisePitch(2.8f,3)!=3 || quantisePitch(3.6f,4)!=4 || quantisePitch(3.2f,5)!=3) { std::cerr<<"pitch quantisation incorrect\n"; return 1; }
    // Per-grain detune stays within half a semitone, and pan produces
    // different channel gains without changing the underlying source.
    GranularLane spread; spread.setSeed(123); double last=0,current=0; auto source=[&](int c,double p){if(c==0){last=current;current=p;} return 0.5f;}; std::array<float,2> stereo{}; for(int i=0;i<20;++i) stereo=spread.process(1000,100,0.5f,1,false,0,8,0,source,true,1.0f,1.0f); const double increment=current-last; const double semitones=12.0*std::log2(increment); if(!std::isfinite(semitones) || std::abs(semitones)>0.5001 || std::abs(semitones)<0.001 || std::abs(stereo[0]-stereo[1])<0.001f) { std::cerr<<"grain spread range or stereo pan incorrect\n"; return 1; }
    // Spread changes must affect a long grain already playing, and a stereo
    // input on one side must be movable into the opposite output channel.
    GranularLane live; live.setSeed(123); double previous=0,currentPosition=0; auto rightOnly=[&](int channel,double pos) { if(channel==0) { previous=currentPosition; currentPosition=pos; return 0.0f; } return 0.5f; }; std::array<float,2> before{},after{}; for(int i=0;i<100;++i) before=live.process(4000,1000,0.5f,1,false,0,8,0,rightOnly,true,0,0,10); for(int i=0;i<30;++i) after=live.process(4000,1000,0.5f,1,false,0,8,0,rightOnly,true,1,1,10); const double semis=12.0*std::log2(currentPosition-previous); if(std::abs(before[0])>0.00001f || std::abs(after[0])<0.001f || std::abs(semis)<0.001 || std::abs(semis)>0.501) { std::cerr<<"live grain spread failed to pan or detune an active grain\n"; return 1; }
    // Traversal rate is independent of the grain pitch, wraps, and can lock to transport.
    { GrainTraversal traversal; double first=traversal.next(1000,2.0,false,0.5f); double last=0; for(int i=0;i<124;++i) last=traversal.next(1000,2.0,false,0.5f); if(std::abs(first)>0.00001 || std::abs(last-0.248)>0.00001) { std::cerr<<"grain traversal speed failed\n"; return 1; } traversal.resync(); const double locked=traversal.next(1000,1,false,0.5f,0.75); if(std::abs(locked-0.75)>0.00001) { std::cerr<<"grain traversal transport lock failed\n"; return 1; } traversal.resync(); const double reverse=traversal.next(1000,1,true,0.5f,0.25); if(std::abs(reverse-0.75)>0.00001) { std::cerr<<"grain traversal reverse lock failed\n"; return 1; } }
    // Freeze holds traversal, but offset remains active. A pending transport
    // resync is applied only on unfreeze.
    { GrainTraversal t; t.next(1000,1,false,0.5f); const double held=t.next(1000,1,false,0.5f,-1,true); for(int n=0;n<1000;++n) if(std::abs(t.next(1000,1,false,0.5f,-1,true)-held)>1e-10) { std::cerr<<"frozen traversal moved\n"; return 1; } const double shifted=t.next(1000,1,false,0.7f,-1,true); if(std::abs(shifted-held-0.2)>0.00001) { std::cerr<<"frozen position offset failed\n"; return 1; } t.resync(); if(std::abs(t.next(1000,1,false,0.5f,0.75,true)-held)>1e-10 || std::abs(t.next(1000,1,false,0.5f,0.75,false)-0.75)>1e-10) { std::cerr<<"frozen transport alignment failed\n"; return 1; } }
    return 0;
}
