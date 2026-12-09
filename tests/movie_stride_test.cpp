/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>
using Decoder=void(*)(uint8_t*,uint8_t*,uint8_t*,size_t,size_t,size_t);
extern void UnVQ2_C4_4x4(uint8_t*,uint8_t*,uint8_t*,size_t,size_t,size_t);
extern void UnVQ2_C4_4x2(uint8_t*,uint8_t*,uint8_t*,size_t,size_t,size_t);
void Check(Decoder decode,int width,int height){
 std::vector<uint16_t> book(3*height*4),image(width*height+32,0x55aa);
 for(unsigned i=0;i<book.size();++i)book[i]=0x100+i;
 // Replicate three different codebook blocks across one block row.
 uint16_t commands[]={0x4000,0x0201,0,0};
 decode((uint8_t*)book.data(),(uint8_t*)commands,(uint8_t*)(image.data()+16),3,1,width);
 unsigned differences=0;
 for(int y=0;y<height;++y)for(int x=0;x<width;++x){
  uint16_t expected=x<12?book[(x/4)*height*4+y*4+x%4]:0x55aa;
  if(image[16+y*width+x]!=expected)++differences;
 }
 for(int i=0;i<16;++i)assert(image[i]==0x55aa&&image[image.size()-1-i]==0x55aa);
 std::printf("width=%d block=4x%d differing_pixels=%u\n",width,height,differences);
 std::fflush(stdout);assert(differences==0);
}
int main(){for(int w:{640,852,853,854,855,1280}){Check(UnVQ2_C4_4x4,w,4);Check(UnVQ2_C4_4x2,w,2);}}
