#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/Crossfade.h"
#include <cassert>
#include <cmath>
int main() {
    auto near=[](float a,float b){return std::abs(a-b)<0.0001f;};
    for(int i=0;i<8;++i) { const float start=7.0f*(float)i/8.0f, centre=7.0f*((float)i+0.5f)/8.0f; assert(selectedLane(centre)==i); if(i>0) assert(selectedLane(start-0.0001f)==i-1); assert(selectedLane(start+0.0001f)==i); auto sw=playbackWeights(centre,3); for(int j=0;j<8;++j) assert(near(sw[(size_t)j],i==j?1.0f:0.0f)); for(int mode=0;mode<3;++mode) assert(near(playbackWeights(centre,mode)[(size_t)i],1.0f)); }
    const float p=7.0f*(3.0f/8.0f); auto rms=playbackWeights(p,0); assert(near(rms[2],std::sqrt(0.5f)) && near(rms[3],std::sqrt(0.5f))); auto cosine=playbackWeights(p,1); assert(near(cosine[2],0.5f) && near(cosine[3],0.5f)); auto linear=playbackWeights(p,2); assert(near(linear[2],0.5f) && near(linear[3],0.5f)); auto stack=playbackWeights(7.0f*3.5f/8.0f,4); for(int i=0;i<8;++i) assert(near(stack[(size_t)i],i<=3?1.0f:0.0f)); assert(selectedLane(7)==7); assert(near(playbackWeights(7,2)[7],1));
}
