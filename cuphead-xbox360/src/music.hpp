#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace cup {
struct Pcm {
 std::vector<float> samples; // Interleaved stereo, 48 kHz.
 bool load(const std::string& path);
};
struct Music {
 Pcm menu,intro; uint64_t cursor=0; float gain=0; int effectLeft=0;
 void render(float* planar,int count,int volume,int sfxVolume,bool story,bool click);
};
}
