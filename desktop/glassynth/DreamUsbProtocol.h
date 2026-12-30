// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace dreamusb {
using Bytes=std::vector<uint8_t>;
using Values=std::array<int,33>;
using Modules=std::array<Bytes,10>;
using Names=std::array<std::optional<std::string>,40>;
inline void require(bool b,const char* s){if(!b)throw std::runtime_error(s);}
inline uint32_t get(const Bytes& b,size_t p,size_t n=4){
    require(n<=4&&p+n<=b.size(),"Truncated USB data");uint32_t x=0;
    for(size_t i=0;i<n;++i)x|=uint32_t(b[p+i])<<(8*i);
    return x;
}
inline void set(Bytes& b,size_t p,uint32_t x,size_t n=4){require(n<=4&&p+n<=b.size(),"Invalid field");for(size_t i=0;i<n;++i)b[p+i]=uint8_t(x>>(8*i));}
inline Bytes le(uint32_t x){Bytes b(4);set(b,0,x);return b;}
inline void append(Bytes& a,const Bytes& b){a.insert(a.end(),b.begin(),b.end());}
inline Bytes pack(const Bytes& d,int in,int out){
    Bytes b;unsigned x=0;int bits=0;for(auto v:d){require(v<(1u<<in),"Invalid MIDI data");x|=unsigned(v)<<bits;bits+=in;while(bits>=out){b.push_back(x&((1u<<out)-1));x>>=out;bits-=out;}}
    if(in==8&&bits)b.push_back(x);
    return b;
}
inline Bytes frame(const Bytes& header,const Bytes& payload){
    Bytes body=header;append(body,payload);require(body.size()<65536,"USB packet too large");
    Bytes raw{0,0x59,0x48,uint8_t(body.size()),uint8_t(body.size()>>8),0};append(raw,body);
    raw.push_back(uint8_t(~std::accumulate(body.begin(),body.end(),0u)));
    return pack(raw,8,7); // JUCE adds F0/F7
}
inline bool reply(const Bytes& sysex,const Bytes& header,Bytes& data){
    if(sysex.size()>800)return false;
    for(auto b:sysex)if(b>127)return false;
    auto d=pack(sysex,7,8);
    if(d.size()<15||d[0]||d[1]!=0x59||d[2]!=0x49||d[5]||d.size()!=7+get(d,3,2)||
        !std::equal(header.begin(),header.end(),d.begin()+6)||
        (std::accumulate(d.begin()+6,d.end(),0u)&255)!=255)return false;
    require(d[13]==0,("BlackBox rejected request (status "+std::to_string(d[13])+")").c_str());
    data.assign(d.begin()+14,d.end()-1);return true;
}
inline uint16_t crc(const Bytes& b){uint16_t c=0;for(size_t i=4;i+4<b.size();++i){c^=uint16_t(b[i])<<8;for(int j=0;j<8;++j)c=uint16_t((c<<1)^((c&0x8000)?0x1021:0));}return c;}
inline constexpr std::array<uint32_t,10> ids{0x42575044,0x42574853,0x44530001,0x44530002,0x44530003,0x44530004,0x4257465a,0x42574348,0x4257444c,0x42575256};
inline const std::array<std::vector<int>,5> controls{{{0,1,2,3,4,5,6,7,8,22,23,24,25,26,27,28,29},{31,32},{9,10,11,12,30},{18,19,20,21},{13,14,15,16}}};
inline std::array<int,5> chain(int mode){require(mode>=0&&mode<6,"Invalid synthesis model");return {mode,6,7,8,9};}
inline bool nameValid(const std::string& n){return n.size()>=1&&n.size()<=16&&std::any_of(n.begin(),n.end(),[](char c){return c!=' ';})&&std::all_of(n.begin(),n.end(),[](unsigned char c){return c>=32&&c<=126;});}
inline void descriptor(const Bytes& m,int module,size_t count){
    require(m.size()>=68+24*count&&m[6]==4&&(m[4]==1||m[4]==2)&&m[32]==count&&m[33]==1&&get(m,12)==ids[module],"Incompatible factory module");
}
inline Bytes encode(const Values& v,const std::string& name,const Modules& modules){
    require(nameValid(name),"Invalid preset name");auto c=chain(v[17]);Bytes b(1260,0);
    set(b,0,0x36504c4c);set(b,4,1260);
    for(size_t i=0;i<name.size();++i)b[61+24*i]=uint8_t(name[i]);
    for(size_t i=0;i<5;++i){
        auto& m=modules[c[i]];auto& indices=controls[i];descriptor(m,c[i],indices.size());
        size_t at=40+24*i;set(b,at,ids[c[i]]);b[at+20]=uint8_t(indices.size());b[at+22]=80;b[at+23]=52;
        for(size_t j=0;j<indices.size();++j){size_t off=68+24*j;unsigned offset=m[off+20]|((m[off+21]&224)<<3),width=m[off+21]&31;int x=v[indices[j]],lo=int(get(m,off+12,2)),hi=int(get(m,off+14,2)),step=m[off+18];
            require(width>0&&width<=16&&offset+width<=128&&step>0&&x>=lo&&x<=hi&&(x-lo)%step==0&&unsigned(x)<(1u<<width),"Parameter outside native range");
            for(unsigned k=0;k<width;++k)if((x>>k)&1)b[at+4+(offset+k)/8]|=uint8_t(1u<<((offset+k)%8));
        }
    }
    for(int i=0;i<4;++i)set(b,424+2*i,31,2);
    b[435]=90;b[440]=128;b[441]=16;b[443]=120;
    for(int i=0;i<4;++i)set(b,444+2*i,std::array<uint16_t,4>{0x47ff,0xfb20,0x8fe0,0xc31f}[i],2);
    set(b,b.size()-4,crc(b));return b;
}
inline Values decode(const Bytes& b,const Modules& modules){
    require(b.size()==1260&&get(b,0)==0x36504c4c&&get(b,4)==1260&&get(b,1256)==crc(b),"Invalid LLP6 checksum or size");
    auto f=std::find(ids.begin(),ids.begin()+6,get(b,40));require(f!=ids.begin()+6,"Not a Dream synth preset");
    Values v{};v[17]=int(f-ids.begin());auto c=chain(v[17]);require(b[432]<4&&!b[433],"Parallel or unsupported scene");
    for(int i=0;i<4;++i)require(get(b,424+2*i,2)==31,"Scene bypass differs");
    for(int i=0;i<16;++i){size_t at=40+24*i;if(i>=5){require(!get(b,at),"Extra native effects");continue;}
        auto& m=modules[c[i]];auto& indices=controls[i];descriptor(m,c[i],indices.size());
        require(get(b,at)==ids[c[i]]&&b[at+20]==indices.size()&&b[at+22]==80&&b[at+23]==52,"Native chain differs");
        for(size_t j=0;j<indices.size();++j){size_t off=68+24*j;unsigned offset=m[off+20]|((m[off+21]&224)<<3),width=m[off+21]&31;
            require(width>0&&width<=16&&offset+width<=128,"Invalid packed field");for(unsigned k=0;k<width;++k)v[indices[j]]|=((b[at+4+(offset+k)/8]>>((offset+k)%8))&1)<<k;}
    }
    auto ref=encode(v,"CHECK",modules);
    for(int i=0;i<16;++i){
        auto at=40+24*i;require(std::equal(b.begin()+at+4,b.begin()+at+20,ref.begin()+at+4),"Unknown snapshot bits");
        auto extra=452+48*i;require(std::all_of(b.begin()+extra,b.begin()+extra+48,[](auto x){return x==0;}),"Extended snapshot not transferable");
    }
    return v;
}
struct Directory{uint32_t bank,library;Names names;};
using Exchange=std::function<Bytes(uint8_t,uint16_t,const Bytes&)>;
inline Directory directory(const Exchange& x){
    auto state=x(35,0,{});require(state.size()>=117&&state.size()<=132,"Invalid device state");
    Directory d{get(state,4),get(state,8),{}};auto rev=le(get(state,0));
    for(unsigned first=0;first<40;){auto b=x(37,uint16_t(256+first),rev);
        require(!b.empty()&&(b.size()-1)%18==0&&b[0]>first&&b[0]<=40,"Invalid preset directory");
        for(size_t i=1;i<b.size();i+=18){require(b[i]>=first&&b[i]<b[0]&&!d.names[b[i]].has_value(),"Invalid preset slot");size_t j=i+1;while(j<i+18&&b[j])++j;require(j<=i+17,"Invalid preset name");require(std::all_of(b.begin()+i+1,b.begin()+j,[](auto x){return x>=32&&x<=126;}),"Invalid slot name");d.names[b[i]]=std::string(b.begin()+i+1,b.begin()+j);}
        first=b[0];}
    auto after=x(35,0,{});require(after.size()>=117&&get(after,0)==get(state,0)&&get(after,4)==d.bank&&get(after,8)==d.library,"Bank or library changed during refresh");return d;
}
struct BankRow{uint32_t revision=0,uid=0;uint8_t index=0,active=0,count=0,dirty=0,free=0;std::string name;};
using BankList=std::array<BankRow,8>;
inline BankList banks(const Exchange& x){
    BankList list{};
    for(int i=0;i<8;++i){auto b=x(67,0,{0,uint8_t(i)});
        require(b.size()>=15&&b.size()<=46&&(b[13]&128)&&b[8]<8&&b[9]<=40&&b[10]<=14&&b[11]<=147&&b[14]<=40,"Invalid LIB6 bank list");
        require(std::all_of(b.begin()+15,b.end(),[](auto c){return c>=32&&c<=126;}),"Invalid bank name");
        list[i]={get(b,0),get(b,4),uint8_t(i),b[8],b[9],b[12],b[11],std::string(b.begin()+15,b.end())};
        if(i)require(list[i].revision==list[0].revision&&list[i].active==list[0].active&&list[i].dirty==list[0].dirty,"Bank list changed");
        if(list[i].uid)require(!list[i].name.empty(),"Missing bank name");
    }
    require(list[0].uid==1&&list[list[0].active].uid,"Missing DEFAULT or active bank");return list;
}
inline void selectBank(const Exchange& x,unsigned index,uint32_t revision,uint32_t uid){
    require(index<8&&uid,"Invalid bank");auto current=banks(x);
    require(current[index].revision==revision&&current[index].uid==uid&&!current[index].dirty,"Bank changed or unsaved hardware edits. Save first and refresh.");
    Bytes cmd{4,uint8_t(index)};append(cmd,le(revision));append(cmd,le(uid));cmd.push_back(0); // never discard unsaved sound
    x(67,0,cmd);auto after=banks(x);require(after[0].active==index&&after[index].uid==uid,"Bank switch outcome unverified");
}
using BankFiles=std::array<std::optional<Bytes>,40>;
inline Bytes bankCommand(uint8_t action,const BankRow& row){
    Bytes b{action,row.index};append(b,le(row.revision));append(b,le(row.uid));return b;
}
inline BankFiles readBank(const Exchange& x,const BankRow& row){
    require(row.uid&&row.count<=40,"Missing bank");
    BankFiles files{};
    for(unsigned i=0;i<row.count;++i){Bytes raw;
        for(unsigned offset=0;offset<1249;offset+=128){auto req=bankCommand(6,row);req.push_back(uint8_t(i));req.push_back(uint8_t(offset));req.push_back(uint8_t(offset>>8));
            auto part=x(67,0,req);require(part.size()==std::min(128u,1249-offset),"Incomplete bank backup");append(raw,part);}
        require(raw[0]<40&&!files[raw[0]],"Duplicate bank slot");
        Bytes b(1260);set(b,0,0x36504c4c);set(b,4,1260);std::copy(raw.begin()+1,raw.end(),b.begin()+8);set(b,1256,crc(b));files[raw[0]]=std::move(b);
    }
    return files;
}
inline uint32_t crc32(const Bytes& b){uint32_t c=0xffffffffu;for(auto v:b){c^=v;for(int i=0;i<8;++i)c=(c>>1)^((c&1)?0xedb88320u:0u);}return ~c;}
inline Bytes bankRecords(const BankFiles& files,const Modules& m){
    Bytes rows;
    for(size_t i=0;i<files.size();++i)if(files[i]){decode(*files[i],m);rows.push_back(uint8_t(i));rows.insert(rows.end(),files[i]->begin()+8,files[i]->end()-4);}
    return rows;
}
inline void importBank(const Exchange& x,const Exchange& tx,const BankRow& empty,const std::string& name,const Bytes& records){
    require(!empty.uid&&empty.index>0&&empty.index<8&&name.size()>=1&&name.size()<=31&&name.front()!=' '&&name.back()!=' '&&std::all_of(name.begin(),name.end(),[](auto c){return c>=32&&c<=126;}),"Invalid new bank");
    require(records.size()%1249==0&&records.size()<=40*1249&&(records.size()/1249+2)/3<=empty.free,"Bank too large or insufficient space");
    auto command=bankCommand(records.empty()?1:7,empty);
    if(records.empty()){command.insert(command.end(),name.begin(),name.end());x(67,0,command);return;}
    append(command,le(crc32(records)));command.insert(command.end(),name.begin(),name.end());
    tx(1,uint16_t(records.size()),{0,0});
    for(size_t at=0;at<records.size();at+=256)tx(2,uint16_t(at),Bytes(records.begin()+at,records.begin()+std::min(at+256,records.size())));
    tx(68,uint16_t(records.size()),command);
}
inline Bytes read(const Exchange& x,int slot,uint32_t bank){require(slot>=0&&slot<40,"Invalid slot");Bytes result;for(unsigned off=0;off<1260;off+=128){auto req=le(bank);req.push_back(uint8_t(off));req.push_back(uint8_t(off>>8));auto b=x(33,uint16_t(slot),req);require(b.size()==std::min(128u,1260-off),"Incomplete LLP6");append(result,b);}return result;}
inline void verify(const Exchange& x,const std::function<Exchange()>& newTransaction,const Values& v,const Modules& modules,std::array<bool,10>* verified=nullptr){
    struct Entry{uint32_t id,version,generation;};std::vector<Entry> entries;
    for(;;){auto b=x(5,uint16_t(entries.size()),{});require(b.size()%33==0&&b.size()<=132,"Invalid module directory");
        // Preserve pagination even for damaged entries; exclude them by version 0.
        for(size_t p=0;p<b.size();p+=33)entries.push_back({get(b,p),b[p+12]?0:get(b,p+4),get(b,p+8)});
        if(b.size()<132)break;
        require(entries.size()<=144,"Invalid module count");}
    for(int m:chain(v[17])){if(verified&&(*verified)[m])continue;auto& raw=modules[m];require(raw.size()>=20,"Missing factory module");auto it=std::find_if(entries.begin(),entries.end(),[&](const auto& e){return e.id==ids[m]&&e.version==get(raw,16);});require(it!=entries.end(),"Required Dream module missing or incompatible");
        Bytes key{0};append(key,le(it->id));append(key,le(it->generation));auto readResource=newTransaction();
        for(size_t p=0;p<raw.size();p+=128){auto b=readResource(44,uint16_t(p),key);size_t n=std::min(size_t(128),raw.size()-p);require(b.size()==n+2&&get(b,0,2)==raw.size()&&std::equal(b.begin()+2,b.end(),raw.begin()+p),"Installed module differs from factory image");}if(verified)(*verified)[m]=true;}
}
// A transfer needs the SAME token for begin, chunks and commit. The callback
// for transfer is bound to this token; independent requests use new tokens.
inline void transfer(const Exchange& tx,const Bytes& b,uint8_t commit,const Bytes& payload={}){require(b.size()==1260&&(commit==52||commit==53),"Invalid transfer");tx(1,1260,{0,0});for(size_t p=0;p<b.size();p+=128)tx(2,uint16_t(p),Bytes(b.begin()+p,b.begin()+std::min(b.size(),p+128)));tx(commit,1260,payload);}
}
