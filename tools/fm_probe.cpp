// Diagnostic for locally supplied ROMs. Does not alter games or export their audio.
#include "ciphersms/Core.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <string>
#include <set>
#include <vector>
#include <fstream>
#include <sstream>
#include <stdexcept>
using namespace ciphersms;
struct InputEvent {int first,last,button;};
static std::vector<InputEvent> readInputScript(const std::string& file){
 std::ifstream f(file);if(!f)throw std::runtime_error("Cannot read input script");
 std::vector<InputEvent> events;std::string line;
 while(std::getline(f,line)){auto comment=line.find('#');if(comment!=std::string::npos)line.resize(comment);std::istringstream s(line);s>>std::ws;if(s.eof())continue;InputEvent e{};std::string extra;if(!(s>>e.first>>e.last>>e.button)||s>>extra||e.first<1||e.last<=e.first||e.button<0||e.button>5)throw std::runtime_error("Invalid input script row (1-based start,end exclusive,button 0..5)");events.push_back(e);}
 return events;
}
struct Trace {Machine* m;uint64_t address=0,data=0,control=0,read=0;};
static void observe(void* p,Word port,bool write,uint64_t,int){auto& t=*static_cast<Trace*>(p);if(write){if((port&255)==0xf0)++t.address;if((port&255)==0xf1)++t.data;if((port&255)==0xf2)++t.control;}else if((port&255)==0xf2)++t.read;}
int main(int argc,char** argv){if(argc<3)return 2;Machine m;m.setRegion(Region::Japan);m.setFmMode(FmMode::Japanese);std::string error;if(!m.loadRom(argv[1],error)){std::cerr<<error;return 2;}if(argc>=4&&std::string(argv[3])!="-"){if(!m.loadBios(argv[3],error)){std::cerr<<error;return 2;}}if(argc>=5&&std::string(argv[4])=="markiii")m.setFmMode(FmMode::MarkIII);Trace t{&m};m.setPortBusObserver(observe,&t);int frames=std::stoi(argv[2]),done=0,on=0,audible=0,nonzero=0;uint64_t pcmCount=0;long double energy=0;std::set<int> routing;std::array<int16_t,4096> pcm{};
 std::vector<InputEvent> events;try{if(argc>=7&&std::string(argv[5])=="script")events=readInputScript(argv[6]);}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
 for(int i=0;i<frames;++i){if(argc>=6&&std::string(argv[5])=="press"){m.input().player1.button1=(i>=240 && i%120<5);m.input().player1.button2=(i>=300 && i%120>=60 && i%120<65);}if(!events.empty()){bool b[6]{};for(const auto& e:events)if(i+1>=e.first&&i+1<e.last)b[e.button]=true;m.input().player1={b[0],b[1],b[2],b[3],b[4],b[5]};}if(!m.runFrame())break;++done;routing.insert(m.fm().control());on+=m.fm().fmAudible();audible+=m.fm().fmAudible()&&m.fm().sample()!=0;nonzero+=m.fm().sample()!=0;auto n=m.readAudio(pcm.data(),pcm.size());pcmCount+=n;for(size_t j=0;j<n;++j)energy+=static_cast<long double>(pcm[j])*pcm[j];}
 m.setPortBusObserver(nullptr,nullptr);auto state=m.saveState();Machine restored=m;bool restore=restored.loadState(state.data(),state.size(),error);bool deterministic=restore;for(int i=0;i<10&&deterministic;++i){deterministic=m.runFrame()&&restored.runFrame()&&m.saveState()==restored.saveState();}
 std::cout<<done<<','<<unsigned(m.cpu().faulted)<<','<<t.address<<','<<t.data<<','<<t.control<<','<<t.read<<','<<on<<','<<audible<<','<<nonzero<<','<<pcmCount<<','<<std::sqrt(energy/std::max<uint64_t>(1,pcmCount))<<','<<restore<<','<<deterministic<<',';for(int v:routing)std::cout<<v;std::cout<<'\n';return 0;}
