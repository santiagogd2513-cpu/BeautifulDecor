#include "frontend.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace cup {
static uint32_t hash(const std::string& s){uint32_t h=2166136261u;for(unsigned char c:s){h^=c;h*=16777619u;}return h;}
std::string encode(const State& s){
 std::ostringstream o;o<<"CUPMENU 1 "<<s.generation<<' '<<s.music<<' '<<s.sfx<<' '<<s.margin<<' '<<s.preset<<' '<<s.motion<<'\n';
 for(const auto& t:s.slots)o<<t.used<<' '<<t.character<<' '<<t.page<<' '<<t.introDone<<' '<<t.seconds<<'\n';
 auto data=o.str();return data+"HASH "+std::to_string(hash(data))+"\n";
}
bool decode(const std::string& raw,State& out){
 auto pos=raw.find("HASH ");if(pos==std::string::npos)return false;
 std::istringstream tail(raw.substr(pos+5));uint32_t check=0;if(!(tail>>check)||check!=hash(raw.substr(0,pos)))return false;
 State s;std::istringstream in(raw.substr(0,pos));std::string magic;int version=0,motion=0;
 if(!(in>>magic>>version>>s.generation>>s.music>>s.sfx>>s.margin>>s.preset>>motion))return false;
 if(magic!="CUPMENU"||version!=1||s.music<0||s.music>100||s.sfx<0||s.sfx>100||s.margin<20||s.margin>80||s.preset<0||s.preset>1||motion<0||motion>1)return false;
 s.motion=motion!=0;
 for(auto& t:s.slots){int used,done;if(!(in>>used>>t.character>>t.page>>done>>t.seconds))return false;
  if(used<0||used>1||done<0||done>1||t.character<0||t.character>1||t.page<0||t.page>4)return false;
  t.used=used!=0;t.introDone=done!=0;}
 std::string junk;if(in>>junk)return false;if(tail>>junk)return false;out=s;return true;
}
bool DiskStorage::read(State& out){bool found=false;for(int i=0;i<2;i++){
 std::ifstream f(root+"menu-state-"+std::to_string(i)+".sav",std::ios::binary);std::ostringstream b;b<<f.rdbuf();State s;
 if(decode(b.str(),s)&&(!found||s.generation>out.generation)){out=s;found=true;}}
 return found;
}
bool DiskStorage::write(const State& s){
 const auto path=root+"menu-state-"+std::to_string(s.generation%2)+".sav";
 const auto raw=encode(s);FILE* f=std::fopen(path.c_str(),"wb");if(!f)return false;
 bool ok=std::fwrite(raw.data(),1,raw.size(),f)==raw.size();if(std::fflush(f)!=0)ok=false;if(std::fclose(f)!=0)ok=false;
 if(!ok)return false;
 std::ifstream check(path,std::ios::binary);std::ostringstream b;b<<check.rdbuf();State loaded;
 return decode(b.str(),loaded)&&encode(loaded)==raw;
}
void Input::update(const Pad& p,float dt){
 uint32_t now=p.connected?p.buttons:0;if(p.connected){if(p.x<-.55f)now|=Left;if(p.x>.55f)now|=Right;if(p.y>.55f)now|=Up;if(p.y<-.55f)now|=Down;}
 pressed=now&~held;held=now;int direction=0;if(now&Up)direction=Up;else if(now&Down)direction=Down;else if(now&Left)direction=Left;else if(now&Right)direction=Right;
 if(direction!=previousDirection){repeat=.38f;previousDirection=direction;}else if(direction){repeat-=dt;if(repeat<=0){pressed|=static_cast<uint32_t>(direction);repeat=.12f;}}
}
App::App(Storage& s):disk(s){disk.read(state);}
void App::go(Page p){page=p;selected=0;}
void App::ask(Confirm c){confirm=c;confirmReturn=page;go(Page::Confirm);}
bool App::commit(State next){next.generation=state.generation+1;if(!disk.write(next)){saveError=true;return false;}state=next;return true;}
std::vector<std::string> App::items() const{
 switch(page){
 case Page::Title:return {"PULSA A O START"};
 case Page::Main:return {"JUGAR","OPCIONES","CONTROLES","CREDITOS","SALIR"};
 case Page::Slots:{std::vector<std::string> v;for(int i=0;i<3;i++)v.push_back("PARTIDA "+std::to_string(i+1)+(state.slots[i].used?"  -  CONTINUAR":"  -  NUEVA"));return v;}
 case Page::Slot:return {"CONTINUAR","VER INTRODUCCION","BORRAR PARTIDA","VOLVER"};
 case Page::Character:return {"CUPHEAD","MUGMAN","VOLVER"};
 case Page::Lobby:return {"PROBAR CONTROLES","EQUIPAMIENTO","REPETIR INTRODUCCION","OPCIONES","MENU PRINCIPAL"};
 case Page::Equipment:return {"DISPARO I: PEASHOOTER","DISPARO II: SIN DESBLOQUEAR","SUPER: SIN DESBLOQUEAR","AMULETO: SIN DESBLOQUEAR","VOLVER"};
 case Page::Options:return {"AUDIO","PANTALLA","CONTROLES","VOLVER"};
 case Page::Audio:return {"MUSICA   "+std::to_string(state.music)+"%","EFECTOS  "+std::to_string(state.sfx)+"%","VOLVER"};
 case Page::Video:return {"GUIA MARGEN TV  "+std::to_string(state.margin),std::string("ANIMACIONES  ")+(state.motion?"SI":"NO"),"VOLVER"};
 case Page::Controls:return {std::string("ESQUEMA: ")+(state.preset?"X DISPARA / RT EX":"RT O X DISPARAN"),"PROBAR MANDO","VOLVER"};
 case Page::Pause:return {"CONTINUAR","OPCIONES","CONTROLES","VOLVER A LA PARTIDA"};
 case Page::Confirm:return {"NO, VOLVER","SI, CONFIRMAR"};
 case Page::Credits:return {"VOLVER"};
 default:return {};
 }
}
void App::adjust(int d){State s=state;
 if(page==Page::Audio&&selected<2){int& v=selected?s.sfx:s.music;v=std::max(0,std::min(100,v+d*5));}
 else if(page==Page::Video&&selected==0)s.margin=std::max(20,std::min(80,s.margin+d*5));
 else if(page==Page::Video&&selected==1)s.motion=!s.motion;
 else if(page==Page::Controls&&selected==0)s.preset=1-s.preset;
 else return;
 commit(s);
}
void App::accept(){soundSerial++;
 switch(page){
 case Page::Title:go(Page::Main);break;
 case Page::Main:if(selected==0)go(Page::Slots);else if(selected==1){optionsReturn=page;go(Page::Options);}else if(selected==2){controlsReturn=page;go(Page::Controls);}else if(selected==3)go(Page::Credits);else ask(Confirm::Exit);break;
 case Page::Slots:slot=selected;go(state.slots[slot].used?Page::Slot:Page::Character);break;
 case Page::Slot:if(selected==0)go(state.slots[slot].introDone?Page::Lobby:Page::Intro);else if(selected==1){State s=state;s.slots[slot].page=0;s.slots[slot].introDone=false;if(commit(s))go(Page::Intro);}else if(selected==2)ask(Confirm::Erase);else go(Page::Slots);break;
 case Page::Character:if(selected==2){go(Page::Slots);break;}{State s=state;s.slots[slot]={true,selected,0,false,0};if(commit(s))go(Page::Intro);}break;
 case Page::Intro:{State s=state;if(s.slots[slot].page<4)s.slots[slot].page++;else s.slots[slot].introDone=true;if(commit(s)&&s.slots[slot].introDone&&s.slots[slot].page==4)go(Page::Lobby);}break;
 case Page::Lobby:if(selected==0){testReturn=page;go(Page::Test);}else if(selected==1)go(Page::Equipment);else if(selected==2){State s=state;s.slots[slot].page=0;s.slots[slot].introDone=false;if(commit(s))go(Page::Intro);}else if(selected==3){optionsReturn=page;go(Page::Options);}else ask(Confirm::ReturnTitle);break;
 case Page::Equipment:if(selected==4)go(Page::Lobby);break;
 case Page::Options:if(selected==0)go(Page::Audio);else if(selected==1)go(Page::Video);else if(selected==2){controlsReturn=page;go(Page::Controls);}else go(optionsReturn);break;
 case Page::Audio:case Page::Video:if(selected==2)go(Page::Options);else adjust(1);break;
 case Page::Controls:if(selected==0)adjust(1);else if(selected==1){testReturn=page;go(Page::Test);}else go(controlsReturn);break;
 case Page::Credits:go(Page::Main);break;
 case Page::Pause:if(selected==0)go(Page::Test);else if(selected==1){optionsReturn=page;go(Page::Options);}else if(selected==2){controlsReturn=page;go(Page::Controls);}else go(state.slots[slot].used?Page::Lobby:Page::Main);break;
 case Page::Confirm:if(selected==0){go(confirmReturn);break;}
  if(confirm==Confirm::Erase){State s=state;s.slots[slot]={};if(commit(s))go(Page::Slots);}
  else if(confirm==Confirm::Skip){State s=state;s.slots[slot].page=4;s.slots[slot].introDone=true;if(commit(s))go(Page::Lobby);}
  else if(confirm==Confirm::Exit)exit=true;
  else go(Page::Main);
  break;
 default:break;
 }
}
void App::back(){soundSerial++;
 switch(page){
 case Page::Title:break;
 case Page::Main:go(Page::Title);break;
 case Page::Slots:case Page::Credits:go(Page::Main);break;
 case Page::Slot:case Page::Character:go(Page::Slots);break;
 case Page::Intro:{State s=state;if(s.slots[slot].page>0){s.slots[slot].page--;commit(s);}else go(Page::Slots);}break;
 case Page::Lobby:ask(Confirm::ReturnTitle);break;
 case Page::Equipment:go(Page::Lobby);break;
 case Page::Options:go(optionsReturn);break;case Page::Controls:go(controlsReturn);break;
 case Page::Audio:case Page::Video:go(Page::Options);break;
 case Page::Test:go(testReturn);break;
 case Page::Pause:go(Page::Test);break;
 case Page::Confirm:go(confirmReturn);break;
 }
}
void App::update(const Pad& pad,float dt){
 dt=std::max(0.f,std::min(.1f,dt));clock+=dt;input.update(pad,dt);disconnected=!pad.connected;if(disconnected)return;
 if(saveError){if(input.hit(A)||input.hit(B))saveError=false;return;}
 if(page==Page::Test){if(input.hit(Start))go(Page::Pause);else if(input.hit(Back))back();return;}
 if(page==Page::Intro){if(input.hit(Start))ask(Confirm::Skip);else if(input.hit(A)||input.hit(Right))accept();else if(input.hit(B)||input.hit(Left))back();return;}
 auto count=static_cast<int>(items().size());if(count){if(input.hit(Up)){selected=(selected+count-1)%count;soundSerial++;}if(input.hit(Down)){selected=(selected+1)%count;soundSerial++;}}
 if(input.hit(Left))adjust(-1);if(input.hit(Right))adjust(1);
 if(input.hit(B)||input.hit(Back)){back();return;}
 if(input.hit(A)||(page==Page::Title&&input.hit(Start)))accept();
}
void Canvas::center(int y,int scale,uint32_t c,const std::string& s){text(640-static_cast<int>(s.size())*5*scale,y,scale,c,s);}
static constexpr uint32_t ink=0xff26201c,paper=0xffecd7a8,red=0xffad4034,gold=0xffd8a748,cream=0xffffedc6;
static void badge(Canvas& c,int x,int y,const std::string& name,uint32_t color){c.oval(x,y,40,40,ink);c.oval(x+3,y+3,34,34,color);c.text(x+10,y+8,1,cream,name);}
static void cupDrawing(Canvas& c,float x,float y,int who,float t){
 float bob=std::sin(t*2)*4;c.oval(x-55,y+105,135,18,0xffc6b084);c.rect(x-16,y+65+bob,14,46,ink);c.rect(x+29,y+65+bob,14,46,ink);
 c.oval(x-33,y+103+bob,44,17,0xff70462d);c.oval(x+22,y+103+bob,44,17,0xff70462d);
 c.oval(x+47,y-12+bob,50,55,ink);c.oval(x+55,y-4+bob,32,38,paper);
 c.rect(x-52,y-25+bob,108,85,ink);c.rect(x-45,y-19+bob,94,70,cream);c.oval(x-52,y-45+bob,108,35,ink);c.oval(x-44,y-39+bob,92,22,paper);
 c.rect(x+12,y-86+bob,15,58,who?0xff35749b:red);c.rect(x+12,y-75+bob,15,10,cream);c.rect(x+12,y-55+bob,15,10,cream);
 c.oval(x-25,y-8+bob,15,29,ink);c.oval(x+9,y-8+bob,15,29,ink);c.oval(x-6,y+15+bob,23,18,ink);
 c.rect(x-41,y+50+bob,84,23,who?0xff35749b:red);
}
static std::string title(Page p){switch(p){case Page::Main:return "EL ESPECTACULO COMIENZA";case Page::Slots:return "TUS PARTIDAS";case Page::Slot:return "CONTINUAR LA AVENTURA";case Page::Character:return "ELIGE TU PERSONAJE";case Page::Lobby:return "ISLA TINTERO";case Page::Equipment:return "EQUIPAMIENTO";case Page::Options:return "OPCIONES";case Page::Audio:return "AUDIO";case Page::Video:return "PANTALLA";case Page::Controls:return "CONTROLES";case Page::Test:return "PRUEBA DEL MANDO";case Page::Credits:return "CREDITOS";case Page::Pause:return "EN PAUSA";case Page::Confirm:return "UN MOMENTO...";default:return "CUPHEAD";}}
Canvas App::draw() const{
 Canvas c;c.rect(0,0,1280,720,ink);c.rect(22,22,1236,676,red);c.rect(35,35,1210,650,paper);
 int m=state.margin;for(int i=0;i<20;i++){c.rect(12+i*65,7,23,8,paper);c.rect(12+i*65,705,23,8,paper);}
 c.rect(m,110,1280-2*m,3,ink);if(page==Page::Video){c.rect(m,m,2,720-2*m,red);c.rect(1280-m,m,2,720-2*m,red);}c.center(55,2,ink,title(page));
 const float t=state.motion?clock:0;
 if(page==Page::Title){c.center(161,6,ink,"CUPHEAD");c.center(290,2,red,"UNA AVENTURA EN XBOX 360");cupDrawing(c,420,440,0,t);cupDrawing(c,850,440,1,t+.5f);c.center(605,2,ink,"PULSA A O START");}
 else if(page==Page::Intro){
  static const char* headings[]={"DOS HERMANOS, UNA ISLA","UNA APUESTA IMPRUDENTE","EL PRECIO DE PERDER","UN TRATO DESESPERADO","EL PRIMER PASO"};
  static const char* lines[]={"Cuphead y Mugman vivian bajo el cuidado\nde Elder Kettle. La curiosidad los llevo\nmas lejos de lo que debian.","En el casino, una racha de suerte\nles hizo creer que nada podia salir mal.\nEntonces aceptaron una apuesta peligrosa.","La suerte cambio. El Diablo exigio\nlo prometido, y los hermanos buscaron\nuna oportunidad para salvarse.","Para recuperar su libertad tendrian\nque reunir los contratos de otros\ndeudores repartidos por las islas.","Elder Kettle les ofrecio su ayuda.\nCon valor y algo de magia, los hermanos\nse prepararon para la aventura."};
  int n=state.slots[slot].page;c.rect(85,145,1110,420,ink);c.rect(92,152,1096,406,cream);
  c.text(130,182,2,red,headings[n]);c.text(130,260,2,ink,lines[n]);cupDrawing(c,1030,389,state.slots[slot].character,t);
  c.text(110,503,1,ink,"RELATO ADAPTADO - ILUSTRACIONES PROVISIONALES");c.center(584,1,ink,"PAGINA "+std::to_string(n+1)+" DE 5");
  c.text(110,635,1,ink,"A / DERECHA: SIGUIENTE    B / IZQUIERDA: ANTERIOR    START: OMITIR");
 }else if(page==Page::Test){
  cupDrawing(c,305,340,state.slots[slot].character,t);c.text(535,160,2,ink,"ENTRADAS DEL MANDO");
  const std::array<std::pair<uint32_t,const char*>,7> keys={{{A,"A: SALTO / PARRY"},{state.preset?uint32_t(X):uint32_t(X|RT),state.preset?"X: DISPARO":"X / RT: DISPARO"},{B,"B: DASH"},{Y,"Y: CAMBIAR ARMA"},{state.preset?uint32_t(RB|RT):uint32_t(RB),state.preset?"RB / RT: EX / SUPER":"RB: EX / SUPER"},{LT,"LT: FIJAR POSICION"},{Up|Down|Left|Right,"STICK / CRUCETA: MOVER"}}};
  int y=215;for(auto k:keys){bool on=(input.held&k.first)!=0;c.rect(530,y-4,610,38,on?gold:cream);c.text(545,y,1,ink,std::string(on?"> ":"  ")+k.second);y+=48;}
  c.text(100,585,1,red,"Esta pantalla verifica botones; los combates se implementaran despues.");c.text(100,635,1,ink,"START: PAUSA    BACK: VOLVER");
 }else{
  auto options=items();int top=185,step=65;
  if(page==Page::Controls){top=398;step=57;c.text(110,144,1,ink,"A SALTO / PARRY     B DASH     Y CAMBIAR ARMA     BACK EQUIPO");c.text(110,179,1,ink,"X O RT DISPARAR     RB EX / SUPER     LT APUNTAR QUIETO");c.text(110,214,1,ink,"STICK IZQ. / CRUCETA: MOVER Y APUNTAR     START: PAUSA");c.text(110,249,1,ink,"MENUS: A ACEPTAR, B VOLVER. STICK DERECHO SIN ASIGNAR.");c.text(110,294,1,red,"El esquema alternativo reserva RT para EX / super.");}
  if(page==Page::Credits){c.text(130,155,2,ink,"Cuphead - Studio MDHR");c.text(130,220,1,ink,"Prototipo no oficial para Xbox 360. Herramientas: xsdk.");c.text(130,260,1,ink,"Arte geometrico y musica provisional creados para este prototipo.");c.text(130,300,1,ink,"No incluye musica ni recursos originales de Cuphead.");top=490;}
  if(page==Page::Confirm){const char* msg="Salir al dashboard?";if(confirm==Confirm::Erase)msg="Borrar esta partida? Esta accion no se puede deshacer.";if(confirm==Confirm::Skip)msg="Omitir el relato y guardar la introduccion como vista?";if(confirm==Confirm::ReturnTitle)msg="Volver al menu principal?";c.text(100,185,1,red,msg);top=310;}
  if(page==Page::Slot){auto s=state.slots[slot];c.text(110,145,1,red,"PARTIDA "+std::to_string(slot+1)+"  |  "+(s.character?"MUGMAN":"CUPHEAD")+"  |  "+(s.introDone?"INTRO VISTA":"INTRO PAGINA "+std::to_string(s.page+1)));}
  if(page==Page::Lobby)c.text(110,145,1,red,"PARTE 1: MENUS E INTRODUCCION. EL MAPA JUGABLE AUN NO ESTA DISPONIBLE.");
  if(page==Page::Audio)c.text(110,144,1,red,externalMusic?"PISTA LOCAL: assets/menu.wav":"MUSICA ORIGINAL PROVISIONAL - LOOP DE JAZZ SINTETIZADO");
  for(size_t i=0;i<options.size();i++){int y=top+static_cast<int>(i)*step;bool focus=static_cast<int>(i)==selected;c.rect(100,y-8,1080,49,focus?ink:cream);c.text(120,y,2,focus?cream:ink,(focus?"> ":"  ")+options[i]);}
  if(page==Page::Slots){cupDrawing(c,1050,450,0,t);c.text(115,470,1,ink,"Tres archivos independientes. Se guarda al crear y avanzar el relato.");}
  badge(c,100,623,"A",0xff3e8048);c.text(150,632,1,ink,"ACEPTAR");badge(c,350,623,"B",red);c.text(400,632,1,ink,"VOLVER");c.text(660,632,1,ink,"STICK / CRUCETA: ELEGIR");
 }
 c.text(45,677,1,ink,"CUPHEAD 360 / PROTOTIPO 0.1 - MENUS E INTRO");
 if(disconnected||saveError){c.rect(140,230,1000,240,ink);c.rect(149,239,982,222,cream);c.center(280,2,red,disconnected?"MANDO DESCONECTADO":"NO SE PUDO GUARDAR");c.center(344,1,ink,disconnected?"Conecta el mando del jugador 1 para continuar.":"Comprueba el espacio y que esta carpeta permita escritura.");if(saveError)c.center(400,1,ink,"A O B: CERRAR. EL CAMBIO NO SE HA APLICADO.");}
 return c;
}
static std::string escape(std::string s){std::string out;for(char c:s){if(c=='&')out+="&amp;";else if(c=='<')out+="&lt;";else if(c=='>')out+="&gt;";else out+=c;}return out;}
void writeSvg(const Canvas& c,const std::string& path){std::ofstream f(path);f<<"<svg xmlns='http://www.w3.org/2000/svg' width='1280' height='720' viewBox='0 0 1280 720'>";auto color=[](uint32_t x){char b[16];std::snprintf(b,sizeof b,"#%06x",x&0xffffff);return std::string(b);};
 for(auto& s:c.shapes){if(s.ellipse)f<<"<ellipse cx='"<<s.x+s.w/2<<"' cy='"<<s.y+s.h/2<<"' rx='"<<s.w/2<<"' ry='"<<s.h/2;else f<<"<rect x='"<<s.x<<"' y='"<<s.y<<"' width='"<<s.w<<"' height='"<<s.h;f<<"' fill='"<<color(s.color)<<"'/>";}
 for(auto& l:c.labels){std::istringstream lines(l.value);std::string line;int y=l.y;while(std::getline(lines,line)){f<<"<text x='"<<l.x<<"' y='"<<y+16*l.scale<<"' fill='"<<color(l.color)<<"' font-family='monospace' font-size='"<<20*l.scale<<"' textLength='"<<line.size()*10*l.scale<<"' lengthAdjust='spacingAndGlyphs'>"<<escape(line)<<"</text>";y+=20*l.scale;}}
 f<<"</svg>";
}
}
