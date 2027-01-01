#pragma once
#include "ink.hpp"
#include <map>
#include <cstring>
namespace kotoba {
struct Raster {
 std::map<unsigned,std::array<unsigned char,3200>> font;
 explicit Raster(const string&path){
  ifstream in(path,ios::binary);need(in.good(),"font unavailable");
  while(in.peek()!=EOF){
   unsigned a=in.get(),b=in.get();unsigned c=a+256*b;
   need(b<256&&c>=32&&!font.count(c)&&font.size()<8192,"invalid glyph index");
   need(bool(in.read((char*)font[c].data(),3200)),"truncated glyph");
  }
  need(font.count('?')!=0,"empty font");
 }
 int missing=0,overflow=0,minUsed=100;
 std::map<unsigned,vector<unsigned char>> scaled;
 // Exact pixel-area averaging from an 80 by 80 4-bit mask, with a mild
 // ink boost for small strokes. Keep only a bounded working set.
 const vector<unsigned char>& bitmap(unsigned c,int s){
  unsigned key=c*128+s;
  auto it=scaled.find(key);if(it!=scaled.end())return it->second;
  if(scaled.size()>=512)scaled.clear();
  const auto&g=font.at(c);auto& out=scaled[key];out.resize(s*s);
  for(int j=0;j<s;j++)for(int i=0;i<s;i++){
   int x0=i*80,x1=x0+80,y0=j*80,y1=y0+80,total=0;
   for(int y=y0/s;y*s<y1;y++)for(int x=x0/s;x*s<x1;x++){
    int a=g[y*40+x/2],v=x%2?a&15:a>>4;
    total+=v*(min(x1,(x+1)*s)-max(x0,x*s))*(min(y1,(y+1)*s)-max(y0,y*s));
   }
   int a=(total*17+3200)/6400;
   out[j*s+i]=min(255,(a*(s<=32?138:112)+50)/100);
  }
  return out;
 }
 GrayPanel::Pixels paint(const Paper&p){
  GrayPanel::Pixels buf(480000,255);
  for(auto &v:p.items){
   if(v.size<0)continue;
   need(v.x>=0&&v.y>=0&&v.w>0&&v.h>0&&v.x+v.w<=600&&v.y+v.h<=800,"bad bounds");
   auto pixel=[&](int x,int y,int gray){
    if(x>=0&&x<v.w&&y>=0&&y<v.h)buf[(v.y+y)*600+v.x+x]=gray;
   };
   bool button=!v.cmd.empty();
   if(button||!v.size)for(int y=0;y<v.h;y++)for(int x=0;x<v.w;x++)
    if(v.ink||!v.size||x<2||y<2||x>=v.w-2||y>=v.h-2)pixel(x,y,0);
   if(!v.size||v.text.empty())continue;
   vector<unsigned> chars;
   for(size_t i=0;i<v.text.size();){
    unsigned c=(unsigned char)v.text[i++];
    int n=c<128?0:c<224?1:c<240?2:3;
    if(n)c&=127>>(n+1);
    while(n--){need(i<v.text.size()&&(v.text[i]&192)==128,"utf8");c=c*64+(v.text[i++]&63);}
    if(!font.count(c)){missing++;c='?';}chars.push_back(c);
   }
   int pad=button?9:2,limit=v.w-2*pad,s=v.size;
   auto width=[&](unsigned c){return c<128?(s*3+4)/5:s;};
   vector<vector<unsigned>> lines;
   vector<int> sizes;
   for(;;s--){
    lines={{}};sizes={0};
    for(auto c:chars){
     if(sizes.back()+width(c)>limit){lines.push_back({});sizes.push_back(0);}
     lines.back().push_back(c);sizes.back()+=width(c);
    }
    if((int)lines.size()*(s+2)<=v.h-2)break;
    if(s<=12){overflow++;break;}
   }
   minUsed=min(minUsed,s);int y=(v.h-int(lines.size())*(s+2))/2;
   for(size_t l=0;l<lines.size();l++,y+=s+2){
    int x=v.left?pad:(v.w-sizes[l])/2;
    for(auto c:lines[l]){
     const auto &glyph=bitmap(c,s);int w=width(c);
     for(int j=0;j<s;j++)for(int i=0;i<w;i++){
      int a=glyph[j*s+i+(s-w)/2];
      pixel(x+i,y+j,v.ink?a:255-a);
     }
     x+=w;
    }
   }
  }
  return buf;
 }
};
}

