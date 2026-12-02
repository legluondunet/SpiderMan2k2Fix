#pragma once
#include <cstdint>

namespace movie_scene {
inline constexpr std::uint32_t invalid_call=0x8876086cu;
enum class Ownership { unavailable, owned, existing_candidate };
// A successful BeginScene is ours to balance. An INVALIDCALL with a healthy
// device may indicate a scene already opened by the engine. A successful
// draw is still required; never close a scene we did not open.
inline constexpr Ownership classify(std::uint32_t begin,std::uint32_t cooperative) {
    if((begin&0x80000000u)==0)return Ownership::owned;
    if(begin==invalid_call&&cooperative==0)return Ownership::existing_candidate;
    return Ownership::unavailable;
}
}
