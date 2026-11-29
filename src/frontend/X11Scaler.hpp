#pragma once
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <cassert>

// Presentation only: no filtering, emulated pixel or emulated timing changes.
// XPutPixel remains the portable reference fallback for unusual XImage formats.
class X11Scaler {
    unsigned sw_=0,sh_=0;int dw_=0,dh_=0;
    std::vector<std::size_t> xs_,ys_;
    unsigned long rm_=0,gm_=0,bm_=0;
    bool masksValid_=false;
    std::array<unsigned long,256> r_{},g_{},b_{};
    static unsigned long channel(unsigned long mask,unsigned v){
        if(!mask)return 0;unsigned shift=0;while(!(mask&1)){mask>>=1;++shift;}
        return ((v*mask+127)/255)<<shift;
    }
    static bool nativeOrder(const XImage& image){
        const std::uint16_t one=1;unsigned char byte;std::memcpy(&byte,&one,1);
        return image.byte_order==(byte?LSBFirst:MSBFirst);
    }
    unsigned long packed(std::uint32_t p)const{return r_[(p>>16)&255]|g_[(p>>8)&255]|b_[p&255];}
public:
    void draw(XImage& image,const std::uint32_t* pixels,unsigned w,unsigned h){
        assert(pixels&&w&&h&&image.width>0&&image.height>0&&image.data);
        if(w!=sw_||h!=sh_||image.width!=dw_||image.height!=dh_){
            sw_=w;sh_=h;dw_=image.width;dh_=image.height;
            xs_.resize(dw_);ys_.resize(dh_);
            for(int x=0;x<dw_;++x)xs_[x]=std::size_t(x)*sw_/dw_;
            for(int y=0;y<dh_;++y)ys_[y]=(std::size_t(y)*sh_/dh_)*sw_;
        }
        if(!masksValid_||rm_!=image.red_mask||gm_!=image.green_mask||bm_!=image.blue_mask){
            rm_=image.red_mask;gm_=image.green_mask;bm_=image.blue_mask;masksValid_=true;
            for(unsigned v=0;v<256;++v){r_[v]=channel(rm_,v);g_[v]=channel(gm_,v);b_[v]=channel(bm_,v);}
        }
        const bool native=image.format==ZPixmap&&image.xoffset==0&&nativeOrder(image);
        const bool direct32=native&&image.bits_per_pixel==32&&std::size_t(image.bytes_per_line)>=4*std::size_t(dw_);
        const bool direct16=native&&image.bits_per_pixel==16&&std::size_t(image.bytes_per_line)>=2*std::size_t(dw_);
        const bool rgb888=rm_==0xff0000ul&&gm_==0x00ff00ul&&bm_==0x0000fful;
        // A repeated nearest-neighbour source row can be copied byte-for-byte.
        // Copy only pixel bytes, never overwrite the XImage padding.
        for(int y=0;y<dh_;++y){
            auto* dst=image.data+std::size_t(y)*image.bytes_per_line;
            const auto* src=pixels+ys_[y];
            if((direct32||direct16)&&y&&ys_[y]==ys_[y-1]){
                std::memcpy(dst,dst-image.bytes_per_line,std::size_t(dw_)*(direct32?4:2));continue;
            }
            if(direct32){
                if(rgb888){for(int x=0;x<dw_;++x){const auto p=src[xs_[x]]&0xffffffu;std::memcpy(dst+4*std::size_t(x),&p,4);}}
                else {for(int x=0;x<dw_;++x){const auto p=std::uint32_t(packed(src[xs_[x]]));std::memcpy(dst+4*std::size_t(x),&p,4);}}
            }else if(direct16){
                for(int x=0;x<dw_;++x){const auto p=std::uint16_t(packed(src[xs_[x]]));std::memcpy(dst+2*std::size_t(x),&p,2);}
            }else{
                for(int x=0;x<dw_;++x)XPutPixel(&image,x,y,packed(src[xs_[x]]));
            }
        }
    }
};
