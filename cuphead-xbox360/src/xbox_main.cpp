#include "frontend.hpp"
#include "music.hpp"
#include "cuphead_menu_shaders.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include "xsdk/audio.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/shader.h"
#include "xsdk/text.h"
#include "xsdk/thread.h"

namespace {
cup::Music music;
uint32_t volume=70,sfx=75,story=0,serial=0;
uint32_t feed(void*){
 uint32_t previous=0;
 for(;;){float* frame=nullptr;auto status=xsdk_audio_next_frame(100,&frame);if(status==STATUS_IO_TIMEOUT)continue;if(!NT_SUCCESS(status))return 0;
  uint32_t sound=__atomic_load_n(&serial,__ATOMIC_RELAXED);
  music.render(frame,XSDK_AUDIO_FRAME_SAMPLES,static_cast<int>(__atomic_load_n(&volume,__ATOMIC_RELAXED)),static_cast<int>(__atomic_load_n(&sfx,__ATOMIC_RELAXED)),__atomic_load_n(&story,__ATOMIC_RELAXED)!=0,sound!=previous);previous=sound;xsdk_audio_queue_frame();
 }
}
struct Vertex { float x,y,r,g,b; };
void vertex(std::vector<Vertex>& v,float x,float y,uint32_t c){v.push_back({x/640.f-1.f,1.f-y/360.f,((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f});}
void shapes(std::vector<Vertex>& v,const cup::Canvas& c){
 v.clear();for(const auto& s:c.shapes){if(s.ellipse){for(int i=0;i<24;i++){float a=i*6.2831853f/24,b=(i+1)*6.2831853f/24;vertex(v,s.x+s.w/2,s.y+s.h/2,s.color);vertex(v,s.x+s.w/2+std::cos(a)*s.w/2,s.y+s.h/2+std::sin(a)*s.h/2,s.color);vertex(v,s.x+s.w/2+std::cos(b)*s.w/2,s.y+s.h/2+std::sin(b)*s.h/2,s.color);}}
 else{vertex(v,s.x,s.y,s.color);vertex(v,s.x+s.w,s.y,s.color);vertex(v,s.x,s.y+s.h,s.color);vertex(v,s.x,s.y+s.h,s.color);vertex(v,s.x+s.w,s.y,s.color);vertex(v,s.x+s.w,s.y+s.h,s.color);}}
}
double seconds(){timespec t{};clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec/1e9;}
}
int main(){
 xsdk_log_write("Cuphead menu prototype 0.1 - no combat implemented");
 if(!NT_SUCCESS(xsdk_gpu_open()))return 1;
 uint32_t width=0,height=0;if(!NT_SUCCESS(xsdk_present_open(XSDK_DISPLAY_720P,2,1,&width,&height)))return 2;
 XsdkShader vs{},ps{};const XsdkVertexElement layout[]={{XSDK_USAGE_POSITION,0,XSDK_VERTEX_FLOAT2,0,0,{0,1,2,3},false},{XSDK_USAGE_COLOR,0,XSDK_VERTEX_FLOAT3,0,8,{0,1,2,3},false}};const uint32_t strides[]={20};
 if(!NT_SUCCESS(xsdk_shader_load(&vs,menu_vert.container,menu_vert.container_bytes))||!NT_SUCCESS(xsdk_shader_load(&ps,menu_frag.container,menu_frag.container_bytes))||!NT_SUCCESS(xsdk_shader_set_vertex_layout(&vs,layout,2,strides))||!NT_SUCCESS(xsdk_text_open()))return 3;
 constexpr size_t capacity=10000*sizeof(Vertex);volatile uint32_t* gpu=xsdk_gpu_alloc(capacity);if(!gpu)return 4;
 cup::DiskStorage disk("game:\\");cup::App app(disk);
 app.externalMusic=music.menu.load("game:\\assets\\menu.wav");music.intro.load("game:\\assets\\intro.wav");
 HANDLE feeder=0;if(NT_SUCCESS(xsdk_audio_open(0))){if(!NT_SUCCESS(xsdk_thread_create(&feeder,128*1024,feed,nullptr))){xsdk_audio_close();feeder=0;}}
 std::vector<Vertex> verts;verts.reserve(10000);double last=seconds();
 while(!app.exit){INPUT_STATE in{};cup::Pad pad;pad.connected=XamInputGetState(0,0,&in)==ERROR_SUCCESS;
  if(pad.connected){pad.buttons=in.gamepad.buttons;pad.x=in.gamepad.thumb_lx/32768.f;pad.y=in.gamepad.thumb_ly/32768.f;if(in.gamepad.left_trigger>40)pad.buttons|=cup::LT;if(in.gamepad.right_trigger>40)pad.buttons|=cup::RT;}
  double now=seconds();app.update(pad,static_cast<float>(now-last));last=now;
  __atomic_store_n(&volume,static_cast<uint32_t>(app.state.music),__ATOMIC_RELAXED);__atomic_store_n(&sfx,static_cast<uint32_t>(app.state.sfx),__ATOMIC_RELAXED);__atomic_store_n(&story,app.storyMusic()?1u:0u,__ATOMIC_RELAXED);__atomic_store_n(&serial,app.soundSerial,__ATOMIC_RELAXED);
  auto frame=app.draw();shapes(verts,frame);if(verts.size()*sizeof(Vertex)>capacity){xsdk_log_write("Vertex budget exceeded");break;}
  if(!NT_SUCCESS(xsdk_gpu_wait(xsdk_gpu_fence(),1000)))break;
  for(size_t i=0;i<verts.size()*sizeof(Vertex)/4;i++){uint32_t word;std::memcpy(&word,reinterpret_cast<const unsigned char*>(verts.data())+i*4,4);gpu[i]=word;}
  xsdk_gpu_invalidate(xsdk_gpu_address(gpu),static_cast<uint32_t>(verts.size()*sizeof(Vertex)));
  uint32_t address;if(!NT_SUCCESS(xsdk_present_begin(&address,5000)))break;
  xsdk_gpu_set_target(width,height);xsdk_gpu_set_shaders(&vs,&ps);xsdk_built_shader_set_literals(&menu_vert);xsdk_built_shader_set_literals(&menu_frag);
  xsdk_gpu_set_vertices(0,xsdk_gpu_address(gpu),static_cast<uint32_t>(verts.size()*sizeof(Vertex)));xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST,static_cast<uint32_t>(verts.size()));
  for(const auto& l:frame.labels)xsdk_text_draw(l.x,l.y,static_cast<uint32_t>(l.scale),l.color,l.value.c_str());
  xsdk_gpu_resolve(address,width,height,0xff26201c);xsdk_present_end();
 }
 if(feeder){xsdk_audio_close();const int64_t timeout=-50000000;NtWaitForSingleObjectEx(feeder,USER_MODE,0,&timeout);NtClose(feeder);}
 xsdk_text_close();xsdk_present_close();xsdk_gpu_free(gpu);xsdk_shader_free(&vs);xsdk_shader_free(&ps);xsdk_gpu_close();return 0;
}
