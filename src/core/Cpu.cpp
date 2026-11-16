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
    int deviceClocked=0; // cycles emitted before a time-sensitive I/O bus action
    // Port accesses occur after opcode/immediate fetch and the I/O cycle,
    // not at the beginning of the entire instruction. Clock the devices up
    // to that bus event, then the remaining cycles in Machine::stepCpu().
    void portBusAt(int when){
        if(when>deviceClocked){m.clockDevices(when-deviceClocked);deviceClocked=when;}
    }
    // Record the true 16-bit I/O address at the modeled bus phase. This is
    // deliberately opt-in, and does not alter exported C symbols or states.
    Byte portRead(Word address,int at){
        portBusAt(at);
        m.tracePortBus(address,false,c.tstates+std::uint64_t(deviceClocked));
        return m.readPort(address);
    }
    void portWrite(Word address,Byte value,int at){
        portBusAt(at);
        m.tracePortBus(address,true,c.tstates+std::uint64_t(deviceClocked));
        m.writePort(address,value);
    }
    bool displaced=false;
    Word effective=0;
    Byte fetch(){const Byte v=m.readMemory(c.pc++);return v;}
    Byte opcode(){c.r=static_cast<Byte>((c.r&0x80)|((c.r+1)&0x7f));return fetch();}
    Word word(){const Byte lo=fetch();return static_cast<Word>(lo|(Word(fetch())<<8));}
    Word hl() const{return Word((Word(c.h)<<8)|c.l);}
    void setHL(Word v){c.h=Byte(v>>8);c.l=Byte(v);}
    Word& idx(){return index==1?c.ix:c.iy;}
    Word pair(int p){switch(p){case 0:return Word((Word(c.b)<<8)|c.c);case 1:return Word((Word(c.d)<<8)|c.e);case 2:return index?idx():hl();default:return c.sp;}}
    void setPair(int p,Word v){switch(p){case 0:c.b=Byte(v>>8);c.c=Byte(v);break;case 1:c.d=Byte(v>>8);c.e=Byte(v);break;case 2:if(index)idx()=v;else setHL(v);break;default:c.sp=v;break;}}
    Word memAddr(){
        if(!index)return hl();
        if(!displaced){effective=static_cast<Word>(idx()+static_cast<std::int8_t>(fetch()));displaced=true;}
        return effective;
    }
    Byte get(int n){switch(n){
        case 0:return c.b;case 1:return c.c;case 2:return c.d;case 3:return c.e;
        case 4:return index?Byte(idx()>>8):c.h;
        case 5:return index?Byte(idx()):c.l;
        case 6:return m.readMemory(memAddr());default:return c.a;
    }}
    void set(int n,Byte v){switch(n){
        case 0:c.b=v;break;case 1:c.c=v;break;case 2:c.d=v;break;case 3:c.e=v;break;
        case 4:if(index)idx()=Word((Word(v)<<8)|(idx()&0xff));else c.h=v;break;
        case 5:if(index)idx()=Word((idx()&0xff00)|v);else c.l=v;break;
        case 6:m.writeMemory(memAddr(),v);break;default:c.a=v;break;
    }}
    void push(Word v){m.writeMemory(--c.sp,Byte(v>>8));m.writeMemory(--c.sp,Byte(v));}
    Word pop(){const Byte lo=m.readMemory(c.sp++);return Word(lo|(Word(m.readMemory(c.sp++))<<8));}
    bool condition(int n)const{switch(n){case 0:return !(c.f&Z);case 1:return c.f&Z;case 2:return !(c.f&C);case 3:return c.f&C;case 4:return !(c.f&PV);case 5:return c.f&PV;case 6:return !(c.f&S);default:return c.f&S;}}
    void inc(int n){Byte old=get(n),v=Byte(old+1);set(n,v);
        c.f=Byte((c.f&C)|sz(v)|((old&15)==15?H:0)|(old==0x7f?PV:0));
    }
    void dec(int n){Byte old=get(n),v=Byte(old-1);set(n,v);
        c.f=Byte((c.f&C)|sz(v)|N|((old&15)==0?H:0)|(old==0x80?PV:0));
    }
    void alu(int op,Byte rhs){
        const Byte a=c.a; const int carry=(op==1||op==3)?(c.f&C):0;
        if(op<=1){const int total=int(a)+rhs+carry;const Byte v=Byte(total);
            c.f=Byte(sz(v)|(((a&15)+(rhs&15)+carry)>15?H:0)|((~(a^rhs)&(a^v)&0x80)?PV:0)|(total>255?C:0));c.a=v;
        }else if(op==2||op==3||op==7){const int total=int(a)-rhs-carry;const Byte v=Byte(total);
            c.f=Byte(sz(v)|N|(((a^rhs^v)&0x10)?H:0)|(((a^rhs)&(a^v)&0x80)?PV:0)|(total<0?C:0));
            if(op!=7)c.a=v;
            else c.f=Byte((c.f&~(X|Y))|(rhs&(X|Y)));
        }else if(op==4){c.a=Byte(a&rhs);c.f=Byte(szp(c.a)|H);
        }else if(op==5){c.a=Byte(a^rhs);c.f=szp(c.a);
        }else {c.a=Byte(a|rhs);c.f=szp(c.a);}
    }
    void addHL(Word rhs){const Word lhs=pair(2);const std::uint32_t z=std::uint32_t(lhs)+rhs;
        c.f=Byte((c.f&(S|Z|PV))|(Byte(z>>8)&(X|Y))|(((lhs&0xfff)+(rhs&0xfff))>0xfff?H:0)|(z>0xffff?C:0));
        setPair(2,Word(z));
    }
    void adcHL(Word rhs,bool sub){const Word a=hl();const int carry=c.f&C;const int out=sub?int(a)-rhs-carry:int(a)+rhs+carry;const Word v=Word(out);
        const bool h=sub?int(a&0xfff)-int(rhs&0xfff)-carry<0:(a&0xfff)+(rhs&0xfff)+carry>0xfff;
        const bool ov=sub?((a^rhs)&(a^v)&0x8000):((~(a^rhs))&(a^v)&0x8000);
        c.f=Byte((v&0x8000?S:0)|(v==0?Z:0)|(Byte(v>>8)&(X|Y))|(h?H:0)|(ov?PV:0)|(sub?N:0)|(out<0||out>0xffff?C:0));
        setHL(v);
    }
    void rotateA(int y){const Byte a=c.a,carry=Byte(c.f&C);Byte out=a;bool cy=false;
        if(y==0){cy=(a&0x80);out=Byte((a<<1)|(cy?1:0));}
        else if(y==1){cy=a&1;out=Byte((a>>1)|(cy?0x80:0));}
        else if(y==2){cy=a&0x80;out=Byte((a<<1)|carry);}
        else {cy=a&1;out=Byte((a>>1)|(carry?0x80:0));}
        c.a=out;c.f=Byte((c.f&(S|Z|PV))|(out&(X|Y))|(cy?C:0));
    }
    void daa(){
        const Byte old=c.a;int adjust=0;bool cy=c.f&C;
        if((c.f&H)||(!(c.f&N)&&(old&15)>9))adjust|=6;
        if(cy||(!(c.f&N)&&old>0x99)){adjust|=0x60;cy=true;}
        c.a=Byte((c.f&N)?old-adjust:old+adjust);
        c.f=Byte((c.f&N)|szp(c.a)|((old^c.a)&0x10?H:0)|(cy?C:0));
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
        c.f=Byte(szp(result)|(cy?C:0));return result;
    }
    void cb(Byte op,bool indexed=false){
        const int x=op>>6,y=(op>>3)&7,z=op&7;
        const Word adr=indexed?effective:memAddr();
        const Byte v=indexed?m.readMemory(adr):get(z);
        if(x==0){const Byte result=transform(y,v);
            if(indexed){m.writeMemory(adr,result);if(z!=6){int prev=index;index=0;set(z,result);index=prev;}}
            else set(z,result);
        }else if(x==1){const bool zero=(v&(1<<y))==0;
            c.f=Byte((c.f&C)|H|(zero?(Z|PV):0)|(y==7&&!zero?S:0)|((indexed?Byte(adr>>8):v)&(X|Y)));
        }else {
            const Byte result=x==2?Byte(v&~(1<<y)):Byte(v|(1<<y));
            if(indexed){m.writeMemory(adr,result);if(z!=6){int prev=index;index=0;set(z,result);index=prev;}}
            else set(z,result);
        }
        t+=indexed?(x==1?16:19):(z==6?(x==1?12:15):8);
    }
    // The Z80 undocumented F5 is sourced from bit 1 (not bit 5) of
    // the intermediate result for block transfer and block search ops.
    static Byte blockXY(Byte value){return Byte((value&0x08)|((value&0x02)<<4));}
    void ed(Byte op){
        const int x=op>>6,y=(op>>3)&7,z=op&7,p=y>>1,q=y&1;
        if(x==1){
            if(z==0){const Byte v=portRead(pair(0),t+12);if(y!=6)set(y,v);c.f=Byte((c.f&C)|szp(v));t+=12;return;}
            if(z==1){portWrite(pair(0),y==6?0:get(y),t+12);t+=12;return;}
            if(z==2){adcHL(pair(p),!q);t+=15;return;}
            if(z==3){Word a=word();if(q){Word v=Word(m.readMemory(a)|(Word(m.readMemory(Word(a+1)))<<8));setPair(p,v);}else{const Word v=pair(p);m.writeMemory(a,Byte(v));m.writeMemory(Word(a+1),Byte(v>>8));}t+=20;return;}
            if(z==4){const Byte v=c.a;const int res=-int(v);c.a=Byte(res);c.f=Byte(sz(c.a)|N|((v&15)?H:0)|(v==0x80?PV:0)|(v?C:0));t+=8;return;}
            if(z==5){c.pc=pop();c.iff1=c.iff2;t+=14;return;}
            if(z==6){c.interruptMode=Byte(y==0||y==1||y==4||y==5?0:y==2||y==6?1:2);t+=8;return;}
            if(z==7){
                if(y==0){c.i=c.a;t+=9;return;}if(y==1){c.r=c.a;t+=9;return;}
                if(y==2||y==3){c.a=y==2?c.i:c.r;c.f=Byte((c.f&C)|sz(c.a)|(c.iff2?PV:0));t+=9;return;}
                if(y==4||y==5){const Byte v=m.readMemory(hl());const Byte a=c.a;
                    Byte newMem,newA;
                    if(y==4){newMem=Byte((a<<4)|(v>>4));newA=Byte((a&0xf0)|(v&0x0f));}
                    else{newMem=Byte((v<<4)|(a&0x0f));newA=Byte((a&0xf0)|(v>>4));}
                    m.writeMemory(hl(),newMem);c.a=newA;c.f=Byte((c.f&C)|szp(newA));t+=18;return;
                }
            }
        }
        if(x==2 && y>=4 && z<=3){
            const bool decrement=(y&1),repeat=(y&2);
            const int delta=decrement?-1:1;
            const Word source=hl(),dest=pair(1);Byte v=m.readMemory(source);
            setHL(Word(source+delta));
            if(z==0){m.writeMemory(dest,v);setPair(1,Word(dest+delta));
                const Word bc=Word(pair(0)-1);setPair(0,bc);
                c.f=Byte((c.f&(S|Z|C))|(bc?PV:0)|(blockXY(Byte(c.a+v))));
                t+=16;if(repeat && bc){c.pc=Word(c.pc-2);t+=5;}
            }else if(z==1){const Byte oldC=c.f&C;const int res=int(c.a)-v;const Byte diff=Byte(res);
                const Word bc=Word(pair(0)-1);setPair(0,bc);
                const Byte adjust=Byte(diff-(((c.a^v^diff)&0x10)?1:0));
                c.f=Byte(oldC|(sz(diff)&~(X|Y))|N|((c.a^v^diff)&0x10?H:0)|(bc?PV:0)|blockXY(adjust));
                t+=16;if(repeat && bc && diff){c.pc=Word(c.pc-2);t+=5;}
            }else if(z==2){
                // INI/IND samples BC before B is decremented: the port read
                // precedes the memory write and final counter decrement.
                // Zilog UM0080 INI/IND describes B on A8..A15 during the read.
                const Byte portVal=portRead(pair(0),t+12);
                m.writeMemory(source,portVal);
                c.b=Byte(c.b-1);
                const unsigned sum=unsigned(portVal)+Byte(c.c+delta);
                const bool carry=sum>0xff;
                c.f=Byte(sz(c.b)|(portVal&0x80?N:0)|(carry?(H|C):0)|
                         parity(Byte((sum&7)^c.b)));
                t+=16;if(repeat&&c.b){c.pc=Word(c.pc-2);t+=5;}
            }else{
                // OUTI/OUTD/OTIR/OTDR decrement B *before* presenting BC on
                // the I/O address bus (Zilog UM0080, OUTI/OTIR descriptions).
                // This is distinct from the order of the memory read at HL.
                c.b=Byte(c.b-1);
                portWrite(pair(0),v,t+12);
                const unsigned sum=unsigned(v)+Byte(Word(source+delta));
                const bool carry=sum>0xff;
                c.f=Byte(sz(c.b)|(v&0x80?N:0)|(carry?(H|C):0)|
                         parity(Byte((sum&7)^c.b)));
                t+=16;if(repeat&&c.b){c.pc=Word(c.pc-2);t+=5;}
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
                const std::int8_t d=static_cast<std::int8_t>(fetch());
                if(y==2){c.b=Byte(c.b-1);if(c.b){c.pc=Word(c.pc+d);t+=13;}else t+=8;return;}
                if(y==3||condition(y-4)){c.pc=Word(c.pc+d);t+=12;}else t+=7;
                return;
            }
            if(z==1){if(!q){setPair(p,word());t+=10;}else{addHL(pair(p));t+=11;}return;}
            if(z==2){
                if(y<4){const Word a=pair(y>>1);if(!q)m.writeMemory(a,c.a);else c.a=m.readMemory(a);t+=7;return;}
                const Word a=word();
                if(y==4){const Word v=pair(2);m.writeMemory(a,Byte(v));m.writeMemory(Word(a+1),Byte(v>>8));t+=16;return;}
                if(y==5){setPair(2,Word(m.readMemory(a)|(Word(m.readMemory(Word(a+1)))<<8)));t+=16;return;}
                if(y==6){m.writeMemory(a,c.a);t+=13;return;}
                c.a=m.readMemory(a);t+=13;return;
            }
            if(z==3){setPair(p,Word(pair(p)+(q?-1:1)));t+=6;return;}
            if(z==4){inc(y);t+=y==6?(index?19:11):4;return;}
            if(z==5){dec(y);t+=y==6?(index?19:11):4;return;}
            if(z==6){
                if(y==6 && index){const Word a=memAddr();m.writeMemory(a,fetch());t+=15;}
                else{const Byte v=fetch();set(y,v);t+=y==6?10:7;}
                return;
            }
            if(y<=3){rotateA(y);t+=4;return;}
            if(y==4)daa();
            if(y==5){c.a=~c.a;c.f=Byte((c.f&(S|Z|PV|C))|H|N|(c.a&(X|Y)));}
            if(y==6)c.f=Byte((c.f&(S|Z|PV))|(c.a&(X|Y))|C);
            if(y==7)c.f=Byte((c.f&(S|Z|PV))|(c.a&(X|Y))|((c.f&C)?H:0)|((c.f&C)?0:C));
            t+=4;return;
        }
        if(x==1){
            if(op==0x76){c.halted=true;t+=4;return;}
            // LD r,(IX+d) and LD (IX+d),r use actual H/L, not IXH/IXL.
            if(index && (y==6||z==6)){
                const Word adr=memAddr();
                if(y==6){const int prev=index;index=0;Byte v=get(z);index=prev;m.writeMemory(adr,v);}
                else{const Byte v=m.readMemory(adr);const int prev=index;index=0;set(y,v);index=prev;}
                t+=15;return;
            }
            set(y,get(z));t+=(y==6||z==6)?7:4;return;
        }
        if(x==2){alu(y,get(z));t+=(z==6?(index?15:7):4);return;}
        if(z==0){if(condition(y)){c.pc=pop();t+=11;}else t+=5;return;}
        if(z==1){
            if(!q){Word v=pop();if(p==3){c.a=Byte(v>>8);c.f=Byte(v);}else setPair(p,v);t+=10;return;}
            if(y==1){c.pc=pop();t+=10;return;}
            if(y==3){std::swap(c.b,c.bAlt);std::swap(c.c,c.cAlt);std::swap(c.d,c.dAlt);std::swap(c.e,c.eAlt);std::swap(c.h,c.hAlt);std::swap(c.l,c.lAlt);t+=4;return;}
            if(y==5){c.pc=pair(2);t+=4;return;}
            c.sp=pair(2);t+=6;return;
        }
        if(z==2){const Word a=word();if(condition(y))c.pc=a;t+=10;return;}
        if(z==3){
            if(y==0){c.pc=word();t+=10;return;}
            if(y==1){cb(opcode());return;}
            if(y==2){const Byte port=fetch();portWrite(Word((Word(c.a)<<8)|port),c.a,t+11);t+=11;return;}
            if(y==3){const Byte port=fetch();c.a=portRead(Word((Word(c.a)<<8)|port),t+11);t+=11;return;}
            if(y==4){const Word temp=pair(2);const Word val=Word(m.readMemory(c.sp)|(Word(m.readMemory(Word(c.sp+1)))<<8));m.writeMemory(c.sp,Byte(temp));m.writeMemory(Word(c.sp+1),Byte(temp>>8));setPair(2,val);t+=19;return;}
            if(y==5){const Word h=hl();setHL(pair(1));setPair(1,h);t+=4;return;}
            if(y==6){c.iff1=false;c.iff2=false;c.eiDelay=0;t+=4;return;}
            c.iff1=true;c.iff2=true;c.eiDelay=2;t+=4;return;
        }
        if(z==4){const Word a=word();if(condition(y)){push(c.pc);c.pc=a;t+=17;}else t+=10;return;}
        if(z==5){
            if(!q){const Word v=p==3?Word((Word(c.a)<<8)|c.f):pair(p);push(v);t+=11;return;}
            if(y==1){const Word a=word();push(c.pc);c.pc=a;t+=17;return;}
            // Prefixes DD, ED, FD handled by dispatch in run().
            c.faulted=true;t+=4;return;
        }
        if(z==6){alu(y,fetch());t+=7;return;}
        push(c.pc);c.pc=Word(y*8);t+=11;
        (void)prefix;
    }
    int run(){
        if(c.faulted)return -1;
        if(c.nmiPending){
            c.nmiPending=false;c.halted=false;c.iff2=c.iff1;c.iff1=false;
            // Both NMI and maskable interrupt acknowledge perform an M1
            // refresh cycle, incrementing only the low seven bits of R.
            c.r=Byte((c.r&0x80)|((c.r+1)&0x7f));
            push(c.pc);c.pc=0x66;t=11;c.tstates+=t;return t;
        }
        if(c.irqPending && c.iff1 && !c.eiDelay){
            c.halted=false;c.iff1=false;c.iff2=false;
            c.r=Byte((c.r&0x80)|((c.r+1)&0x7f));
            push(c.pc);
            // IM0 bus value assumed FFh (RST 38h). IM2 vector bus assumed FFh.
            if(c.interruptMode==2){const Word a=Word((Word(c.i)<<8)|0xff);c.pc=Word(m.readMemory(a)|(Word(m.readMemory(Word(a+1)))<<8));t=19;}
            else {c.pc=0x0038;t=13;}
            c.tstates+=t;return t;
        }
        if(c.halted){c.r=Byte((c.r&0x80)|((c.r+1)&0x7f));c.tstates+=4;return 4;}
        Byte op=opcode();int prefCount=0;
        while(op==0xdd||op==0xfd){index=op==0xdd?1:2;t+=4;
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
                displaced=true;cb(fetch(),true);
            }
            else cb(opcode());
        }else if(op==0xed){index=0;ed(opcode());}
        else base(op);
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
