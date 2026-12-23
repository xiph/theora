/********************************************************************
 * THIS FILE IS PART OF THE OggTheora SOFTWARE CODEC SOURCE CODE.
 * USE, DISTRIBUTION AND REPRODUCTION OF THIS LIBRARY SOURCE IS
 * GOVERNED BY A BSD-STYLE SOURCE LICENSE INCLUDED WITH THIS SOURCE
 * IN 'COPYING'. PLEASE READ THESE TERMS BEFORE DISTRIBUTING.
 ********************************************************************/

/*Regression test: th_encode_ctl(TH_ENCCTL_SET_HUFFMAN_CODES) must
  reject code tables whose longest code is 32 bits (or which contain
  a 0-bit/negative length) with TH_EINVAL, without signed overflow
  or an out-of-range shift in oc_huff_codes_pack().  A full code
  with 32 tokens can have a maximum length of at most 31 bits, so a
  32-bit table is invalid, but validating it must not invoke UB.*/

#include <string.h>
#include <theora/theoraenc.h>

#include "tests.h"

static th_huff_code codes[TH_NHUFFMAN_TABLES][TH_NDCT_TOKENS];

/*Fill every table with the degenerate full code of lengths
  1,2,...,30,31,31 (patterns 0, 10, 110, ..., 111...10, 111...11).*/
static void fill_valid(void){
  int t;
  int i;
  for(t=0;t<TH_NHUFFMAN_TABLES;t++){
    for(i=0;i<30;i++){
      codes[t][i].nbits=i+1;
      codes[t][i].pattern=i==0?0:(((ogg_uint32_t)1<<i)-1)<<1;
    }
    codes[t][30].nbits=31;
    codes[t][30].pattern=0x7FFFFFFEu;
    codes[t][31].nbits=31;
    codes[t][31].pattern=0x7FFFFFFFu;
  }
}

int main(void){
  th_info ti;
  th_enc_ctx *enc;
  int ret;

  th_info_init(&ti);
  ti.frame_width=16;
  ti.frame_height=16;
  ti.pic_width=16;
  ti.pic_height=16;
  ti.fps_numerator=1;
  ti.fps_denominator=1;
  ti.aspect_numerator=1;
  ti.aspect_denominator=1;
  ti.pixel_fmt=TH_PF_420;
  ti.quality=16;
  enc=th_encode_alloc(&ti);
  if(enc==NULL)FAIL("th_encode_alloc returned a null pointer");

  INFO("+ Valid 31-bit-maximum Huffman tables are accepted");
  fill_valid();
  ret=th_encode_ctl(enc,TH_ENCCTL_SET_HUFFMAN_CODES,codes,sizeof(codes));
  if(ret!=0)FAIL("valid Huffman tables were rejected");

  INFO("+ 32-bit-maximum Huffman tables are rejected, not UB");
  fill_valid();
  codes[0][31].nbits=32;
  codes[0][31].pattern=0xFFFFFFFEu;
  ret=th_encode_ctl(enc,TH_ENCCTL_SET_HUFFMAN_CODES,codes,sizeof(codes));
  if(ret!=TH_EINVAL)FAIL("32-bit Huffman table was not rejected");

  INFO("+ 0-bit code alongside a 32-bit code is rejected, not UB");
  fill_valid();
  codes[0][0].nbits=0;
  codes[0][31].nbits=32;
  codes[0][31].pattern=0xFFFFFFFEu;
  ret=th_encode_ctl(enc,TH_ENCCTL_SET_HUFFMAN_CODES,codes,sizeof(codes));
  if(ret!=TH_EINVAL)FAIL("0-bit Huffman code was not rejected");

  INFO("+ Negative code length is rejected, not UB");
  fill_valid();
  codes[0][0].nbits=-1;
  ret=th_encode_ctl(enc,TH_ENCCTL_SET_HUFFMAN_CODES,codes,sizeof(codes));
  if(ret!=TH_EINVAL)FAIL("negative Huffman code length was not rejected");

  th_encode_free(enc);
  th_info_clear(&ti);
  INFO("ok");
  return 0;
}
