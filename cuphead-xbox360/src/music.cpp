#include "music.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
namespace cup {
static uint16_t u16(const unsigned char* p){return uint16_t(p[0])|uint16_t(p[1])<<8;}
static uint32_t u32(const unsigned char* p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
bool Pcm::load(const std::string& path){
 samples.clear();std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)return false;
 auto size=f.tellg();if(size<44||size>24*1024*1024)return false;f.seekg(0);std::vector<unsigned char> bytes(static_cast<size_t>(size));if(!f.read(reinterpret_cast<char*>(bytes.data()),size))return false;
 if(std::string(reinterpret_cast<char*>(bytes.data()),4)!="RIFF"||std::string(reinterpret_cast<char*>(bytes.data()+8),4)!="WAVE")return false;
 int channels=0;size_t offset=0,length=0;
 for(size_t i=12;i+8<=bytes.size();){uint32_t n=u32(bytes.data()+i+4);size_t start=i+8;if(n>bytes.size()-start)return false;
  std::string tag(reinterpret_cast<char*>(bytes.data()+i),4);
  if(tag=="fmt "){if(n<16||u16(bytes.data()+start)!=1||u32(bytes.data()+start+4)!=48000||u16(bytes.data()+start+14)!=16)return false;channels=u16(bytes.data()+start+2);if(channels!=1&&channels!=2)return false;}
  if(tag=="data"){offset=start;length=n;}
  i=start+n+(n&1);
 }
 if(!channels||!offset||length<static_cast<size_t>(channels*2)||length%static_cast<size_t>(channels*2))return false;
 for(size_t i=offset;i<offset+length;i+=channels*2){float a=static_cast<int16_t>(u16(bytes.data()+i))/32768.f;float b=channels==2?static_cast<int16_t>(u16(bytes.data()+i+2))/32768.f:a;samples.push_back(a);samples.push_back(b);}return true;
}
static float tone(float hz,float time){return std::sin(6.2831853f*hz*time);}
static float freq(int midi){return 440.f*std::pow(2.f,(midi-69)/12.f);}
void Music::render(float* out,int count,int volume,int sfxVolume,bool story,bool click){
 if(click)effectLeft=2400;
 const int roots[]={48,57,50,55,48,53,50,55};const int melody[]={0,4,7,9,7,4,2,4,7,12,9,7,4,2,0,2};
 const Pcm& wav=story&&!intro.samples.empty()?intro:menu;
 for(int i=0;i<count;i++,cursor++){
  float t=static_cast<float>(cursor%768000)/48000.f;float noteTime=std::fmod(t,.25f);int step=static_cast<int>(t*4);int root=roots[(step/8)%8];
  float v=0,l=0,r=0;
  if(!wav.samples.empty()){size_t p=static_cast<size_t>(cursor%(wav.samples.size()/2))*2;l=wav.samples[p];r=wav.samples[p+1];}
  else {
   float piano=tone(freq(root+12+melody[step%16]),noteTime)*std::exp(-noteTime*14)*.17f;
   float bassTime=std::fmod(t,.5f);float bass=tone(freq(root-12+(step/2%2?7:0)),bassTime)*std::exp(-bassTime*7)*.13f;
   float chord=0;for(int interval:{0,4,7,9})chord+=tone(freq(root+12+interval),t)*.012f;
   v=(story?.45f:1.f)*(piano+bass+chord);l=r=v;
  }
  gain+=(volume/100.f-gain)*.0008f;
  float fx=0;if(effectLeft>0){fx=tone(840.f,static_cast<float>(effectLeft)/48000.f)*effectLeft/2400.f*.08f*sfxVolume/100.f;effectLeft--;}
  for(int ch=0;ch<6;ch++)out[ch*count+i]=ch<2?std::max(-.95f,std::min(.95f,(ch==0?l:r)*gain+fx)):0;
 }
}
}
