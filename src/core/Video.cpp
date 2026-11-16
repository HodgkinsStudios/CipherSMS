#include "ciphersms/Core.hpp"
#include <array>
#include <algorithm>

namespace ciphersms {
namespace {
// 6-bit SMS palette: two bits per RGB component.
std::uint32_t rgb(Byte value){
    return 0xff000000u | (std::uint32_t((value&3)*85)<<16) |
           (std::uint32_t(((value>>2)&3)*85)<<8) | std::uint32_t(((value>>4)&3)*85);
}
Byte patternPixel(const std::array<Byte,0x4000>& vram,int tile,int row,int col){
    const int offset=((tile&0x1ff)*32+(row&7)*4)&0x3fff;
    const int shift=7-(col&7);
    return Byte(((vram[offset]>>shift)&1)|(((vram[(offset+1)&0x3fff]>>shift)&1)<<1)|
      (((vram[(offset+2)&0x3fff]>>shift)&1)<<2)|(((vram[(offset+3)&0x3fff]>>shift)&1)<<3));
}
}
// RGB222 approximation of the fixed Master System legacy VDP palette.
// TMS9918A legacy modes ignore CRAM and use this immutable palette.
constexpr std::array<Byte,16> legacyPalette{{
    0x00,0x00,0x08,0x0c,0x10,0x30,0x01,0x3c,
    0x02,0x03,0x05,0x0f,0x04,0x33,0x15,0x3f
}};
int Vdp::activeHeight() const {
    if(!(regs[0]&0x04))return Height;
    // M4 + M2 + M1, and M4 + M2 + M3 on SMS2-family VDPs.
    const bool m2=(regs[0]&0x02)!=0;
    if(!m2)return Height;
    if((regs[1]&0x18)==0x10)return 224;
    if((regs[1]&0x18)==0x08)return 240;
    return Height;
}
bool Vdp::irqAsserted() const{
    return (lineIrqPending && (regs[0]&0x10)) || ((status&0x80) && (regs[1]&0x20));
}
Byte Vdp::verticalCounter(int totalLines) const {
    // 192-line V counter has discontinuities in vblank. Exact intra-line latch pending.
    const int h=activeHeight();
    // Discontinuities depend on PAL/NTSC and the active height.
    if(totalLines==313){
        if(h==240)return Byte(scanline<=0x10a?scanline:scanline-0x39);
        if(h==224)return Byte(scanline<=0x102?scanline:scanline-0x39);
        return Byte(scanline<=0xf2?scanline:scanline-0x39);
    }
    if(h==224)return Byte(scanline<=0xea?scanline:scanline-6);
    if(h==240)return Byte(scanline); // Invalid NTSC 240 output is provisional.
    return Byte(scanline<=0xda?scanline:scanline-6);
}
Byte Vdp::horizontalCounter() const {
    // Approximate H-counter; light-gun latch and phase-correct counter pending.
    // A 342-dot line has 171 H counts. Sequence: F4..FF, 00..93, E9..F3.
    const int position=std::clamp(scanlineCycles*171/228,0,170);
    if(position<12)return Byte(0xF4+position);
    if(position<160)return Byte(position-12);
    return Byte(0xE9+position-160);
}
// The VDP pixel shifters run during the line rather than only at its end.
// Approximate the SMS visible region as CPU cycles 32..202 (342 VDP dots
// across 228 Z80 T-states). This event scheduler gives software polling the
// collision flag a meaningful within-line transition and does not add v1
// save-state fields. The exact first-pixel/dot phase needs real SMS traces.
namespace {
int spritePixelCycle(int x){return 32+(x*2)/3;}
}
bool Vdp::spriteOverflowAt(int y) const {
    if(y<0||y>=activeHeight() || !(regs[0]&0x04))return false;
    const unsigned sat=((regs[5]&0x7e)<<7)&0x3fff;
    const int size=((regs[1]&2)?16:8)*((regs[1]&1)?2:1);
    int found=0;
    for(int n=0;n<64;++n){
        const Byte syraw=vram[(sat+n)&0x3fff];
        if(activeHeight()==Height && syraw==0xd0)break;
        int sy=int(syraw)+1;if(sy>=240)sy-=256;
        if(y>=sy&&y<sy+size && ++found>8)return true;
    }
    return false;
}
void Vdp::prepareSpriteLine(int y){
    spriteCandidateCount=0;
    spriteCandidatesValid=true;
    if(y<0||y>=activeHeight() || !(regs[0]&0x04))return;
    const unsigned sat=((regs[5]&0x7e)<<7)&0x3fff;
    const int baseHeight=(regs[1]&0x02)?16:8;
    const int zoom=(regs[1]&0x01)?2:1;
    const int height=baseHeight*zoom;
    for(int n=0;n<64;++n){
        const Byte syraw=vram[(sat+n)&0x3fff];
        if(activeHeight()==Height && syraw==0xd0)break;
        int sy=int(syraw)+1;if(sy>=240)sy-=256;
        if(y<sy || y>=sy+height)continue;
        if(spriteCandidateCount==8){status|=0x40;break;}
        spriteCandidates[spriteCandidateCount++]={Byte(n),Byte((y-sy)/zoom)};
    }
}
// Fetch once per tile, not once per pixel. A tile's VRAM pattern bits and
// name-table attributes are already in the shifter when its pixels emerge;
// subsequent CPU writes therefore cannot change the remaining pixels of that
// fetched tile. The fetch phase is currently the FIRST visible pixel of a
// source tile (not a verified hardware bus dot). CRAM is *not* frozen here.
void Vdp::fetchBackgroundTile(int y,int x){
    const int scrollX=(regs[0]&0x40 && y<16)?0:latchedHScroll;
    const int sx=(x-scrollX)&255;
    const int tileColumn=sx>>3;
    if(backgroundFetch.valid && backgroundFetch.line==y &&
       backgroundFetch.tileColumn==tileColumn)return;
    backgroundFetch.valid=true;
    backgroundFetch.line=y;
    backgroundFetch.tileColumn=tileColumn;
    // Vertical-scroll lock applies to background tile columns 24..31,
    // not simply screen pixels 192..255. With fine X scroll those columns
    // begin at pixel 192 + fineScroll, per the Mode 4 tile pipeline.
    const int scrollY=(regs[0]&0x80 && x>=192+(scrollX&7))?0:latchedVScroll;
    const int sy=(y+scrollY)%((activeHeight()==Height)?224:256);
    const unsigned base=(activeHeight()==Height)
        ? ((unsigned(regs[2]&0x0e)<<10)&0x3fff)
        : (((unsigned(regs[2]&0x0c)<<10)+0x700)&0x3fff);
    const unsigned ent=(base+((sy>>3)*32+tileColumn)*2)&0x3fff;
    const unsigned entry=vram[ent]|(unsigned(vram[(ent+1)&0x3fff])<<8);
    const int row=(entry&0x400)?7-(sy&7):(sy&7);
    const int tile=entry&0x1ff;
    for(int px=0;px<8;++px){
        const int col=(entry&0x200)?7-px:px;
        backgroundFetch.pixels[px]=patternPixel(vram,tile,row,col);
    }
    backgroundFetch.priority=(entry&0x1000)!=0;
    backgroundFetch.palette=(entry&0x0800)?16:0;
}
void Vdp::renderMode4Pixel(int y,int x,
    const std::array<SpriteLineEntry,8>& selected,int selectedCount){
    if(y<0||y>=activeHeight()||x<0||x>=Width)return;
    const Byte backdropIndex=Byte(0x10|(regs[7]&15));
    const auto backdrop=rgb(cram[backdropIndex]);
    auto& result=framebuffer[y*Width+x];
    result=backdrop;
    if(!(regs[1]&0x40))return;
    fetchBackgroundTile(y,x);
    const int scrollX=(regs[0]&0x40 && y<16)?0:latchedHScroll;
    const int sx=(x-scrollX)&255;
    const bool fineBlank=(scrollX&7) && x<(scrollX&7);
    const Byte background=fineBlank?0:backgroundFetch.pixels[sx&7];
    const bool backgroundPriority=background && backgroundFetch.priority;
    result=rgb(cram[fineBlank||!background?backdropIndex:backgroundFetch.palette+background]);
    const int zoom=(regs[1]&1)?2:1;
    bool occupied=false,drawn=false;
    for(int n=0;n<selectedCount;++n){
        const auto& sp=selected[n];
        const int sourceX=x-sp.xStart;
        if(sourceX<0||sourceX>=8*zoom)continue;
        const Byte color=sp.pixels[sourceX/zoom];
        if(!color)continue;
        // The first eight masked pixels do not generate sprite collisions.
        if(occupied && (!(regs[0]&0x20) || x>=8))status|=0x20;
        occupied=true;
        if(!drawn && !backgroundPriority)result=rgb(cram[16+color]);
        drawn=true;
    }
    if((regs[0]&0x20) && x<8)result=backdrop;
}
void Vdp::clock(int cpuCycles,int totalLines){
    // An I/O port status read can happen partway through a scanline.
    // Emit sprite collision flags at their modeled pixel positions rather
    // than waiting for the entire raster line to finish rendering.
    int remaining=cpuCycles;
    while(remaining>0){
        const int start=scanlineCycles;
        const int step=std::min(remaining,228-start);
        const int end=start+step;
        // At reset and v1-state restore, reconstruct the un-serialized SAT
        // candidate list. At normal line boundaries it was prefetched one
        // line earlier; writes to SAT Y midline do not alter that list.
        if(!spriteCandidatesValid)prepareSpriteLine(scanline);
        // Draw only pixels whose shifter positions have been crossed by
        // this CPU interval. Register, CRAM and VRAM changes now affect only
        // subsequent dots of Mode 4, without extra serialized state.
        if(scanline<activeHeight() && (regs[0]&4) && end>=32 && start<203){
            // SAT Y membership/row is latched from the preceding line.
            // X and pattern index remain slice-fetched (true hardware fetch
            // phase is not yet represented). No repeated 64-entry Y search.
            std::array<SpriteLineEntry,8> selected{};
            const int selectedCount=spriteCandidateCount;
            const unsigned sat=((regs[5]&0x7e)<<7)&0x3fff;
            const int baseHeight=(regs[1]&2)?16:8;
            for(int j=0;j<selectedCount;++j){
                const int n=spriteCandidates[j].index;
                const int xStart=int(vram[(sat+0x80+n*2)&0x3fff])-((regs[0]&8)?8:0);
                int tile=(vram[(sat+0x81+n*2)&0x3fff]|((regs[6]&4)?0x100:0));
                if(baseHeight==16)tile&=~1;
                auto& entry=selected[j];
                entry.xStart=xStart;
                entry.tile=tile;
                entry.dy=int(spriteCandidates[j].row);
                // Capture all bitplanes for the current CPU clock interval,
                // avoiding repeat VRAM reads for every output pixel. X/tile
                // attributes remain live on the display line (SAT only
                // buffers sprite membership on the preceding scanline).
                for(int px=0;px<8;++px)
                    entry.pixels[px]=patternPixel(vram,tile+(entry.dy>>3),entry.dy&7,px);
            }
            const int first=std::max(0,((start-32)*3)/2-3);
            const int last=std::min(Width-1,((end-32)*3)/2+3);
            for(int x=first;x<=last;++x){
                const int at=spritePixelCycle(x);
                if(at>start && at<=end)renderMode4Pixel(scanline,x,selected,selectedCount);
            }
        }
        scanlineCycles=end;
        remaining-=step;
        if(scanlineCycles<228)continue;
        scanlineCycles=0;
        backgroundFetch.valid=false;
        const int visible=activeHeight();
        if(scanline<visible && !(regs[0]&4))renderLegacyScanline(scanline);
        if(scanline<=visible){
            if(lineCounter==0){lineIrqPending=true;lineCounter=regs[10];}
            else --lineCounter;
        }else lineCounter=regs[10];
        ++scanline;
        if(scanline==visible+1)status|=0x80;
        if(scanline>=totalLines){scanline=0;lineCounter=regs[10];++frames;latchedVScroll=regs[9];}
        // SAT Y search is performed for the upcoming scanline, not again
        // whenever the CPU advances a few cycles or modifies VRAM.
        prepareSpriteLine(scanline);
        latchedHScroll=regs[8];
    }
}
void Vdp::renderScanline(int y){
    if(y<0||y>=activeHeight())return;
    if(!(regs[0]&0x04)){renderLegacyScanline(y);return;}
    renderMode4Pixels(y,true); // Direct test/render interface keeps status.
}
void Vdp::renderMode4Pixels(int y,bool latchStatus){
    if(y<0||y>=activeHeight())return;
    const Byte backdropIndex=Byte(0x10|(regs[7]&15));
    const std::uint32_t backdrop=rgb(cram[backdropIndex]);
    auto* dst=framebuffer.data()+y*Width;
    // Display blanking gates the pixel shifters, but not the Mode 4 sprite
    // attribute search. The ninth-sprite overflow flag can still be raised
    // while the display is disabled; collision cannot (no opaque pixels are
    // being shifted to the display). No serialized state is added.
    const bool displayEnabled=(regs[1]&0x40)!=0;
    if(!displayEnabled)std::fill(dst,dst+Width,backdrop);
    std::array<bool,Width> foreground{};
    // SMS2 224/240-line modes relocate the name table to x700/x1700/x2700/x3700.
    // Normal 192-line mode retains the 0x800-aligned table address.
    const unsigned base=(activeHeight()==Height)
        ? ((unsigned(regs[2]&0x0e)<<10)&0x3fff)
        : (((unsigned(regs[2]&0x0c)<<10)+0x700)&0x3fff);
    // Standard mode wraps 28 name-table rows; extended mode uses 32.
    const int nameHeight=(activeHeight()==Height)?224:256;
    if(displayEnabled)for(int x=0;x<Width;++x){
        const int scrollX=(regs[0]&0x40 && y<16)?0:latchedHScroll;
        const int scrollY=(regs[0]&0x80 && x>=192+(scrollX&7))?0:latchedVScroll;
        const int sx=(x-scrollX)&255;
        const int sy=(y+scrollY)%nameHeight;
        const unsigned ent=(base+((sy>>3)*32+(sx>>3))*2)&0x3fff;
        const unsigned entry=vram[ent]|(unsigned(vram[(ent+1)&0x3fff])<<8);
        const int col=(entry&0x200)?7-(sx&7):(sx&7);
        const int row=(entry&0x400)?7-(sy&7):(sy&7);
        // SMS does not wrap the off-left fine-scroll pixels into the display.
        // Their background is the overscan color; sprites can still appear.
        const bool fineBlank=(scrollX&7) && x<(scrollX&7);
        const Byte pixel=fineBlank?0:patternPixel(vram,entry&0x1ff,row,col);
        foreground[x]=(pixel!=0) && ((entry&0x1000)!=0);
        const int palette=(entry&0x0800)?16:0;
        // Index zero is the backdrop; fine-scroll blanking must not expose a tile.
        dst[x]=rgb(cram[fineBlank||!pixel?backdropIndex:palette+pixel]);
    }
    // Sprite order: first sprite has priority; a ninth sprite on a line triggers overflow.
    // Collision is evaluated for nontransparent sprite pixels regardless of BG priority.
    const unsigned sat=((regs[5]&0x7e)<<7)&0x3fff;
    const int baseHeight=(regs[1]&0x02)?16:8;
    const int zoom=(regs[1]&0x01)?2:1;
    const int height=baseHeight*zoom;
    std::array<bool,Width> spriteOccupied{};
    std::array<bool,Width> spriteRendered{};
    int onLine=0;
    for(int n=0;n<64;++n){
        const Byte syraw=vram[(sat+n)&0x3fff];
        if(activeHeight()==Height && syraw==0xd0)break; // 192-line terminator only.
        int sy=int(syraw)+1;
        if(sy>=240)sy-=256;
        if(y<sy||y>=sy+height)continue;
        if(++onLine>8){if(latchStatus)status|=0x40;break;}
        if(!displayEnabled)continue;
        const int xraw=vram[(sat+0x80+n*2)&0x3fff];
        const Byte tileRaw=vram[(sat+0x81+n*2)&0x3fff];
        const int xstart=xraw-((regs[0]&0x08)?8:0);
        int tile=(tileRaw|((regs[6]&0x04)?0x100:0));
        if(baseHeight==16)tile&=~1;
        const int dy=(y-sy)/zoom;
        for(int j=0;j<8*zoom;++j){
            const int x=xstart+j;
            if(x<0||x>=Width)continue;
            const Byte pixel=patternPixel(vram,tile+(dy>>3),dy&7,j/zoom);
            if(!pixel)continue;
            if(spriteOccupied[x] && latchStatus && (!(regs[0]&0x20) || x>=8))status|=0x20;
            spriteOccupied[x]=true;
            if(!spriteRendered[x]&&!foreground[x])dst[x]=rgb(cram[16+pixel]);
            spriteRendered[x]=true;
        }
    }
    if(regs[0]&0x20)std::fill(dst,dst+8,backdrop);
}
void Vdp::renderLegacyScanline(int y){
    if(y<0 || y>=Height)return;
    auto* dst=framebuffer.data()+y*Width;
    const Byte backdropIndex=regs[7]&15;
    const auto palette=[&](unsigned c){return rgb(legacyPalette[(c&15)?(c&15):backdropIndex]);};
    const std::uint32_t backdrop=palette(backdropIndex);
    std::fill(dst,dst+Width,backdrop);
    if(!(regs[1]&0x40))return;
    const bool text=(regs[1]&0x10)!=0;
    const bool graphicII=(regs[0]&0x02)!=0;
    const bool multicolor=(regs[1]&0x08)!=0;
    const unsigned nameBase=(unsigned(regs[2]&0x0f)<<10)&0x3fff;
    const unsigned patternBase=(unsigned(regs[4]&7)<<11)&0x3fff;
    const unsigned colorBase=(unsigned(regs[3])<<6)&0x3fff;
    for(int x=0;x<Width;++x){
        if(text&&(x<8||x>=248))continue;
        const int sx=text?x-8:x;
        const int col=sx/(text?6:8);
        const int row=y/8;
        const unsigned tile=vram[(nameBase+row*(text?40:32)+col)&0x3fff];
        const int py=y&7;
        unsigned patternAddress=(patternBase+tile*8+py)&0x3fff;
        Byte fg=regs[7]>>4,bg=regs[7]&15;
        if(text){
            const Byte bits=vram[patternAddress];
            dst[x]=palette((bits&(0x80>>(sx%6)))?fg:bg);
            continue;
        }
        if(graphicII){
            // Graphics II selects separate pattern/color thirds for each 64-line band.
            const unsigned band=unsigned(y/64)*0x800;
            patternAddress=(unsigned(regs[4]&4)*0x800+band+tile*8+py)&0x3fff;
            const unsigned ca=(unsigned(regs[3]&0x80)*64+band+tile*8+py)&0x3fff;
            const Byte color=vram[ca];fg=color>>4;bg=color&15;
        }else if(multicolor){
            const Byte color=vram[(patternBase+tile*8+((y/4)&7))&0x3fff];
            dst[x]=palette((sx&7)<4?(color>>4):(color&15));
            continue;
        }else{
            const Byte color=vram[(colorBase+(tile>>3))&0x3fff];fg=color>>4;bg=color&15;
        }
        const Byte bits=vram[patternAddress];
        dst[x]=palette((bits&(0x80>>(sx&7)))?fg:bg);
    }
    if(text)return; // Text mode has no sprites.
    // TMS9918A-compatible sprite format: 32 entries, maximum four per scanline.
    const unsigned sat=(unsigned(regs[5]&0x7f)<<7)&0x3fff;
    const unsigned spritePatterns=(unsigned(regs[6]&7)<<11)&0x3fff;
    const int size=(regs[1]&0x02)?16:8;
    const int zoom=(regs[1]&0x01)?2:1;
    std::array<bool,Width> occupied{};
    int accepted=0;
    for(int n=0;n<32;++n){
        const unsigned sa=(sat+n*4)&0x3fff;
        const Byte syraw=vram[sa];
        if(syraw==0xd0)break;
        int sy=int(syraw)+1;if(sy>=240)sy-=256;
        if(y<sy||y>=sy+size*zoom)continue;
        if(++accepted>4){
            // In legacy modes only, status bits 0-4 identify the first
            // unrendered (fifth) sprite. The field is undefined in Mode 4.
            if(!(status&0x40))status=Byte((status&0xe0)|(n&0x1f));
            status|=0x40;
            break;
        }
        const Byte xraw=vram[(sa+1)&0x3fff];
        const Byte tile=vram[(sa+2)&0x3fff];
        const Byte attribute=vram[(sa+3)&0x3fff];
        const Byte color=attribute&15;
        if(!color)continue;
        const int startX=int(xraw)-((attribute&0x80)?32:0);
        const int dy=(y-sy)/zoom;
        const unsigned tileBase=(size==16?(tile&0xfc):tile);
        for(int j=0;j<size*zoom;++j){
            const int x=startX+j;if(x<0||x>=Width)continue;
            const int px=j/zoom;
            const unsigned offset=(spritePatterns+(tileBase+((dy>>3)*2)+(px>>3))*8+(dy&7))&0x3fff;
            if(!(vram[offset]&(0x80>>(px&7))))continue;
            if(occupied[x]){
                if(!(regs[0]&0x20) || x>=8)status|=0x20;
                continue;
            }
            occupied[x]=true;dst[x]=palette(color);
        }
    }
}
}
