#include "frontend.hpp"
#include <filesystem>
using namespace cup;
struct Memory:Storage{bool read(State&)override{return false;}bool write(const State&)override{return true;}};
int main(int argc,char** argv){std::string root=argc>1?argv[1]:"previews";std::filesystem::create_directories(root);Memory disk;App app(disk);for(auto p:{Page::Title,Page::Main,Page::Slots,Page::Intro,Page::Controls,Page::Audio,Page::Test}){app.go(p);writeSvg(app.draw(),root+"/screen-"+std::to_string(static_cast<int>(p))+".svg");}}
