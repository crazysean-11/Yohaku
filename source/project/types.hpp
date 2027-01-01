#pragma once
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <ctime>
#include <fstream>
#include <functional>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#include <fcntl.h>
#include <unistd.h>
namespace kotoba {
using namespace std;
using Row=vector<string>;
using Rows=vector<Row>;
inline void need(bool ok,const string&msg){if(!ok)throw runtime_error(msg);}
inline int num(const string&s){
 int n=0;auto r=from_chars(s.data(),s.data()+s.size(),n);
 need(!s.empty() && r.ec==errc{} && r.ptr==s.data()+s.size(),"数字无效");return n;
}
inline Row split(const string&s,char sep){
 Row a;size_t prev=0;
 for(;;){auto k=s.find(sep,prev);a.push_back(s.substr(prev,k-prev));if(k==string::npos)return a;prev=k+1;}
}
inline string joined(const Row&v){string s;for(auto&x:v){if(!s.empty())s+=",";s+=x;}return s;}
inline string N(long long i){return to_string(i);}
// UTC epoch -> JST, subtract 04:00. No dependency on system time zone or DST.
inline int day(long long t){return int((t+5*3600)/86400);}
inline string jst(long long t){time_t v=t+32400;tm m{};gmtime_r(&v,&m);char b[48];strftime(b,sizeof b,"%Y-%m-%d  %H:%M",&m);return b;}
}
