// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "DreamUsbProtocol.h"
#include "DreamUsbModules.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <optional>
#include <thread>

// Native USB-MIDI client. Only the worker touches port I/O; no browser, file
// mailbox, helper process, network or audio callback is involved.
class DreamSyncClient final : private juce::MidiInputCallback {
public:
    bool busy() const { return running.load(); }
    static juce::var object() { return juce::var(new juce::DynamicObject()); }
    static void put(juce::var& v,const char* key,const juce::var& value){v.getDynamicObject()->setProperty(key,value);}
    static juce::var resultError(const juce::String& message){auto v=object();put(v,"ok",false);put(v,"error",message);return v;}
    void selectPorts(juce::String in,juce::String out){if(!busy()){inputId=in;outputId=out;session.clear();}}
    void disconnect(){if(!busy()){if(worker.joinable())worker.join();closePorts();}}
    juce::String start(juce::var req){
        if(busy())return "Another transfer is pending";
        if(inputId.isEmpty()||outputId.isEmpty())return "Select BlackBox USB MIDI input and output";
        if(worker.joinable())worker.join();
        {std::lock_guard<std::mutex> l(resultMutex);result.reset();}
        stopping=false;running=true;
        try{worker=std::thread([this,req]{run(req);});}
        catch(...){running=false;return "Could not start USB worker";}
        return {};
    }
    std::optional<juce::var> poll(){
        std::optional<juce::var> r;{std::lock_guard<std::mutex> l(resultMutex);if(result){r=std::move(result);result.reset();}}
        if(r&&worker.joinable())worker.join();
        return r;
    }
    ~DreamSyncClient() override {
        stopping=true;cv.notify_all();if(worker.joinable())worker.join();closePorts();
    }
private:
    juce::String syncedVersion;
    using Bytes=dreamusb::Bytes;
    using Clock=std::chrono::steady_clock;
    static dreamusb::Modules modules(){
        const std::array<const char*,9> names{"bowed-pad.llfx","bowed-harmonic.llfx","velvet-reed.llfx","broken-glass.llfx","deep-resonance.llfx","vintage-poly.llfx","bowed-chorus.llfx","bowed-delay.llfx","bowed-reverb.llfx"};
        dreamusb::Modules m;
        for(size_t i=0;i<names.size();++i){int n=0;const char* p=nullptr;for(int j=0;j<DreamUsbModules::namedResourceListSize;++j)if(std::string(DreamUsbModules::originalFilenames[j])==names[i]){p=DreamUsbModules::getNamedResource(DreamUsbModules::namedResourceList[j],n);break;}dreamusb::require(p&&n>0,"Embedded Dream module unavailable");auto b=reinterpret_cast<const uint8_t*>(p);m[i]=Bytes(b,b+n);}
        return m;
    }
    static bool available(const juce::Array<juce::MidiDeviceInfo>& ports,const juce::String& id){for(auto p:ports)if(p.identifier==id)return true;return false;}
    void checkPorts(){
        dreamusb::require(available(juce::MidiInput::getAvailableDevices(),inputId)&&available(juce::MidiOutput::getAvailableDevices(),outputId),"BlackBox MIDI port disconnected");
    }
    void closePorts(){if(input)input->stop();input.reset();output.reset();session.clear();}
    void openPorts(){
        closePorts();checkPorts();output=juce::MidiOutput::openDevice(outputId);input=juce::MidiInput::openDevice(inputId,this);
        dreamusb::require(input&&output,"Cannot open MIDI ports. Close other USB editors or release MIDI ports in the DAW.");
        input->start();session=juce::Uuid().toString();
    }
    void handleIncomingMidiMessage(juce::MidiInput*,const juce::MidiMessage& msg) override{
        if(!msg.isSysEx()||msg.getSysExDataSize()>800||msg.getSysExDataSize()<1)return;
        {std::lock_guard<std::mutex> l(midiMutex);if(incoming.size()>=64)incoming.pop_front();auto p=msg.getSysExData();incoming.emplace_back(p,p+msg.getSysExDataSize());}
        cv.notify_one();
    }
    uint32_t token(){uint32_t t=uint32_t(random.nextInt());return t?t:1;}
    Bytes exchange(uint32_t t,uint8_t op,uint16_t index,const Bytes& payload){
        using namespace dreamusb;
        require(!stopping&&Clock::now()<deadline,"USB operation expired");
        require(input&&output,"MIDI connection closed");
        Bytes h{op};append(h,le(t));h.push_back(uint8_t(index));h.push_back(uint8_t(index>>8));
        auto request=frame(h,payload);
        {std::lock_guard<std::mutex> l(midiMutex);incoming.clear();}
        output->sendMessageNow(juce::MidiMessage::createSysExMessage(request.data(),int(request.size())));
        const auto until=std::min(deadline,Clock::now()+std::chrono::milliseconds(op==68?50000:(op==52||op==53||op==67)?20000:1800));
        std::unique_lock<std::mutex> l(midiMutex);
        while(!stopping&&Clock::now()<until){
            cv.wait_until(l,until,[this]{return stopping||!incoming.empty();});
            if(stopping)break;
            while(!incoming.empty()){
                Bytes b=std::move(incoming.front());incoming.pop_front();l.unlock();Bytes data;
                if(reply(b,h,data))return data;
                l.lock();
            }
        }
        throw std::runtime_error(op==52?"Write acknowledgement missing. Outcome unknown; refresh before retry.":"No USB acknowledgement. Check BlackBox and MIDI ports.");
    }
    dreamusb::Exchange independent(){return [this](uint8_t op,uint16_t i,const Bytes& b){return exchange(token(),op,i,b);};}
    dreamusb::Exchange transaction(){auto t=token();return [this,t](uint8_t op,uint16_t i,const Bytes& b){return exchange(t,op,i,b);};}
    void firmware(const dreamusb::Exchange& x){
        auto caps=x(9,0,{});dreamusb::require(caps.size()>=7&&(caps[6]&128)&&(caps[4]&16),"Incompatible USB firmware");
        auto bytes=x(9,1,{});dreamusb::require(!bytes.empty(),"Missing firmware identity");auto text=juce::String::fromUTF8(reinterpret_cast<const char*>(bytes.data()),int(bytes.size()));
        auto fields=juce::StringArray::fromTokens(text,"|","");
        dreamusb::require(fields.size()==6&&fields[0]=="COMPUTE"&&fields[1]=="0.9.6-dream.0.9.2-beta"&&fields[3]=="LIB6"&&fields[4]=="1.6","Requires Dream Synth OS 0.9.2 Beta with LIB6");
        syncedVersion=fields[1].fromFirstOccurrenceOf("dream.",false,false);
    }
    static juce::var preset(const dreamusb::Values& values){
        auto v=object();put(v,"format","DreamSynth-8");put(v,"module","42575044");
        juce::Array<juce::var> a;for(auto n:values)a.add(n);put(v,"values",juce::var(a));return v;
    }
    static dreamusb::Values values(const juce::var& v){
        dreamusb::require(v.getProperty("module",{}).toString()=="42575044","Incompatible preset schema");auto format=v.getProperty("format",{}).toString();
        dreamusb::require(format=="DreamSynth-8","Incompatible preset schema");auto arr=v.getProperty("values",{});auto a=arr.getArray();dreamusb::require(a&&a->size()==31,"Invalid preset values");
        dreamusb::Values r{};for(int i=0;i<31;++i){dreamusb::require((*a)[i].isInt(),"Non-integer preset value");r[i]=int((*a)[i]);}
        dreamusb::require(r[17]>=0&&r[17]<6,"Invalid engine model");return r;
    }
    juce::var listResult(const dreamusb::Directory& dir,const dreamusb::BankList& banks){
        auto r=object();put(r,"ok",true);put(r,"session",session);put(r,"bank",juce::var(juce::int64(dir.bank)));put(r,"firmware",syncedVersion);
        juce::Array<juce::var> a;for(auto& n:dir.names)a.add(!n?juce::var{}:juce::var(juce::String::fromUTF8(n->data(),int(n->size()))));put(r,"names",juce::var(a));
        juce::Array<juce::var> rows;for(auto& b:banks){auto row=object();put(row,"name",juce::String(b.name));put(row,"uid",juce::var(juce::int64(b.uid)));put(row,"revision",juce::var(juce::int64(b.revision)));rows.add(row);}
        put(r,"banks",juce::var(rows));put(r,"activeBank",int(banks[0].active));put(r,"dirty",bool(banks[0].dirty));return r;
    }
    juce::var execute(const juce::var& req){
        using namespace dreamusb;
        auto op=req.getProperty("op",{}).toString();auto x=independent();
        if(op=="list"){openPorts();firmware(x);auto b=banks(x);auto d=directory(x);auto check=banks(x);require(b[0].revision==check[0].revision&&b[0].active==check[0].active,"Bank changed. Refresh.");return listResult(d,check);}
        require(op=="read"||op=="write"||op=="bank"||op=="backup"||op=="restore","Unsupported operation");
        require(session.isNotEmpty()&&session==req.getProperty("session",{}).toString(),"Refresh USB device first");
        checkPorts();firmware(x);
        if(op=="backup"||op=="restore"){
            auto current=banks(x);auto m=modules();
            if(op=="backup"){
                int idx=int(req.getProperty("index",-1));auto rev=juce::int64(req.getProperty("revision",-1)),uid=juce::int64(req.getProperty("uid",-1));
                require(idx>=0&&idx<8&&uid>0&&current[idx].uid==uid&&current[idx].revision==rev,"Bank changed. Refresh.");
                auto files=readBank(x,current[idx]);auto rows=bankRecords(files,m);auto after=banks(x);
                require(after[idx].revision==current[idx].revision&&after[idx].uid==current[idx].uid,"Bank changed during backup");
                auto archive=object();put(archive,"format","DreamBank-1");put(archive,"name",juce::String(current[idx].name));put(archive,"crc32",juce::var(juce::int64(crc32(rows))));
                juce::Array<juce::var> a;for(auto& file:files){
                    if(!file){a.add(juce::var{});continue;}
                    std::string hex;hex.reserve(2520);const char* digits="0123456789abcdef";for(auto v:*file){hex+=digits[v>>4];hex+=digits[v&15];}a.add(juce::String(hex));
                }
                put(archive,"slots",juce::var(a));auto r=object();put(r,"ok",true);put(r,"archive",archive);return r;
            }
            require(bool(req.getProperty("confirm",false)),"Confirm restore to a new bank");
            auto archive=req.getProperty("archive",{});require(archive.getProperty("format",{}).toString()=="DreamBank-1","Invalid bank archive");
            auto a=archive.getProperty("slots",{});auto list=a.getArray();require(list&&list->size()==40,"Invalid bank slots");BankFiles files{};
            auto nibble=[](char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;return -1;};
            for(int i=0;i<40;++i)if(!(*list)[i].isVoid()){
                require((*list)[i].isString(),"Invalid bank record");auto hex=(*list)[i].toString().toStdString();require(hex.size()==2520,"Invalid bank record length");Bytes b;for(size_t j=0;j<hex.size();j+=2){auto h=nibble(hex[j]),l=nibble(hex[j+1]);require(h>=0&&l>=0,"Invalid bank record encoding");b.push_back(uint8_t(h*16+l));}decode(b,m);files[i]=std::move(b);
            }
            auto records=bankRecords(files,m);require(juce::int64(archive.getProperty("crc32",-1))==crc32(records),"Bank checksum mismatch");
            auto name=archive.getProperty("name",{}).toString().trim().toStdString();require(!name.empty()&&name.size()<=31&&std::all_of(name.begin(),name.end(),[](auto c){return c>=32&&c<=126;}),"Invalid bank name");
            auto empty=std::find_if(current.begin()+1,current.end(),[](const auto& b){return !b.uid;});require(empty!=current.end(),"No free bank. Existing banks are never overwritten.");
            std::string copyName;for(int n=1;n<=8;++n){auto suffix=" COPY "+std::to_string(n);copyName=name.substr(0,31-suffix.size())+suffix;if(std::none_of(current.begin(),current.end(),[&](const auto& row){return row.uid&&row.name==copyName;}))break;copyName.clear();}require(!copyName.empty(),"No unique bank name");
            auto before=directory(x);std::array<bool,9> checked{};for(auto& file:files)if(file){auto v=decode(*file,m);verify(x,[this]{return transaction();},v,m,&checked);}
            auto fresh=banks(x);auto now=directory(x);require(fresh[0].revision==current[0].revision&&!fresh[empty->index].uid&&now.library==before.library&&now.bank==before.bank,"Bank or module library changed. Refresh.");
            checkPorts();
            try{
                importBank(x,transaction(),fresh[empty->index],copyName,records);
                auto final=banks(x);auto& restored=final[empty->index];require(restored.uid&&restored.name==copyName&&readBank(x,restored)==files,"Bank verification failed");
                auto r=listResult(directory(x),final);put(r,"restored",juce::String(copyName));return r;
            }catch(const std::exception& e){throw std::runtime_error(std::string("Bank restore outcome unverified. Refresh before retry: ")+e.what());}
        }
        if(op=="bank"){
            require(bool(req.getProperty("confirm",false)),"Confirm bank selection");
            int idx=int(req.getProperty("index",-1));auto rev=juce::int64(req.getProperty("revision",-1)),uid=juce::int64(req.getProperty("uid",-1));
            require(idx>=0&&idx<8&&rev>=0&&rev<=0xffffffffLL&&uid>0&&uid<=0xffffffffLL,"Invalid bank selection");
            selectBank(x,unsigned(idx),uint32_t(rev),uint32_t(uid));auto b=banks(x);auto d=directory(x);return listResult(d,b);
        }
        auto before=directory(x);
        auto slot=int(req.getProperty("slot",-1));auto bank=juce::int64(req.getProperty("bank",-1));
        require(slot>=0&&slot<40&&bank==before.bank,"Bank changed. Refresh first.");
        auto rawName=req.getProperty("expectedName",{});std::optional<std::string> expected;if(!rawName.isVoid()){require(rawName.isString(),"Invalid slot name");expected=rawName.toString().toStdString();}require(before.names[slot]==expected,"Slot changed. Refresh first.");
        auto m=modules();
        if(op=="read"){
            require(expected.has_value(),"Slot is empty");auto v=decode(dreamusb::read(x,slot,before.bank),m);verify(x,[this]{return transaction();},v,m);
            auto after=directory(x);require(after.bank==before.bank&&after.library==before.library&&after.names[slot]==expected,"Bank changed during read");
            auto r=object();put(r,"ok",true);put(r,"preset",preset(v));put(r,"name",juce::String(*expected));return r;
        }
        require(bool(req.getProperty("confirm",false)),"Explicit overwrite confirmation required");
        auto name=req.getProperty("name",{}).toString().toStdString();auto v=values(req.getProperty("preset",{}));auto b=encode(v,name,m);
        verify(x,[this]{return transaction();},v,m);transfer(transaction(),b,53);
        auto fresh=directory(x);require(fresh.bank==before.bank&&fresh.library==before.library&&fresh.names[slot]==expected,"Bank changed. No write sent.");
        checkPorts();Bytes payload{uint8_t(slot)};append(payload,le(fresh.bank));
        // No retries or auto-recall. A new bank generation is checked by the firmware at commit.
        try{
            transfer(transaction(),b,52,payload);
            auto after=directory(x);auto actual=dreamusb::read(x,slot,after.bank);require(after.library==fresh.library&&after.names[slot]==std::optional<std::string>(name)&&actual==b&&decode(actual,m)==v,"Read-back differs");
            auto bList=banks(x);auto r=listResult(after,bList);put(r,"verified",true);return r;
        }catch(const std::exception& e){throw std::runtime_error(std::string("Write outcome unverified. Refresh before retry: ")+e.what());}
    }
    void run(const juce::var& req) {
        juce::var r;deadline=Clock::now()+std::chrono::seconds(req.getProperty("op",{}).toString()=="backup"||req.getProperty("op",{}).toString()=="restore"?240:90);
        try{
            std::unique_lock<std::mutex> processLock(processUsbMutex,std::try_to_lock);requireLock(processLock.owns_lock());
            juce::InterProcessLock lock("DreamSynthOS-NativeUSB-PresetSync-v1");
            requireLock(lock.enter(0));struct Leave{juce::InterProcessLock& l;~Leave(){l.exit();}} leave{lock};
            r=execute(req);
        }catch(const std::exception& e){r=resultError(e.what());closePorts();}
        catch(...){r=resultError("USB operation failed. Refresh device.");closePorts();}
        {std::lock_guard<std::mutex> l(resultMutex);result=std::move(r);}
        running=false;
    }
    static void requireLock(bool ok){dreamusb::require(ok,"Another Dream Synth instance is using USB");}
    inline static std::mutex processUsbMutex;
    std::atomic<bool> running{false},stopping{false};std::thread worker;
    std::mutex resultMutex,midiMutex;std::condition_variable cv;std::deque<Bytes> incoming;std::optional<juce::var> result;
    juce::String inputId,outputId,session;juce::Random random;Clock::time_point deadline{};
    std::unique_ptr<juce::MidiInput> input;std::unique_ptr<juce::MidiOutput> output;
};
