#pragma once
// Portable single-owner foreground loop. No device nodes or persistent paths.
// A parent supplies a verified snapshot and must acknowledge durable saves.
#include "raster.hpp"
#include "playback.hpp"
#include <iostream>
#include <sstream>
using namespace kotoba;
static string request(){
 string s;need(bool(getline(cin,s))&&s.size()<128,"transport closed");return s;
}
static void save(Engine&e,unsigned seq){
 sqlite3_int64 len=0;
 unique_ptr<unsigned char,decltype(&sqlite3_free)> b(sqlite3_serialize(e.db,"main",&len,0),sqlite3_free);
 need(bool(b)&&len>0&&len<=32*1024*1024,"snapshot size");
 cout<<"SAVE "<<seq<<" "<<len<<"\n";cout.write((char*)b.get(),len);cout.flush();
 need(cout.good()&&request()=="OK "+N(seq),"save unconfirmed; reopen last committed snapshot");
}
static void load(Engine&e,int len){
 need(len>0&&len<=32*1024*1024,"bad snapshot length");
 DB d(":memory:");configureStorage(d);
 unique_ptr<unsigned char,decltype(&sqlite3_free)> mem((unsigned char*)sqlite3_malloc(len),sqlite3_free);
 need(bool(mem)&&bool(cin.read((char*)mem.get(),len)),"short snapshot");
 need(sqlite3_deserialize(d.db,"main",mem.release(),len,len,SQLITE_DESERIALIZE_FREEONCLOSE|SQLITE_DESERIALIZE_READONLY)==SQLITE_OK,"snapshot unreadable");
 validateDB(d);need(d.one("PRAGMA user_version")=="2","migrate on verified host first");
 copyDB(d,e);configureStorage(e);validateDB(e);
}
