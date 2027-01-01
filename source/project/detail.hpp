#pragma once
#include "library.hpp"
namespace kotoba {
inline string posText(const string&id,const string&pos){
 return (id=="6831"||id=="3518"||id=="5769"||pos.empty())?"词性待核":pos;
}
inline string pitchText(const string&s){
 if(s.empty()||s=="待核")return "音调待核";
 return (s.find('/')==string::npos?"音调 ":"候选音调 ")+s;
}
// Break long text by Unicode scalar boundaries, keeping both halves accessible.
inline Row chunks(const string&s,size_t count){
 Row parts;size_t from=0,n=0;
 for(size_t i=0;i<s.size();i++){
  if((s[i]&0xc0)==0x80)continue;
  if(n==count){parts.push_back(s.substr(from,i-from));from=i;n=0;}
  n++;
 }
 parts.push_back(s.substr(from));return parts;
}
struct Detail {
 Rows words,pairs;
 size_t sense=0,example=0,part=0;
 Row jp,kana,meta,meaning,sentence,translation;
 size_t pages=1;
 void select(Library&lib,size_t i){
  sense=i;example=0;auto&w=words.at(i);
  pairs=lib.examples(w[0]);if(pairs.empty())pairs.push_back({"暂无例句",""});
  jp=chunks(w[1],14);kana=chunks(w[2],18);
  meta=chunks(pitchText(w[3])+"    ·    "+posText(w[0],w[4]),22);
  meaning=chunks(w[5].empty()?"释义待核":w[5],32);
  show(0);
 }
 void show(size_t i){
  example=i;part=0;auto&r=pairs.at(i);
  sentence=chunks(r[0],40);translation=chunks(r[1],44);
  pages=max({jp.size(),kana.size(),meta.size(),meaning.size(),sentence.size(),translation.size()});
 }
 void open(Library&lib,const string&id){words=lib.senses(id);select(lib,0);}
 string text(const Row&r)const{return part<r.size()?r[part]:"";}
};
}
