#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace cup {
enum Button : uint32_t { Up=1,Down=2,Left=4,Right=8,Start=16,Back=32,LB=256,RB=512,A=4096,B=8192,X=16384,Y=32768,LT=65536,RT=131072 };
struct Pad { uint32_t buttons=0; float x=0,y=0; bool connected=true; };
struct Input {
 uint32_t held=0,pressed=0; float repeat=0; int previousDirection=0;
 void update(const Pad&,float dt);
 bool hit(Button b) const { return (pressed&b)!=0; }
};
struct Slot { bool used=false; int character=0,page=0; bool introDone=false; uint32_t seconds=0; };
struct State {
 uint32_t generation=0; int music=70,sfx=75,margin=40,preset=0; bool motion=true;
 std::array<Slot,3> slots{};
};
std::string encode(const State&);
bool decode(const std::string&,State&);
struct Storage { virtual ~Storage()=default; virtual bool read(State&)=0; virtual bool write(const State&)=0; };
struct DiskStorage : Storage {
 std::string root; explicit DiskStorage(std::string path):root(std::move(path)){}
 bool read(State&) override; bool write(const State&) override;
};
enum class Page { Title,Main,Slots,Slot,Character,Intro,Lobby,Equipment,Options,Audio,Video,Controls,Test,Credits,Pause,Confirm };
enum class Confirm { None,Erase,Skip,ReturnTitle,Exit };
struct Shape { float x,y,w,h; uint32_t color; bool ellipse; };
struct Label { int x,y,scale; uint32_t color; std::string value; };
struct Canvas {
 std::vector<Shape> shapes; std::vector<Label> labels;
 void rect(float x,float y,float w,float h,uint32_t c){shapes.push_back({x,y,w,h,c,false});}
 void oval(float x,float y,float w,float h,uint32_t c){shapes.push_back({x,y,w,h,c,true});}
 void text(int x,int y,int scale,uint32_t c,const std::string& s){labels.push_back({x,y,scale,c,s});}
 void center(int y,int scale,uint32_t c,const std::string& s);
};
struct App {
 Storage& disk; State state{}; Input input{}; Page page=Page::Title,optionsReturn=Page::Main,controlsReturn=Page::Main,testReturn=Page::Controls,confirmReturn=Page::Main;
 Confirm confirm=Confirm::None; int selected=0,slot=0; bool exit=false,saveError=false,disconnected=false;
 float clock=0,playSeconds=0; uint32_t soundSerial=0; bool externalMusic=false;
 explicit App(Storage&);
 void update(const Pad&,float dt); Canvas draw() const;
 std::vector<std::string> items() const;
 void go(Page); void ask(Confirm); bool commit(State);
 void accept(); void back(); void adjust(int);
 bool storyMusic() const { return page==Page::Intro; }
};
void writeSvg(const Canvas&,const std::string& path);
}
