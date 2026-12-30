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
    using Bytes=dreamusb::Bytes;
    using Clock=std::chrono::steady_clock;
    static dreamusb::Modules modules(){
        const std::array<const char*,10> names{"bowed-pad.llfx","bowed-harmonic.llfx","velvet-reed.llfx","broken-glass.llfx","deep-resonance.llfx","vintage-poly.llfx","bowed-freeze.llfx","bowed-chorus.llfx","bowed-delay.llfx","bowed-reverb.llfx"};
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
        const auto until=std::min(deadline,Clock::now()+std::chrono::milliseconds(op==52||op==53?20000:1800));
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
        dreamusb::require(fields.size()==6&&fields[0]=="COMPUTE"&&fields[1]=="0.9.6-dream.0.7.1"&&fields[3]=="LIB6"&&fields[4]=="1.6"&&fields[5]=="df9ea5dbb194","Requires verified Dream Synth OS 0.7.1 with LIB6");
    }
    static juce::var preset(const dreamusb::Values& values){
        auto v=object();put(v,"format",values[17]>1?"DreamSynth-7":"DreamSynth-6");put(v,"module","42575044");
        juce::Array<juce::var> a;for(auto n:values)a.add(n);put(v,"values",juce::var(a));return v;
    }
    static dreamusb::Values values(const juce::var& v){
        dreamusb::require(v.getProperty("module",{}).toString()=="42575044","Incompatible preset schema");auto format=v.getProperty("format",{}).toString();
        dreamusb::require(format=="DreamSynth-6"||format=="DreamSynth-7","Incompatible preset schema");auto arr=v.getProperty("values",{});auto a=arr.getArray();dreamusb::require(a&&a->size()==33,"Invalid preset values");
        dreamusb::Values r{};for(int i=0;i<33;++i){dreamusb::require((*a)[i].isInt(),"Non-integer preset value");r[i]=int((*a)[i]);}
        dreamusb::require(format=="DreamSynth-7"||r[17]<=1,"Invalid engine model");return r;
    }
    juce::var listResult(const dreamusb::Directory& dir){
        auto r=object();put(r,"ok",true);put(r,"session",session);put(r,"bank",juce::var(juce::int64(dir.bank)));put(r,"firmware","0.7.1");
        juce::Array<juce::var> a;for(auto& n:dir.names)a.add(!n?juce::var{}:juce::var(juce::String::fromUTF8(n->data(),int(n->size()))));put(r,"names",juce::var(a));return r;
    }
    juce::var execute(const juce::var& req){
        using namespace dreamusb;
        auto op=req.getProperty("op",{}).toString();auto x=independent();
        if(op=="list"){openPorts();firmware(x);return listResult(directory(x));}
        require(op=="read"||op=="write","Unsupported operation");
        require(session.isNotEmpty()&&session==req.getProperty("session",{}).toString(),"Refresh USB device first");
        checkPorts();firmware(x);auto before=directory(x);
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
            auto r=listResult(after);put(r,"verified",true);return r;
        }catch(const std::exception& e){throw std::runtime_error(std::string("Write outcome unverified. Refresh before retry: ")+e.what());}
    }
    void run(const juce::var& req) {
        juce::var r;deadline=Clock::now()+std::chrono::seconds(90);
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
