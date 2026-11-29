#include "X11Scaler.hpp"
#include <cassert>
#include <iostream>
#include <random>
#include <tuple>
#include <vector>
#include <chrono>
#include <string>
static unsigned long channel(unsigned long mask,unsigned v){if(!mask)return 0;unsigned shift=0;while(!(mask&1)){mask>>=1;++shift;}return ((v*mask+127)/255)<<shift;}
static void reference(XImage& image,const std::uint32_t* p,unsigned w,unsigned h){
    for(int y=0;y<image.height;++y)for(int x=0;x<image.width;++x){
        const auto c=p[(std::size_t(y)*h/image.height)*w+std::size_t(x)*w/image.width];
        XPutPixel(&image,x,y,channel(image.red_mask,(c>>16)&255)|channel(image.green_mask,(c>>8)&255)|channel(image.blue_mask,c&255));
    }
}
static XImage make(int w,int h,int bpp,int depth,int order,unsigned long r,unsigned long g,unsigned long b,std::vector<char>& data){
    XImage image{};image.width=w;image.height=h;image.format=ZPixmap;image.byte_order=order;image.bitmap_unit=32;image.bitmap_bit_order=order;image.bitmap_pad=32;image.depth=depth;image.bytes_per_line=((w*bpp+31)/32)*4;image.bits_per_pixel=bpp;image.red_mask=r;image.green_mask=g;image.blue_mask=b;data.assign(std::size_t(image.bytes_per_line)*h,0x35);image.data=data.data();assert(XInitImage(&image));return image;
}
int main(int argc,char** argv){
    X11Scaler scaler;std::mt19937 rng(0x4040);unsigned cases=0;
    for(int order:{LSBFirst,MSBFirst})for(int bpp:{16,24,32})for(bool reverse:{false,true}){
        unsigned long r=bpp==16?0xf800:0xff0000,g=bpp==16?0x7e0:0xff00,b=bpp==16?0x1f:0xff;if(reverse)std::swap(r,b);
        for(auto [w,h,dw,dh]:std::vector<std::tuple<int,int,int,int>>{{256,192,768,576},{256,240,777,701},{256,224,129,113},{13,17,1,1},{13,17,19,23},{7,5,19,23}}){
            std::vector<std::uint32_t> p(std::size_t(w)*h);for(auto& x:p)x=rng();
            std::vector<char> a,buff;auto old=make(dw,dh,bpp,bpp==16?16:24,order,r,g,b,a);auto opt=make(dw,dh,bpp,bpp==16?16:24,order,r,g,b,buff);
            reference(old,p.data(),w,h);scaler.draw(opt,p.data(),w,h);assert(a==buff);++cases;
        }
    }
    std::cout<<"CP040 "<<cases<<" exact XImage layout/scale comparisons PASS\n";
    if(argc!=2||std::string(argv[1])!="--benchmark")return 0;
    using Clock=std::chrono::steady_clock;
    for(int bpp:{32,16}){
        std::vector<std::uint32_t> p(256*192);for(auto& x:p)x=rng();std::vector<char> a,b;
        const unsigned long r=bpp==16?0xf800:0xff0000,g=bpp==16?0x7e0:0xff00,bl=bpp==16?0x1f:0xff;
        auto old=make(768,576,bpp,bpp==16?16:24,LSBFirst,r,g,bl,a);auto opt=make(768,576,bpp,bpp==16?16:24,LSBFirst,r,g,bl,b);
        auto start=Clock::now();for(int i=0;i<200;++i)reference(old,p.data(),256,192);auto mid=Clock::now();for(int i=0;i<200;++i)scaler.draw(opt,p.data(),256,192);auto end=Clock::now();assert(a==b);
        std::cout<<bpp<<"bpp old_ms "<<std::chrono::duration<double,std::milli>(mid-start).count()/200<<" new_ms "<<std::chrono::duration<double,std::milli>(end-mid).count()/200<<"\n";
    }
}
