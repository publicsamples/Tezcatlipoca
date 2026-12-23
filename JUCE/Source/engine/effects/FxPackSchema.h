#pragma once
#include <array>
#include <span>
#include <juce_core/juce_core.h>

// The selectable scalar parameters for each effect. The first entry is the
// existing per-lane parameter; subsequent entries are the global controls.
namespace tez::fxpack {
enum class Role { primary, q, extra, tone, spread, mix };
struct Option { const char* label; const char* suffix; Role role; float minimum, maximum, step, skew, initial; };
inline constexpr Option filter[]={{"Cutoff","",Role::primary,20,20000,0.01f,0.25f,1000},{"Q","Q",Role::q,0.1f,5,0.001f,0.5f,0.707f},{"Mix","Mix",Role::mix,0,1,0,1,1}};
inline constexpr Option delay[]={{"Time","",Role::primary,0,20,1,1,13},{"Feedback","DelayFeedback",Role::q,0,0.92f,0,1,0.35f},{"Tone","DelayTone",Role::tone,-1,1,0,1,0},{"Spread","DelaySpread",Role::spread,0,1,0,1,0},{"Mix","Mix",Role::mix,0,1,0,1,1}};
inline constexpr Option drive[]={{"Drive","",Role::primary,0,1,0,1,0},{"Tone","DriveTone",Role::q,-1,1,0,1,0},{"Output","DriveOutput",Role::tone,0,2,0,1,1},{"Mix","Mix",Role::mix,0,1,0,1,1}};
inline constexpr Option crush[]={{"Bits","",Role::primary,1,16,1,1,16},{"Rate","CrushRate",Role::q,1,64,1,1,1},{"Tone","CrushTone",Role::tone,-1,1,0,1,0},{"Drive","CrushDrive",Role::spread,0,1,0,1,0},{"Mix","Mix",Role::mix,0,1,0,1,1}};
inline constexpr Option reverb[]={{"Size","",Role::primary,0,1,0,1,0.5f},{"Decay","ReverbDecay",Role::q,0,1,0,1,0.5f},{"Damping","ReverbDamping",Role::extra,0,1,0,1,0.5f},{"Pre Delay","ReverbPreDelay",Role::tone,0,250,0.1f,1,0},{"Mix","Mix",Role::mix,0,1,0,1,1}};
inline constexpr Option bbd[]={{"Time","",Role::primary,0,20,1,1,13},{"Feedback","BbdFeedback",Role::q,0,0.85f,0,1,0.35f},{"Tone","BbdTone",Role::tone,-1,1,0,1,0},{"Mix","Mix",Role::mix,0,1,0,1,1}};
inline constexpr Option reverse[]={{"Time","",Role::primary,0,20,1,1,13},{"Feedback","ReverseFeedback",Role::q,0,0.85f,0,1,0.35f},{"Offset","ReverseOffset",Role::tone,-1,1,0,1,0},{"Xfade","ReverseCrossfade",Role::spread,0,1,0,1,0.8f},{"Mix","Mix",Role::mix,0,1,0,1,1}};
inline int group(int type) noexcept { return type>=1 && type<=3?0:type==4?1:type==5?2:type==6?3:type==7?4:type==11?5:type==12?6:-1; }
inline std::span<const Option> options(int type) noexcept { switch(group(type)) { case 0:return filter; case 1:return delay; case 2:return drive; case 3:return crush; case 4:return reverb; case 5:return bbd; case 6:return reverse; default:return {}; } }
inline const char* groupName(int type) noexcept { switch(group(type)) { case 0:return "Filter"; case 1:return "Delay"; case 2:return "Drive"; case 3:return "Crush"; case 4:return "Reverb"; case 5:return "Bbd"; case 6:return "Reverse"; default:return ""; } }
inline bool timed(int type) noexcept { return type==4 || type==11 || type==12; }
inline juce::String prefix(int slot,int type) { return "fx"+juce::String(slot)+groupName(type); }
inline juce::String laneId(int slot,int type,int choice,int lane) { const auto opts=options(type); return choice>0 && (size_t)choice<opts.size()?prefix(slot,type)+opts[(size_t)choice].suffix+"Per"+juce::String(lane):juce::String(); }
inline juce::String globalId(int slot,int type,bool sync) { return prefix(slot,type)+(timed(type)?(sync?"GlobalRate":"GlobalMs"):"Global"); }
}
