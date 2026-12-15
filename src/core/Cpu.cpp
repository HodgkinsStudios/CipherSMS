#include "ciphersms/Core.hpp"
#include <utility>

namespace ciphersms {
namespace {
constexpr Byte S=0x80,Z=0x40,Y=0x20,H=0x10,X=0x08,PV=0x04,N=0x02,C=0x01;
Byte parity(Byte v){v^=v>>4;v^=v>>2;v^=v>>1;return (v&1)?0:PV;}
Byte szp(Byte v){return (v&(S|Y|X))|(v?0:Z)|parity(v);}
Byte sz(Byte v){return (v&(S|Y|X))|(v?0:Z);}
struct Executor {
    Machine& m;Z80& c;
    int t=0,index=0;
    bool flagsWritten=false;
    void flags(Byte value){c.f=value;flagsWritten=true;}
    Byte carryXY()const{return Byte((c.a|(c.q?0:c.f))&(X|Y));}
    int deviceClocked=0; // cycles emitted before a memory or I/O bus action
    int fetchCycle=0; // sequential instruction-stream M-cycles, including prefixes
    // Port accesses occur after opcode/immediate fetch and the I/O cycle,
    // not at the beginning of the entire instruction. Clock the devices up
    // to that bus event, then the remaining cycles in Machine::stepCpu().
    void busAt(int when){
        if(when>deviceClocked){m.clockDevices(when-deviceClocked);deviceClocked=when;}
    }
    // Record the true 16-bit I/O address at the modeled bus phase. This is
    // deliberately opt-in, and does not alter exported C symbols or states.
    Byte portRead(Word address,int at){
        busAt(at);
        m.tracePortBus(address,false,c.tstates+std::uint64_t(deviceClocked));
        return m.readPort(address);
    }
    void portWrite(Word address,Byte value,int at){
        busAt(at);
        m.tracePortBus(address,true,c.tstates+std::uint64_t(deviceClocked));
        m.writePort(address,value);
    }
    bool displaced=false;
    Word effective=0;
    Byte readAt(Word adr,int when,Machine::MemoryBusKind kind=Machine::MemoryBusKind::Read){
        busAt(when);const Byte v=m.readMemory(adr);m.traceMemoryBus(adr,v,kind,c.tstates+std::uint64_t(deviceClocked));return v;
    }
    void writeAt(Word adr,Byte v,int when){
        busAt(when);m.writeMemory(adr,v);m.traceMemoryBus(adr,v,Machine::MemoryBusKind::Write,c.tstates+std::uint64_t(deviceClocked));
    }
    Word readWordAt(Word adr,int when){const Byte lo=readAt(adr,when);return Word(lo|(Word(readAt(Word(adr+1),when+3))<<8));}
    void writeWordAt(Word adr,Word v,int when){writeAt(adr,Byte(v),when);writeAt(Word(adr+1),Byte(v>>8),when+3);}
    Byte fetch(){fetchCycle+=3;return readAt(c.pc++,fetchCycle);}
    void refresh(Machine::RefreshKind kind,int when){
        busAt(when);m.traceRefresh(Word((Word(c.i)<<8)|c.r),kind,c.tstates+std::uint64_t(deviceClocked));
    }
    Byte opcode(){fetchCycle+=4;c.r=Byte((c.r&0x80)|((c.r+1)&0x7f));const Byte value=readAt(c.pc++,fetchCycle,Machine::MemoryBusKind::Opcode);refresh(Machine::RefreshKind::Opcode,fetchCycle);return value;}
    Word word(){const Byte lo=fetch();return static_cast<Word>(lo|(Word(fetch())<<8));}
    Word hl() const{return Word((Word(c.h)<<8)|c.l);}
    void setHL(Word v){c.h=Byte(v>>8);c.l=Byte(v);}
    Word& idx(){return index==1?c.ix:c.iy;}
    Word pair(int p){switch(p){case 0:return Word((Word(c.b)<<8)|c.c);case 1:return Word((Word(c.d)<<8)|c.e);case 2:return index?idx():hl();default:return c.sp;}}
    void setPair(int p,Word v){switch(p){case 0:c.b=Byte(v>>8);c.c=Byte(v);break;case 1:c.d=Byte(v>>8);c.e=Byte(v);break;case 2:if(index)idx()=v;else setHL(v);break;default:c.sp=v;break;}}
    Word memAddr(){
        if(!index)return hl();
        if(!displaced){effective=static_cast<Word>(idx()+static_cast<std::int8_t>(fetch()));displaced=true;c.wz=effective;}
        return effective;
    }
    Byte get(int n,int at=0){switch(n){
        case 0:return c.b;case 1:return c.c;case 2:return c.d;case 3:return c.e;
        case 4:return index?Byte(idx()>>8):c.h;
        case 5:return index?Byte(idx()):c.l;
        case 6:return readAt(memAddr(),at?at:t+(index?15:7));default:return c.a;
    }}
    void set(int n,Byte v,int at=0){switch(n){
        case 0:c.b=v;break;case 1:c.c=v;break;case 2:c.d=v;break;case 3:c.e=v;break;
        case 4:if(index)idx()=Word((Word(v)<<8)|(idx()&0xff));else c.h=v;break;
        case 5:if(index)idx()=Word((idx()&0xff00)|v);else c.l=v;break;
        case 6:writeAt(memAddr(),v,at?at:t+(index?15:7));break;default:c.a=v;break;
    }}
    void push(Word v,int at){writeAt(--c.sp,Byte(v>>8),at);writeAt(--c.sp,Byte(v),at+3);}
    Word pop(int at){const Byte lo=readAt(c.sp++,at);return Word(lo|(Word(readAt(c.sp++,at+3))<<8));}
    bool condition(int n)const{switch(n){case 0:return !(c.f&Z);case 1:return c.f&Z;case 2:return !(c.f&C);case 3:return c.f&C;case 4:return !(c.f&PV);case 5:return c.f&PV;case 6:return !(c.f&S);default:return c.f&S;}}
    void inc(int n){Byte old=get(n),v=Byte(old+1);set(n,v,t+(index?19:11));
        flags(Byte((c.f&C)|sz(v)|((old&15)==15?H:0)|(old==0x7f?PV:0)));
    }
    void dec(int n){Byte old=get(n),v=Byte(old-1);set(n,v,t+(index?19:11));
        flags(Byte((c.f&C)|sz(v)|N|((old&15)==0?H:0)|(old==0x80?PV:0)));
    }
    void alu(int op,Byte rhs){
        const Byte a=c.a; const int carry=(op==1||op==3)?(c.f&C):0;
        if(op<=1){const int total=int(a)+rhs+carry;const Byte v=Byte(total);
            flags(Byte(sz(v)|(((a&15)+(rhs&15)+carry)>15?H:0)|((~(a^rhs)&(a^v)&0x80)?PV:0)|(total>255?C:0)));c.a=v;
        }else if(op==2||op==3||op==7){const int total=int(a)-rhs-carry;const Byte v=Byte(total);
            flags(Byte(sz(v)|N|(((a^rhs^v)&0x10)?H:0)|(((a^rhs)&(a^v)&0x80)?PV:0)|(total<0?C:0)));
            if(op!=7)c.a=v;
            else flags(Byte((c.f&~(X|Y))|(rhs&(X|Y))));
        }else if(op==4){c.a=Byte(a&rhs);flags(Byte(szp(c.a)|H));
        }else if(op==5){c.a=Byte(a^rhs);flags(szp(c.a));
        }else {c.a=Byte(a|rhs);flags(szp(c.a));}
    }
    void addHL(Word rhs){const Word lhs=pair(2);c.wz=Word(lhs+1);const std::uint32_t z=std::uint32_t(lhs)+rhs;
        flags(Byte((c.f&(S|Z|PV))|(Byte(z>>8)&(X|Y))|(((lhs&0xfff)+(rhs&0xfff))>0xfff?H:0)|(z>0xffff?C:0)));
        setPair(2,Word(z));
    }
    void adcHL(Word rhs,bool sub){const Word a=hl();c.wz=Word(a+1);const int carry=c.f&C;const int out=sub?int(a)-rhs-carry:int(a)+rhs+carry;const Word v=Word(out);
        const bool h=sub?int(a&0xfff)-int(rhs&0xfff)-carry<0:(a&0xfff)+(rhs&0xfff)+carry>0xfff;
        const bool ov=sub?((a^rhs)&(a^v)&0x8000):((~(a^rhs))&(a^v)&0x8000);
        flags(Byte((v&0x8000?S:0)|(v==0?Z:0)|(Byte(v>>8)&(X|Y))|(h?H:0)|(ov?PV:0)|(sub?N:0)|(out<0||out>0xffff?C:0)));
        setHL(v);
    }
    void rotateA(int y){const Byte a=c.a,carry=Byte(c.f&C);Byte out=a;bool cy=false;
        if(y==0){cy=(a&0x80);out=Byte((a<<1)|(cy?1:0));}
        else if(y==1){cy=a&1;out=Byte((a>>1)|(cy?0x80:0));}
        else if(y==2){cy=a&0x80;out=Byte((a<<1)|carry);}
        else {cy=a&1;out=Byte((a>>1)|(carry?0x80:0));}
        c.a=out;flags(Byte((c.f&(S|Z|PV))|(out&(X|Y))|(cy?C:0)));
    }
    void daa(){
        const Byte old=c.a;int adjust=0;bool cy=c.f&C;
        // NMOS correction selection is independent of N, including invalid BCD.
        if((c.f&H)||(old&15)>9)adjust|=6;
        if(cy||old>0x99){adjust|=0x60;cy=true;}
        c.a=Byte((c.f&N)?old-adjust:old+adjust);
        flags(Byte((c.f&N)|szp(c.a)|((old^c.a)&0x10?H:0)|(cy?C:0)));
    }
    Byte transform(int y,Byte value){
        const int carry=c.f&C;bool cy=false;Byte result=value;
        switch(y){
            case 0:cy=value&0x80;result=Byte((value<<1)|(cy?1:0));break;
            case 1:cy=value&1;result=Byte((value>>1)|(cy?0x80:0));break;
            case 2:cy=value&0x80;result=Byte((value<<1)|carry);break;
            case 3:cy=value&1;result=Byte((value>>1)|(carry?0x80:0));break;
            case 4:cy=value&0x80;result=Byte(value<<1);break;
            case 5:cy=value&1;result=Byte((value>>1)|(value&0x80));break;
            case 6:cy=value&0x80;result=Byte((value<<1)|1);break; // undocumented SLL
            case 7:cy=value&1;result=Byte(value>>1);break;
        }
        flags(Byte(szp(result)|(cy?C:0)));return result;
    }
    void cb(Byte op,bool indexed=false){
        const int x=op>>6,y=(op>>3)&7,z=op&7;
        const Word adr=indexed?effective:memAddr();
        const Byte v=indexed?readAt(adr,t+15):get(z,t+11);
        if(x==0){const Byte result=transform(y,v);
            if(indexed){writeAt(adr,result,t+19);if(z!=6){int prev=index;index=0;set(z,result);index=prev;}}
            else set(z,result,t+15);
        }else if(x==1){const bool zero=(v&(1<<y))==0;
            flags(Byte((c.f&C)|H|(zero?(Z|PV):0)|(y==7&&!zero?S:0)|(((indexed||z==6)?Byte(c.wz>>8):v)&(X|Y))));
        }else {
            const Byte result=x==2?Byte(v&~(1<<y)):Byte(v|(1<<y));
            if(indexed){writeAt(adr,result,t+19);if(z!=6){int prev=index;index=0;set(z,result);index=prev;}}
            else set(z,result,t+15);
        }
        t+=indexed?(x==1?16:19):(z==6?(x==1?12:15):8);
    }
    // The Z80 undocumented F5 is sourced from bit 1 (not bit 5) of
    // the intermediate result for block transfer and block search ops.
    // The repeat iteration's extra five cycles expose PC bits 13/11.
    void repeatBlock(bool io=false,Byte data=0){
        c.pc=Word(c.pc-2);c.wz=Word(c.pc+1);t+=5;
        Byte f=Byte((c.f&~(X|Y))|(Byte(c.pc>>8)&(X|Y)));
        if(io){
            Byte b=c.b;bool carry=f&C;
            if(carry){
                bool negative=data&0x80;
                f=Byte((f&~H)|((negative?(b&15)==0:(b&15)==15)?H:0));
                b=Byte(b+(negative?-1:1));
            }
            f^=Byte(parity(Byte(b&7))^PV);
        }
        flags(f);
    }
    static Byte blockXY(Byte value){return Byte((value&0x08)|((value&0x02)<<4));}
    void ed(Byte op){
        const int x=op>>6,y=(op>>3)&7,z=op&7,p=y>>1,q=y&1;
        if(x==1){
            if(z==0){c.wz=Word(pair(0)+1);const Byte v=portRead(pair(0),t+12);if(y!=6)set(y,v);flags(Byte((c.f&C)|szp(v)));t+=12;return;}
            if(z==1){c.wz=Word(pair(0)+1);portWrite(pair(0),y==6?0:get(y),t+12);t+=12;return;}
            if(z==2){adcHL(pair(p),!q);t+=15;return;}
            if(z==3){Word a=word();c.wz=Word(a+1);if(q){Word v=readWordAt(a,t+17);setPair(p,v);}else{const Word v=pair(p);writeWordAt(a,v,t+17);}t+=20;return;}
            if(z==4){const Byte v=c.a;const int res=-int(v);c.a=Byte(res);flags(Byte(sz(c.a)|N|((v&15)?H:0)|(v==0x80?PV:0)|(v?C:0)));t+=8;return;}
            if(z==5){
                // RETN/RETI sample maskable IRQ eligibility before restoring
                // IFF1. An IFF mismatch inhibits acceptance at this boundary.
                // Reuse the existing serialized one-instruction inhibit.
                if(c.iff1!=c.iff2)c.eiDelay=2;
                c.pc=pop(t+11);c.wz=c.pc;c.iff1=c.iff2;t+=14;return;
            }
            if(z==6){c.interruptMode=Byte(y==0||y==1||y==4||y==5?0:y==2||y==6?1:2);t+=8;return;}
            if(z==7){
                if(y==0){c.i=c.a;t+=9;return;}if(y==1){c.r=c.a;t+=9;return;}
                if(y==2||y==3){c.a=y==2?c.i:c.r;flags(Byte((c.f&C)|sz(c.a)|(c.iff2?PV:0)));c.pvIrqWindow=true;t+=9;return;}
                if(y==4||y==5){c.wz=Word(hl()+1);const Byte v=readAt(hl(),t+11);const Byte a=c.a;
                    Byte newMem,newA;
                    if(y==4){newMem=Byte((a<<4)|(v>>4));newA=Byte((a&0xf0)|(v&0x0f));}
                    else{newMem=Byte((v<<4)|(a&0x0f));newA=Byte((a&0xf0)|(v>>4));}
                    writeAt(hl(),newMem,t+18);c.a=newA;flags(Byte((c.f&C)|szp(newA)));t+=18;return;
                }
            }
        }
        if(x==2 && y>=4 && z<=3){
            const bool decrement=(y&1),repeat=(y&2);
            const int delta=decrement?-1:1;
            const Word source=hl(),dest=pair(1);
            // INI/IND has no source-memory read. OUTI/OUTD performs the
            // memory read before its I/O cycle (M1=4, M2=5, M3=3, M4=4).
            Byte v=0;
            if(z!=2)v=readAt(source,t+(z==3?12:11));
            setHL(Word(source+delta));
            if(z==0){writeAt(dest,v,t+14);setPair(1,Word(dest+delta));
                const Word bc=Word(pair(0)-1);setPair(0,bc);
                flags(Byte((c.f&(S|Z|C))|(bc?PV:0)|(blockXY(Byte(c.a+v)))));
                t+=16;if(repeat && bc)repeatBlock();
            }else if(z==1){c.wz=Word(c.wz+delta);const Byte oldC=c.f&C;const int res=int(c.a)-v;const Byte diff=Byte(res);
                const Word bc=Word(pair(0)-1);setPair(0,bc);
                const Byte adjust=Byte(diff-(((c.a^v^diff)&0x10)?1:0));
                flags(Byte(oldC|(sz(diff)&~(X|Y))|N|((c.a^v^diff)&0x10?H:0)|(bc?PV:0)|blockXY(adjust)));
                t+=16;if(repeat && bc && diff)repeatBlock();
            }else if(z==2){
                // INI/IND samples BC before B is decremented: the port read
                // precedes the memory write and final counter decrement.
                // Zilog UM0080 INI/IND describes B on A8..A15 during the read.
                // M1=4, M2=5, I/O read=4, memory write=3. The
                // core convention commits a bus action at cycle end.
                c.wz=Word(pair(0)+delta);const Byte portVal=portRead(pair(0),t+13);
                writeAt(source,portVal,t+16);
                c.b=Byte(c.b-1);
                const unsigned sum=unsigned(portVal)+Byte(c.c+delta);
                const bool carry=sum>0xff;
                flags(Byte(sz(c.b)|(portVal&0x80?N:0)|(carry?(H|C):0)|
                         parity(Byte((sum&7)^c.b))));
                t+=16;if(repeat&&c.b)repeatBlock(true,portVal);
            }else{
                // OUTI/OUTD/OTIR/OTDR decrement B *before* presenting BC on
                // the I/O address bus (Zilog UM0080, OUTI/OTIR descriptions).
                // This is distinct from the order of the memory read at HL.
                c.b=Byte(c.b-1);
                c.wz=Word(pair(0)+delta);portWrite(pair(0),v,t+16);
                const unsigned sum=unsigned(v)+Byte(Word(source+delta));
                const bool carry=sum>0xff;
                flags(Byte(sz(c.b)|(v&0x80?N:0)|(carry?(H|C):0)|
                         parity(Byte((sum&7)^c.b))));
                t+=16;if(repeat&&c.b)repeatBlock(true,v);
            }
            return;
        }
        // ED x0 and unassigned ED opcodes are documented Z80 no-ops, 8 cycles.
        t+=8;
    }
    void base(Byte op){
        const int x=op>>6,y=(op>>3)&7,z=op&7,p=y>>1,q=y&1;
        const int prefix=index?4:0;
        if(x==0){
            if(z==0){
                if(y==0){t+=4;return;}
                if(y==1){std::swap(c.a,c.aAlt);std::swap(c.f,c.fAlt);t+=4;return;}
                if(y==2)++fetchCycle; // DJNZ extends its M1 by one T-state
                const std::int8_t d=static_cast<std::int8_t>(fetch());
                if(y==2){c.b=Byte(c.b-1);if(c.b){c.pc=Word(c.pc+d);c.wz=c.pc;t+=13;}else t+=8;return;}
                if(y==3||condition(y-4)){c.pc=Word(c.pc+d);c.wz=c.pc;t+=12;}else t+=7;
                return;
            }
            if(z==1){if(!q){setPair(p,word());t+=10;}else{addHL(pair(p));t+=11;}return;}
            if(z==2){
                if(y<4){const Word a=pair(y>>1);if(!q){c.wz=Word((Word(c.a)<<8)|Byte(a+1));writeAt(a,c.a,t+7);}else{c.wz=Word(a+1);c.a=readAt(a,t+7);}t+=7;return;}
                const Word a=word();
                if(y==4){c.wz=Word(a+1);const Word v=pair(2);writeWordAt(a,v,t+13);t+=16;return;}
                if(y==5){c.wz=Word(a+1);setPair(2,readWordAt(a,t+13));t+=16;return;}
                if(y==6){c.wz=Word((Word(c.a)<<8)|Byte(a+1));writeAt(a,c.a,t+13);t+=13;return;}
                c.wz=Word(a+1);c.a=readAt(a,t+13);t+=13;return;
            }
            if(z==3){setPair(p,Word(pair(p)+(q?-1:1)));t+=6;return;}
            if(z==4){inc(y);t+=y==6?(index?19:11):4;return;}
            if(z==5){dec(y);t+=y==6?(index?19:11):4;return;}
            if(z==6){
                if(y==6 && index){const Word a=memAddr();const Byte v=fetch();writeAt(a,v,t+15);t+=15;}
                else{const Byte v=fetch();set(y,v,t+10);t+=y==6?10:7;}
                return;
            }
            if(y<=3){rotateA(y);t+=4;return;}
            if(y==4)daa();
            if(y==5){c.a=~c.a;flags(Byte((c.f&(S|Z|PV|C))|H|N|(c.a&(X|Y))));}
            if(y==6)flags(Byte((c.f&(S|Z|PV))|carryXY()|C));
            if(y==7)flags(Byte((c.f&(S|Z|PV))|carryXY()|((c.f&C)?H:0)|((c.f&C)?0:C)));
            t+=4;return;
        }
        if(x==1){
            if(op==0x76){c.halted=true;t+=4;return;}
            // LD r,(IX+d) and LD (IX+d),r use actual H/L, not IXH/IXL.
            if(index && (y==6||z==6)){
                const Word adr=memAddr();
                if(y==6){const int prev=index;index=0;Byte v=get(z);index=prev;writeAt(adr,v,t+15);}
                else{const Byte v=readAt(adr,t+15);const int prev=index;index=0;set(y,v);index=prev;}
                t+=15;return;
            }
            set(y,get(z));t+=(y==6||z==6)?7:4;return;
        }
        if(x==2){alu(y,get(z));t+=(z==6?(index?15:7):4);return;}
        if(z==0){if(condition(y)){c.pc=pop(t+8);c.wz=c.pc;t+=11;}else t+=5;return;}
        if(z==1){
            if(!q){Word v=pop(t+7);if(p==3){c.a=Byte(v>>8);c.f=Byte(v);}else setPair(p,v);t+=10;return;}
            if(y==1){c.pc=pop(t+7);c.wz=c.pc;t+=10;return;}
            if(y==3){std::swap(c.b,c.bAlt);std::swap(c.c,c.cAlt);std::swap(c.d,c.dAlt);std::swap(c.e,c.eAlt);std::swap(c.h,c.hAlt);std::swap(c.l,c.lAlt);t+=4;return;}
            if(y==5){c.pc=pair(2);t+=4;return;}
            c.sp=pair(2);t+=6;return;
        }
        if(z==2){const Word a=word();c.wz=a;if(condition(y))c.pc=a;t+=10;return;}
        if(z==3){
            if(y==0){c.pc=word();c.wz=c.pc;t+=10;return;}
            if(y==1){cb(opcode());return;}
            if(y==2){const Byte port=fetch();c.wz=Word((Word(c.a)<<8)|Byte(port+1));portWrite(Word((Word(c.a)<<8)|port),c.a,t+11);t+=11;return;}
            if(y==3){const Byte port=fetch();const Word address=Word((Word(c.a)<<8)|port);c.wz=Word(address+1);c.a=portRead(address,t+11);t+=11;return;}
            if(y==4){const Word temp=pair(2);const Word val=readWordAt(c.sp,t+7);writeAt(Word(c.sp+1),Byte(temp>>8),t+14);writeAt(c.sp,Byte(temp),t+17);setPair(2,val);c.wz=val;t+=19;return;}
            if(y==5){const Word h=hl();setHL(pair(1));setPair(1,h);t+=4;return;}
            if(y==6){c.iff1=false;c.iff2=false;c.eiDelay=0;t+=4;return;}
            c.iff1=true;c.iff2=true;c.eiDelay=2;t+=4;return;
        }
        if(z==4){const Word a=word();c.wz=a;if(condition(y)){push(c.pc,t+14);c.pc=a;t+=17;}else t+=10;return;}
        if(z==5){
            if(!q){const Word v=p==3?Word((Word(c.a)<<8)|c.f):pair(p);push(v,t+8);t+=11;return;}
            if(y==1){const Word a=word();c.wz=a;push(c.pc,t+14);c.pc=a;t+=17;return;}
            // Prefixes DD, ED, FD handled by dispatch in run().
            c.faulted=true;t+=4;return;
        }
        if(z==6){alu(y,fetch());t+=7;return;}
        push(c.pc,t+8);c.pc=Word(y*8);c.wz=c.pc;t+=11;
        (void)prefix;
    }
    int run(){
        if(c.faulted)return -1;
        // NMOS LD A,I/R transient latch survives only until the next
        // instruction or interrupt. Only accepted maskable IRQ clears P/V.
        const bool priorPvWindow=c.pvIrqWindow;c.pvIrqWindow=false;
        if(c.nmiPending){
            // NMOS Z80 clears IFF1 only on NMI. IFF2 retains the original
            // interrupt-enable state even across a nested NMI.
            c.nmiPending=false;c.halted=false;c.iff1=false;
            // Both NMI and maskable interrupt acknowledge perform an M1
            // refresh cycle, incrementing only the low seven bits of R.
            c.r=Byte((c.r&0x80)|((c.r+1)&0x7f));
            refresh(Machine::RefreshKind::Nmi,5);push(c.pc,8);c.pc=0x66;c.wz=c.pc;c.q=false;t=11;c.tstates+=t;return t;
        }
        if(c.irqPending && c.iff1 && !c.eiDelay){
            if(priorPvWindow)c.f&=Byte(~PV);
            c.halted=false;c.iff1=false;c.iff2=false;
            c.r=Byte((c.r&0x80)|((c.r+1)&0x7f));
            refresh(Machine::RefreshKind::Irq,7);push(c.pc,10);
            // IM0 bus value assumed FFh (RST 38h). IM2 vector bus assumed FFh.
            if(c.interruptMode==2){const Word a=Word((Word(c.i)<<8)|0xff);c.pc=readWordAt(a,16);t=19;}
            else {c.pc=0x0038;t=13;}
            c.wz=c.pc;c.q=false;c.tstates+=t;return t;
        }
        if(c.halted){
            // HALT repeats four-T M1 cycles. The interrupt input must be
            // stable before the rising edge beginning the final T-state.
            // With integer device edges, an assertion coinciding with that
            // sampling edge is not eligible until the next M1.
            busAt(2);const bool sampledIrq=c.irqPending;
            c.r=Byte((c.r&0x80)|((c.r+1)&0x7f));
            (void)readAt(c.pc,4,Machine::MemoryBusKind::Opcode);
            refresh(Machine::RefreshKind::Halt,4);
            c.irqPending=sampledIrq;c.q=false;c.tstates+=4;return 4;
        }
        Byte op=opcode();int prefCount=0;
        while(op==0xdd||op==0xfd){index=op==0xdd?1:2;t+=4;c.q=false;
            // There is no architectural sixteen-prefix limit. Real Z80s
            // accept arbitrarily long DD/FD chains; retain a full-address-
            // space safety bound for pathological all-prefix memory images.
            if(++prefCount>65535){c.faulted=true;return -1;}
            op=opcode();
        }
        c.lastOpcode=op;
        if(op==0xcb){
            if(index){
                // DDCB/FDCB opcodes are fetched in a non-M1 cycle. R must
                // increment for the DD/FD and CB prefixes, but NOT the
                // final indexed CB opcode byte.
                effective=Word(idx()+static_cast<std::int8_t>(fetch()));
                displaced=true;c.wz=effective;cb(fetch(),true);
            }
            else cb(opcode());
        }else if(op==0xed){index=0;ed(opcode());}
        else base(op);
        c.q=flagsWritten;
        if(c.eiDelay)--c.eiDelay;
        c.tstates+=static_cast<unsigned>(t);
        return c.faulted?-1:t;
    }
};
}
int Machine::stepCpu(){
    if(paused_)return -1;
    Executor ex{*this,cpu_};
    const int elapsed=ex.run();
    if(elapsed>0)clockDevices(elapsed-ex.deviceClocked);
    return elapsed;
}
} // namespace ciphersms
