// Independent JSMoo-based SingleStepTests Z80 v1 subset. Test build only.
#include "ciphersms/Core.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace ciphersms;
namespace {
using Values=std::array<unsigned,25>;
constexpr const char* fields[]={"pc","sp","ix","iy","a","f","b","c","d","e","h","l","i","r","af_","bc_","de_","hl_","wz","iff1","iff2","im","ei","p","q"};
using Mem=std::vector<std::pair<Word,Byte>>;
struct Port {Word addr;Byte val;bool write;};
struct PortFixture {std::vector<Port> expected,observed;std::size_t next=0;};
Byte readPort(void* p,Word addr){auto& f=*static_cast<PortFixture*>(p);auto val=f.next<f.expected.size()?f.expected[f.next].val:Byte(0xff);++f.next;f.observed.push_back({addr,val,false});return val;}
void writePort(void* p,Word addr,Byte val){auto& f=*static_cast<PortFixture*>(p);++f.next;f.observed.push_back({addr,val,true});}
Word pair(Byte hi,Byte lo){return Word((Word(hi)<<8)|lo);}
void load(Z80& z,const Values& v){
 z.pc=Word(v[0]);z.sp=Word(v[1]);z.ix=Word(v[2]);z.iy=Word(v[3]);z.a=Byte(v[4]);z.f=Byte(v[5]);z.b=Byte(v[6]);z.c=Byte(v[7]);z.d=Byte(v[8]);z.e=Byte(v[9]);z.h=Byte(v[10]);z.l=Byte(v[11]);z.i=Byte(v[12]);z.r=Byte(v[13]);z.aAlt=Byte(v[14]>>8);z.fAlt=Byte(v[14]);z.bAlt=Byte(v[15]>>8);z.cAlt=Byte(v[15]);z.dAlt=Byte(v[16]>>8);z.eAlt=Byte(v[16]);z.hAlt=Byte(v[17]>>8);z.lAlt=Byte(v[17]);z.wz=Word(v[18]);z.iff1=v[19]!=0;z.iff2=v[20]!=0;z.interruptMode=Byte(v[21]);z.eiDelay=Byte(v[22]);z.pvIrqWindow=v[23]!=0;z.q=v[24]!=0;
}
Values snapshot(const Z80& z){return {z.pc,z.sp,z.ix,z.iy,z.a,z.f,z.b,z.c,z.d,z.e,z.h,z.l,z.i,z.r,pair(z.aAlt,z.fAlt),pair(z.bAlt,z.cAlt),pair(z.dAlt,z.eAlt),pair(z.hAlt,z.lAlt),z.wz,unsigned(z.iff1),unsigned(z.iff2),z.interruptMode,z.eiDelay,unsigned(z.pvIrqWindow),unsigned(z.q?z.f:0)};}
unsigned number(std::istream& in){unsigned v;if(!(in>>v))throw std::runtime_error("bad vector value");return v;}
Mem memory(std::istream& in){Mem m;auto n=number(in);if(n>32)throw std::runtime_error("invalid memory count");for(unsigned j=0;j<n;++j){auto addr=number(in),val=number(in);if(addr>65535||val>255)throw std::runtime_error("invalid memory data");m.push_back({Word(addr),Byte(val)});}return m;}
struct Totals {unsigned cases=0,failed=0;std::map<std::string,unsigned> differences;};
}
int main(int argc,char** argv){
 if(argc<2){std::cerr<<"usage: cp30_singlestep vectors.txt [details.csv]\n";return 2;}
 std::ifstream in(argv[1]);if(!in)throw std::runtime_error("reference file not found");
 std::ofstream details;if(argc>2){details.open(argv[2]);details<<"case,opcode,pass,fields,expected,actual\n";}
 Machine m;Machine::FlatBus flat;PortFixture ports;flat.context=&ports;flat.readPort=readPort;flat.writePort=writePort;m.setFlatTestBus(&flat);
 std::string line,opcode;unsigned total=0,passed=0,groups=0;std::map<std::string,Totals> byOpcode;std::map<std::string,unsigned> byField;
 while(std::getline(in,line)){
  if(line.empty())continue;std::istringstream ss(line);std::string tag;ss>>tag;
  if(tag=="SOURCE"){std::string sha;unsigned count;ss>>opcode>>sha>>count;if(!ss||sha.size()!=40||count!=1000||byOpcode.count(opcode))throw std::runtime_error("invalid source header");++groups;byOpcode[opcode]={};continue;}
  if(tag!="T"||opcode.empty())throw std::runtime_error("bad test record");std::string name;ss>>name;auto expectedCycles=number(ss);Values before{},after{};for(auto& x:before)x=number(ss);for(auto& x:after)x=number(ss);auto initial=memory(ss),expectedRam=memory(ss);ports={};auto n=number(ss);if(n>8)throw std::runtime_error("bad port count");for(unsigned j=0;j<n;++j){auto a=number(ss),v=number(ss),w=number(ss);if(a>65535||v>255||w>1)throw std::runtime_error("bad port transaction");ports.expected.push_back({Word(a),Byte(v),bool(w)});}std::string extra;if(ss>>extra)throw std::runtime_error("extra vector tokens");
  m.reset();flat.ram.fill(0);for(auto a:initial)flat.ram[a.first]=a.second;auto& cpu=const_cast<Z80&>(m.cpu());load(cpu,before);auto cycles=m.stepCpu();auto actual=snapshot(cpu);std::vector<std::string> differences;std::vector<std::string> exp,got;
  auto mismatch=[&](const std::string& field,unsigned a,unsigned b){if(a==b)return;differences.push_back(field);exp.push_back(std::to_string(a));got.push_back(std::to_string(b));++byOpcode[opcode].differences[field];++byField[field];};
  for(unsigned i=0;i<after.size();++i){
   mismatch(fields[i],after[i],actual[i]);}
  mismatch("cycles",expectedCycles,unsigned(cycles));mismatch("tstates",expectedCycles,unsigned(cpu.tstates));mismatch("fault",0,cpu.faulted);mismatch("halted",opcode=="76",cpu.halted);
  for(auto a:expectedRam)mismatch("ram",a.second,flat.ram[a.first]);
  mismatch("ports_count",ports.expected.size(),ports.observed.size());for(unsigned i=0;i<std::min(ports.expected.size(),ports.observed.size());++i){auto a=ports.expected[i],b=ports.observed[i];mismatch("port_addr",a.addr,b.addr);mismatch("port_value",a.val,b.val);mismatch("port_direction",a.write,b.write);}
  // Do not hide discrepancies. Include all mismatched fields and values.
  auto join=[](const std::vector<std::string>& a){std::string out;for(auto& x:a){if(!out.empty())out+=';';out+=x;}return out;};
  ++total;++byOpcode[opcode].cases;if(differences.empty())++passed;else ++byOpcode[opcode].failed;
  if(details)details<<name<<','<<opcode<<','<<(differences.empty()?"PASS":"FAIL")<<','<<join(differences)<<','<<join(exp)<<','<<join(got)<<'\n';
 }
 if(groups!=45||total!=2880)throw std::runtime_error("incomplete reference subset");
 for(auto& kv:byOpcode){auto& t=kv.second;std::cout<<kv.first<<' '<<t.cases-t.failed<<'/'<<t.cases;for(auto& f:t.differences)std::cout<<' '<<f.first<<'='<<f.second;std::cout<<'\n';}
 std::cout<<"SingleStepTests: "<<passed<<'/'<<total<<" cases, "<<groups<<" opcode forms; discrepancies:";for(auto& f:byField)std::cout<<' '<<f.first<<'='<<f.second;std::cout<<'\n';
 return passed==total?0:1;
}
