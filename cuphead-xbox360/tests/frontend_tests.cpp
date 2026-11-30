#include "frontend.hpp"
#include "music.hpp"
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace cup;
struct Memory:Storage{State s{};bool exists=false,fail=false;bool read(State& o)override{if(exists)o=s;return exists;}bool write(const State& n)override{if(fail)return false;s=n;exists=true;return true;}};
void tap(App& a,uint32_t b){a.update({},.016f);a.update({b},.016f);}
int main(){
 State s,t;s.slots[2]={true,1,3,false,22};assert(decode(encode(s),t)&&t.slots[2].page==3);auto raw=encode(s);raw[10]='9';assert(!decode(raw,t));assert(!decode(encode(s)+"junk",t));assert(!decode("",t));s.music=101;assert(!decode(encode(s),t));
 Memory m;App a(m);tap(a,A);tap(a,A);tap(a,A);tap(a,A);assert(a.page==Page::Intro&&a.state.slots[0].used);
 for(int i=0;i<5;i++)tap(a,A);assert(a.page==Page::Lobby&&a.state.slots[0].introDone);
 App resumed(m);assert(resumed.state.slots[0].introDone);a.go(Page::Slot);a.selected=1;tap(a,A);assert(a.page==Page::Intro&&!a.state.slots[0].introDone);for(int i=0;i<4;i++)tap(a,A);assert(a.page==Page::Intro);tap(a,A);assert(a.page==Page::Lobby);
 a.go(Page::Slot);a.selected=2;tap(a,A);tap(a,A);assert(a.state.slots[0].used);a.selected=2;tap(a,A);tap(a,Down);tap(a,A);assert(!a.state.slots[0].used);
 a.go(Page::Main);a.selected=1;tap(a,A);a.selected=2;tap(a,A);a.selected=1;tap(a,A);assert(a.page==Page::Test);tap(a,Back);assert(a.page==Page::Controls);tap(a,B);assert(a.page==Page::Options);tap(a,B);assert(a.page==Page::Main);
 a.go(Page::Audio);int old=a.state.music;tap(a,Right);assert(a.state.music==old+5);m.fail=true;tap(a,Right);assert(a.saveError&&a.state.music==old+5);tap(a,B);m.fail=false;
 a.go(Page::Slots);a.selected=1;tap(a,A);tap(a,A);tap(a,Start);tap(a,B);assert(a.page==Page::Intro);tap(a,Start);tap(a,Down);tap(a,A);assert(a.state.slots[1].introDone);
 auto before=a.page;a.update({A,0,0,false},.016f);assert(a.disconnected&&a.page==before);
 Input input;input.update({A},.016f);assert(input.hit(A));input.update({A},.016f);assert(!input.hit(A));input.update({0,.3f,0},.016f);assert(!input.hit(Right));input.update({0,.8f,0},.016f);assert(input.hit(Right));
 auto root=std::filesystem::temp_directory_path()/"cuphead-menu-tests";std::filesystem::create_directories(root);DiskStorage disk(root.string()+"/");State one;one.generation=1;assert(disk.write(one));one.generation=2;one.music=20;assert(disk.write(one));std::ofstream(root/"menu-state-0.sav")<<"corrupt";State recovered;assert(disk.read(recovered)&&recovered.generation==1);std::filesystem::remove_all(root);
 Music music;float audio[256*6];music.render(audio,256,70,75,false,true);float energy=0;for(float f:audio){assert(std::isfinite(f)&&std::abs(f)<=1);energy+=std::abs(f);}assert(energy>0);assert(!music.menu.load("missing.wav"));
 std::cout<<"PASS: saves, recovery, story, deletion, navigation, input, audio\n";
}
