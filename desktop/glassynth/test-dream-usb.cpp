// SPDX-License-Identifier: GPL-3.0-only
#include "DreamUsbProtocol.h"
#include <fstream>
#include <iterator>
#include <utility>
#include <iostream>
using namespace dreamusb;
#include "DreamUsbFixtures.h"
Bytes hex(const std::string& s){Bytes b;for(size_t i=0;i<s.size();i+=2)b.push_back(uint8_t(std::stoul(s.substr(i,2),nullptr,16)));return b;}
Bytes load(const std::string& p){std::ifstream f(p,std::ios::binary);return Bytes(std::istreambuf_iterator<char>(f),{});}
int main(int argc,char** argv){
 try{
  require(argc==2,"Usage: module-dir");Modules m;
  const std::array<const char*,10> names{"bowed-pad","bowed-harmonic","velvet-reed","broken-glass","deep-resonance","vintage-poly","bowed-freeze","bowed-chorus","bowed-delay","bowed-reverb"};
  for(int i=0;i<10;++i)m[i]=load(std::string(argv[1])+"/"+names[i]+".llfx");
  for(auto& row:fixtures){auto v=row.first;auto b=hex(row.second);
   require(encode(v,"TEST",m)==b,"Native encoder differs from JS reference");require(decode(b,m)==v,"Native decoder differs from reference");b[60]^=1;bool rejected=false;try{decode(b,m);}catch(...){rejected=true;}require(rejected,"Bad CRC accepted");}
  // Response framing: ignore stale token, bad checksum; reject device errors.
  Bytes h{33,1,2,3,4,0,0},body=h;body.push_back(0);append(body,{9,255,1});Bytes raw{0,0x59,0x49,uint8_t(body.size()),0,0};append(raw,body);raw.push_back(uint8_t(~std::accumulate(body.begin(),body.end(),0u)));
  Bytes got;require(reply(pack(raw,8,7),h,got)&&got==Bytes({9,255,1}),"Response parsing");auto stale=h;stale[1]^=1;require(!reply(pack(raw,8,7),stale,got),"Stale reply accepted");raw.back()^=1;require(!reply(pack(raw,8,7),h,got),"Bad frame checksum accepted");
  // Native transfer is limited to LLP6 validation or saved slot write.
  auto file=hex(fixtures[0].second);Bytes recorded;int commits=0;transfer([&](uint8_t op,uint16_t pos,const Bytes& data){if(op==1)require(pos==1260&&data==Bytes({0,0}),"Begin");else if(op==2){require(pos==recorded.size(),"Chunk order");append(recorded,data);}else{require(op==53&&recorded==file&&data.empty(),"Validate commit");++commits;}return Bytes{};},file,53);
  require(commits==1,"Duplicate commit");
  // Exercise actual module directory pagination and resource chunks. Each
  // resource transfer has its own token, stable through every chunk.
  int transactions=0;bool corrupt=false;
  Exchange catalog=[&](uint8_t op,uint16_t pos,const Bytes&){require(op==5&&pos<=10,"Catalog request");Bytes b;for(size_t i=pos;i<std::min<size_t>(10,pos+4);++i){Bytes row(33);set(row,0,ids[i]);set(row,4,get(m[i],16));set(row,8,uint32_t(100+i));append(b,row);}return b;};
  auto factory=[&]()->Exchange{++transactions;return [&,chosen=-1,offset=size_t(0)](uint8_t op,uint16_t pos,const Bytes& key) mutable {
      require(op==44&&key.size()==9&&key[0]==0&&pos==offset,"Resource transaction order");
      auto id=get(key,1);auto it=std::find(ids.begin(),ids.end(),id);require(it!=ids.end(),"Resource ID");int i=int(it-ids.begin());
      if(chosen<0)chosen=i;
      require(chosen==i&&get(key,5)==unsigned(100+i),"Resource token/generation mismatch");
      auto& image=m[i];Bytes b(2);set(b,0,uint32_t(image.size()),2);auto end=std::min(image.size(),offset+128);b.insert(b.end(),image.begin()+offset,image.begin()+end);offset=end;
      if(corrupt&&pos==0)b[2]^=1;
      return b;
  };};
  verify(catalog,factory,fixtures[0].first,m);require(transactions==5,"Five module transactions");
  corrupt=true;bool bad=false;try{verify(catalog,factory,fixtures[0].first,m);}catch(...){bad=true;}require(bad,"Corrupt module accepted");
  int stateCalls=0;bool changed=false;
  Exchange dir=[&](uint8_t op,uint16_t pos,const Bytes& req){if(op==35){Bytes b(117);set(b,0,42+(changed&&stateCalls++>0));set(b,4,123);return b;}require(op==37&&pos==256&&get(req,0)==42,"Directory request");Bytes b(37);b[0]=40;b[1]=0;b[2]='X';b[19]=1;return b;};
  auto listing=directory(dir);require(listing.bank==123&&listing.names[0]==std::optional<std::string>("X")&&listing.names[1].has_value()&&listing.names[1]->empty()&&!listing.names[39],"Directory mismatch");
  changed=true;bad=false;try{directory(dir);}catch(...){bad=true;}require(bad,"Stale directory accepted");
  auto downloaded=read([&](uint8_t op,uint16_t slot,const Bytes& req){require(op==33&&slot==7&&get(req,0)==123,"Read request");auto at=get(req,4,2);return Bytes(file.begin()+at,file.begin()+std::min<size_t>(file.size(),at+128));},7,123);require(downloaded==file,"Native chunk read");

  Bytes p{0,255,1,128,127,99,5,222};require(pack(pack(p,8,7),7,8)==p,"7 bit pack mismatch");
  std::cout<<"PASS: 13 reference presets, CRC/SysEx, stale bank check, module byte verification, transfer and read chunks\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
