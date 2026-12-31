// SPDX-License-Identifier: GPL-3.0-only
#include <juce_audio_utils/juce_audio_utils.h>
#include "../../modules/pedal-effects/bowed-core.h"
#include "../../modules/pedal-effects/bowed-harmonic-core.h"
#include "../../modules/pedal-effects/dream-hybrid.h"
#define BFX_MAX_RATE 192000
#include "../../modules/pedal-effects/bowed-fx.h"
#include "../../modules/pedal-effects/bowed-freeze.h"
#include "../../modules/pedal-effects/bowed-params.h"
#include <array>
#include <cmath>

#include "presets.generated.h"
static const char* const programNames[BP_TOTAL_PROGRAMS]={"Dream Police Lead","Dream Police Rhythm","Candy Lead","Harmonic Synth","Bowed Swell Pad","Body Strings","Glass Strings","Reed Synth","Velvet Pad","Velvet Reed","Broken Glass","Deep Resonance","Vintage Poly"};
static const char* const modelNames[BP_MODEL_COUNT]={"BOWED STRINGS","HARMONIC SYNTH","VELVET REED","BROKEN GLASS","DEEP RESONANCE","VINTAGE POLY"};
static const char* const bp_names[BP_COUNT]={"Mix","Texture","Overtone","Tone","Sweep","Attack","Release","Level","Resonance","Chorus On","Chorus Mix","Chorus Rate","Chorus Depth","Reverb On","Reverb Mix","Reverb Decay","Reverb Damp","Synth Mode","Delay On","Delay Mix","Delay Time","Delay Feedback","Sensitivity","Velvet Attack","Harmonic Balance","Legato","Sustain","Low-End Focus","Body Resonance","Harmonic Shape","Vintage Chorus","Freeze Hold","Freeze Mix"};
static const char* const bp_ids[BP_COUNT]={"mix","drive","octave","tone","sweep","attack","release","level","resonance","chorus_on","chorus_mix","chorus_rate","chorus_depth","reverb_on","reverb_mix","reverb_decay","reverb_damp","synth_mode","delay_on","delay_mix","delay_time","delay_feedback","sensitivity","velvet","harmonic_balance","legato","sustain","low_focus","body_resonance","harmonic_shape","vintage_chorus","freeze_hold","freeze_mix"};
static int bp_max(int i){if(i==BP_MODE)return BP_MODEL_COUNT-1;if(i==BP_BODY)return 4;if(i==BP_SHAPE)return 63;return i==BP_CH_ON||i==BP_RV_ON||i==BP_MODE||i==BP_DL_ON||i==BP_LEGATO||i==BP_VINTAGE||i==BP_FREEZE_ON?1:100;}
#include <atomic>
#include <algorithm>
#include "PanelModel.h"
#include "VintagePanel.h"
#include "DreamSyncClient.h"
#include "PresetLatch.h"
#include "../../dream-panel/dream_logo.h"
#include "BinaryData.h"

class GlassProcessor : public juce::AudioProcessor {
public:
    GlassProcessor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)) {
        for(int i=0;i<BP_COUNT;i++) { auto* v=new juce::AudioParameterInt(juce::ParameterID(bp_ids[i],1),bp_names[i],0,i==BP_MODE?1:bp_max(i),bp_program_values(0)[i]); addParameter(v); params[i]=v; }
        // Keep the original binary automation parameter unchanged. New models are appended.
        engineModel=new juce::AudioParameterInt(juce::ParameterID("engine_model",1),"Extended Engine",0,4,0);addParameter(engineModel);
    }
    const juce::String getName() const override { return "Dream Synth"; }
    void prepareToPlay(double sr,int) override { rate=(float)(std::isfinite(sr)&&sr>=8000.0?sr:48000.0); state={}; harmonic={}; hybrid={}; lastMode=-1;modeFade=1.f;{PresetLatch<BP_COUNT>::Snapshot initial{};for(int i=0;i<BP_COUNT;++i)initial[i]=uint8_t(value(i));presetLatch.reset(initial);} chorus={}; delay={}; reverb={}; freeze.rate=0.f; resetFreeze.store(false); setLatencySamples(0); inputPeak.store(0); outputPeak.store(0); }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        auto in=l.getMainInputChannelSet(),out=l.getMainOutputChannelSet();
        return (in==juce::AudioChannelSet::mono()||in==juce::AudioChannelSet::stereo())
            && (out==juce::AudioChannelSet::mono()||out==juce::AudioChannelSet::stereo());
    }
    void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&) override {
        juce::ScopedNoDenormals noDenormals;
        const auto& snapshot=presetLatch.capture([this](std::size_t i){return uint8_t(value(int(i)));});const auto* values=snapshot.data();
        uint8_t synth[SX_COUNT],wet[SX_COUNT];bp_synth_values(values,synth);dh_params(synth,wet);
        uint8_t chorusParams[BC_COUNT];bp_chorus_values(values,chorusParams);
        if(resetFreeze.exchange(false))freeze.rate=0.f;
        const int mode=values[BP_MODE];
        if(lastMode<0){lastMode=mode;std::copy_n(synth,SX_COUNT,activeSynth.begin());std::copy_n(wet,SX_COUNT,activeWet.begin());}
        if(lastMode==mode){std::copy_n(synth,SX_COUNT,activeSynth.begin());std::copy_n(wet,SX_COUNT,activeWet.begin());}const float fadeStep=1.f/(rate*.004f);
        const int in=getTotalNumInputChannels(),out=getTotalNumOutputChannels();
        if(b.getNumChannels()==0||in<1||out<1)return;
        auto* left=b.getWritePointer(0);
        auto* right=b.getNumChannels()>1?b.getWritePointer(1):nullptr;
        float inPeak=0.f,outPeak=0.f;
        for(int n=0;n<b.getNumSamples();n++){
            // Read only connected inputs. A mono guitar feeding a stereo output
            // must excite both channels, not read an uninitialised output buffer.
            const float x=std::isfinite(left[n])?left[n]:0.f;
            const float y=(in>1&&right)?(std::isfinite(right[n])?right[n]:0.f):x;
            inPeak=std::max(inPeak,std::max(std::abs(x),std::abs(y)));
            // Fade only the synth contribution before changing state. No dual engine, buffer or lookahead.
            if(lastMode!=mode){modeFade=juce::jmax(0.f,modeFade-fadeStep);if(modeFade==0.f){state={};harmonic={};hybrid={};lastMode=mode;std::copy_n(synth,SX_COUNT,activeSynth.begin());std::copy_n(wet,SX_COUNT,activeWet.begin());}}
            else modeFade=juce::jmin(1.f,modeFade+fadeStep);
            auto sample=[&](unsigned c,float input){
                if(lastMode==BP_BOWED)return bow_sample(&state[c],input,activeSynth.data(),rate);
                if(lastMode==BP_HARMONIC)return hs_sample(&harmonic[c],input,activeSynth.data(),rate);
                return dh_sample(&hybrid[c],input,activeSynth.data(),activeWet.data(),rate,(unsigned)(lastMode-2));
            };
            float l=sample(0,x)*modeFade;
            float r=in>1?sample(1,y)*modeFade:l;
            bow_freeze(&freeze,&l,&r,values+BP_FREEZE_ON,rate);
            bow_chorus(&chorus,&l,&r,chorusParams,rate);
            bow_delay(&delay,&l,&r,values+BP_DL_ON,rate);
            bow_reverb(&reverb,&l,&r,values+BP_RV_ON,rate);
            left[n]=out>1?l:(l+r)*.5f;if(right)right[n]=out>1?r:0.f;
            outPeak=std::max(outPeak,out>1?std::max(std::abs(l),std::abs(r)):std::abs(left[n]));
        }
        publishPeak(inputPeak,inPeak);publishPeak(outputPeak,outPeak);
    }
    float takeInputPeak(){return inputPeak.exchange(0.f,std::memory_order_relaxed);}
    float takeOutputPeak(){return outputPeak.exchange(0.f,std::memory_order_relaxed);}
    bool acceptsMidi() const override {return false;}
    bool producesMidi() const override {return false;}
    bool isMidiEffect() const override {return false;}
    double getTailLengthSeconds() const override {return params[BP_FREEZE_ON]->get()?3600.:45.;}
    int getNumPrograms() override {return BP_TOTAL_PROGRAMS;}
    int getCurrentProgram() override {return program.load();}
    void setCurrentProgram(int p) override {if(p<0||p>=BP_TOTAL_PROGRAMS)return; PresetLatch<BP_COUNT>::Write guard(presetLatch);program.store(p); for(int i=0;i<BP_COUNT;i++) setParam(i,bp_program_values(p)[i]);}
    const juce::String getProgramName(int p) override {return p>=0&&p<BP_TOTAL_PROGRAMS?programNames[p]:"";}
    void changeProgramName(int,const juce::String&) override {}
    bool factoryUnchanged() const {
        const int p=program.load();
        for(int i=0;i<BP_COUNT;i++)if(value(i)!=bp_program_values(p)[i])return false;
        return true;
    }
    juce::AudioParameterInt& parameter(int i) {return *params[(size_t)i];}
    int value(int i) const {return i==BP_MODE&&engineModel->get()>0?engineModel->get()+1:params[i]->get();}
    void setParam(int i,int v) {
        if(i==BP_MODE){
            v=juce::jlimit(0,BP_MODEL_COUNT-1,v);
            engineModel->beginChangeGesture();engineModel->setValueNotifyingHost(engineModel->convertTo0to1((float)(v>=2?v-1:0)));engineModel->endChangeGesture();
            if(v>=2)return;
        }
        params[i]->setValueNotifyingHost(params[i]->convertTo0to1((float)v));
    }
    juce::String exportJson() const {
        auto* obj=new juce::DynamicObject(); obj->setProperty("format",value(BP_MODE)>1?"DreamSynth-7":"DreamSynth-6"); obj->setProperty("module","42575044"); obj->setProperty("program",program.load());
        juce::Array<juce::var> arr; for(int i=0;i<BP_COUNT;i++)arr.add(value(i)); obj->setProperty("values",arr);
        return juce::JSON::toString(juce::var(obj));
    }
    bool importJson(const juce::String& txt) {
        auto v=juce::JSON::parse(txt); auto* o=v.getDynamicObject();
        if(!o)return false;
        const auto format=o->getProperty("format").toString();
        const auto module=o->getProperty("module").toString();
        const bool legacy=format=="Glassynth-1", old=format=="DreamSynth-2", bowed3=format=="DreamBowed-3", bowed4=format=="DreamSynth-4", bowed5=format=="DreamSynth-5";
        if((legacy||old)?module!="4753594e":((!bowed3&&!bowed4&&!bowed5&&format!="DreamSynth-6"&&format!="DreamSynth-7")||module!="42575044"))return false;
        const auto values=o->getProperty("values"); auto* arr=values.getArray();
        const int count=legacy?8:old?(int)GS_COUNT:bowed3?(int)BP_MODE:bowed4?(int)BP_DL_ON:bowed5?(int)BP_FOCUS:(int)BP_COUNT;
        if(!arr||arr->size()!=count)return false;
        for(int i=0;i<count;i++)if(!(*arr)[i].isInt()||(int)(*arr)[i]<0||(int)(*arr)[i]>(i==BP_MODE&&format!="DreamSynth-7"?1:bp_max(i)))return false;
        PresetLatch<BP_COUNT>::Write guard(presetLatch);
        for(int i=0;i<count;i++)setParam(i,(int)(*arr)[i]);
        if(legacy)setParam(GS_RESONANCE,bp_program_values(0)[GS_RESONANCE]);
        if(legacy||old){for(int i=GS_COUNT;i<BP_COUNT;i++)setParam(i,(i==BP_CH_ON||i==BP_RV_ON)?0:bp_program_values(0)[i]);}
        if(bowed3)setParam(BP_MODE,BP_BOWED);
        if(count<BP_FOCUS){for(int i=BP_DL_ON;i<BP_FOCUS;i++)setParam(i,bp_program_values(0)[i]);setParam(BP_DL_ON,0);}
        if(legacy||old)setParam(BP_MODE,BP_HARMONIC);
        if(count<BP_COUNT)for(int i=BP_FOCUS;i<BP_COUNT;++i)setParam(i,bp_program_values(0)[i]);
        resetFreeze.store(true);
        auto hint=o->getProperty("program");
        int selected=hint.isInt()&&(int)hint>=0&&(int)hint<BP_TOTAL_PROGRAMS?(int)hint:0;
        for(int p=0;p<BP_TOTAL_PROGRAMS;p++) {
            bool equal=true;for(int i=0;i<BP_COUNT;i++)equal&=value(i)==bp_program_values(p)[i];
            if(equal){selected=p;break;}
        }
        program.store(selected);
        return true;
    }
    void getStateInformation(juce::MemoryBlock& b) override {auto str=exportJson(); b.replaceAll(str.toRawUTF8(),str.getNumBytesAsUTF8());}
    void setStateInformation(const void* data,int bytes) override {if(bytes>0 && bytes<4096)importJson(juce::String::fromUTF8((const char*)data,bytes));}
    bool hasEditor() const override {return true;}
    juce::AudioProcessorEditor* createEditor() override;
private:
    // Only the audio thread publishes, only the GUI consumes. No allocation or mutex.
    static_assert(std::atomic<float>::is_always_lock_free,"Meter atomics must be lock free");
    static void publishPeak(std::atomic<float>& peak,float value){
        auto old=peak.load(std::memory_order_relaxed);
        // Bounded retry: if the GUI cleared the accumulator, publish to that new window.
        if(value>old && !peak.compare_exchange_strong(old,value,std::memory_order_relaxed) && value>old)
            peak.compare_exchange_strong(old,value,std::memory_order_relaxed);
    }
    std::atomic<float> inputPeak{0.f},outputPeak{0.f};
    PresetLatch<BP_COUNT> presetLatch;std::array<uint8_t,SX_COUNT> activeSynth{},activeWet{};
    std::array<BowState,2> state{}; std::array<HarmonicState,2> harmonic{}; std::array<DreamHybrid,2> hybrid{}; juce::AudioParameterInt* engineModel=nullptr;float modeFade=1.f; BowChorus chorus{}; BowDelay delay{}; BowReverb reverb{}; BowFreeze freeze{}; std::atomic<bool> resetFreeze{false}; std::array<juce::AudioParameterInt*,BP_COUNT> params{}; float rate=48000.f; int lastMode=-1; std::atomic<int> program{0};
};

namespace {
const auto black=juce::Colour(0xff15171a),lcd=juce::Colour(vintage::lcd),body=juce::Colour(vintage::graphite),
           blue=juce::Colour(vintage::amber),ice=juce::Colour(vintage::lcd),muted=juce::Colour(0xffa5aa9d),
           edge=juce::Colour(0xff555951),white=juce::Colour(0xffe5e3d9),ink=juce::Colour(vintage::ink),
           lcdTrack=juce::Colour(vintage::track);
class HardwareLook final : public juce::LookAndFeel_V4 {
public:
    HardwareLook(){
        setColour(juce::Slider::rotarySliderOutlineColourId,edge);
        setColour(juce::Slider::rotarySliderFillColourId,blue);
        setColour(juce::Slider::thumbColourId,ice);
        setColour(juce::Slider::trackColourId,blue);
        setColour(juce::Slider::backgroundColourId,edge);
        setColour(juce::Slider::textBoxTextColourId,ink);
        setColour(juce::Slider::textBoxBackgroundColourId,lcd);
        setColour(juce::Slider::textBoxOutlineColourId,edge);
        setColour(juce::TextButton::buttonColourId,juce::Colour(0xff383c3b));
        setColour(juce::TextButton::buttonOnColourId,juce::Colour(vintage::key));
        setColour(juce::TextButton::textColourOffId,white);
        setColour(juce::TextButton::textColourOnId,ink);
        setColour(juce::Label::textColourId,white);
    }
    void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider& slider) override {
        const float side=(float)juce::jmin(w,h)-12.f;
        if(side<=0.f)return;
        auto r=juce::Rectangle<float>((float)x,(float)y,(float)w,(float)h).withSizeKeepingCentre(side,side);
        const auto c=r.getCentre();const float radius=side*.46f, angle=start+pos*(end-start);
        auto arc=[&](float a,float b,juce::Colour colour){
            if(b<=a)return;
            juce::Path p;p.addCentredArc(c.x,c.y,radius,radius,0.f,a,b,true);
            g.setColour(colour);g.strokePath(p,juce::PathStrokeType(4.f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        };
        arc(start,end,edge);arc(start,angle,slider.isEnabled()?blue:muted);
        auto inner=r.reduced(11.f);
        g.setColour(black);g.fillEllipse(inner.expanded(2.f));
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff414342),inner.getX(),inner.getY(),juce::Colour(0xff191b1a),inner.getRight(),inner.getBottom(),false));
        g.fillEllipse(inner);g.setColour(juce::Colour(0xff555951));g.drawEllipse(inner,1.3f);
        const float dx=std::sin(angle),dy=-std::cos(angle), ir=inner.getWidth()*.5f;
        g.setColour(slider.isEnabled()?ice:muted);
        g.drawLine(c.x+dx*ir*.56f,c.y+dy*ir*.56f,c.x+dx*ir*.88f,c.y+dy*ir*.88f,3.0f);
    }
};
}

class GlassEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit GlassEditor(GlassProcessor& p):AudioProcessorEditor(p),processor(p) {
        setLookAndFeel(&skin);setOpaque(true);
        if(auto xml=juce::XmlDocument::parse(juce::String::fromUTF8(BinaryData::sas_logo_svg,BinaryData::sas_logo_svgSize)))
            sasLogo=juce::Drawable::createFromSVG(*xml);
        for(int i=0;i<panel::pageCount;i++){
            auto& b=tabs[i];b.setButtonText(panel::keys[i]);
            b.setTooltip(juce::String(panel::subtitles[i]));
            b.onClick=[this,i]{go(static_cast<panel::Page>(i));};
            addAndMakeVisible(b);
        }
        for(int i=0;i<4;i++){
            auto& b=rowButtons[i];auto& s=rowSliders[i];
            b.onClick=[this,i]{selectRow(i);};addChildComponent(b);
            s.setSliderStyle(juce::Slider::LinearHorizontal);
            s.setTextBoxStyle(juce::Slider::TextBoxRight,true,150,25);s.setRange(0,100,1);
            s.setColour(juce::Slider::trackColourId,ink);s.setColour(juce::Slider::backgroundColourId,lcdTrack);s.setColour(juce::Slider::thumbColourId,ink);
            s.onDragStart=[this,i]{beginRowGesture(i);};
            s.onDragEnd=[this,i]{finishGesture(rowGesture[i]);};
            s.onValueChange=[this,i]{const int param=rowIndex(i);if(param>=0)editParam(param,(int)rowSliders[i].getValue(),rowGesture[i]);};
            addChildComponent(s);
        }
        setupDial(master,"MASTER — LEVEL");setupDial(para,"PARA — select or edit");
        master.setRange(0,100,1);
        master.setValue(processor.parameter(GS_LEVEL).get(),juce::dontSendNotification);
        master.onDragStart=[this]{beginGesture(masterGesture,GS_LEVEL);};
        master.onDragEnd=[this]{finishGesture(masterGesture);};
        master.onValueChange=[this]{editParam(GS_LEVEL,(int)master.getValue(),masterGesture);};
        para.onDragStart=[this]{if(model.editing)beginGesture(paraGesture,model.parameter());};
        para.onDragEnd=[this]{finishGesture(paraGesture);};
        para.onValueChange=[this]{
            if(model.page==panel::Home)model.pending=(int)para.getValue();
            else if(model.canEdit()){
                if(model.editing)editParam(model.parameter(),(int)para.getValue(),paraGesture);
                else model.cursor=(int)para.getValue();
            }
            refreshRows();repaint();
        };
        for(auto* b:{&paraPush,&prev,&next,&importButton,&exportButton,&syncButton,&holdButton})addAndMakeVisible(*b);
        syncButton.setButtonText("SYNC USB");syncButton.setTooltip("Connect directly to BlackBox USB MIDI");syncButton.onClick=[this]{if(haveDevice()){bridge.disconnect();invalidateDevice();bridgeMessage("USB disconnected");updateSyncControls();}else refreshDeviceSlots();};
        for(auto* b:{&deviceRefresh,&deviceRead,&deviceSend,&bankSelect,&backupBank,&restoreBank})addAndMakeVisible(*b);
        addAndMakeVisible(deviceSlots);addAndMakeVisible(deviceStatus);addAndMakeVisible(bankBox);bankBox.setTextWhenNothingSelected("Select bank");bankBox.onChange=[this]{bankArmed=false;cancelConfirmation();updateSyncControls();};bankSelect.onClick=[this]{requestBank();};backupBank.onClick=[this]{requestBackup();};restoreBank.onClick=[this]{requestRestore();};addAndMakeVisible(midiIn);addAndMakeVisible(midiOut);
        midiIn.setTextWhenNothingSelected("USB MIDI IN");midiOut.setTextWhenNothingSelected("USB MIDI OUT");
        midiIn.onChange=[this]{bridge.disconnect();invalidateDevice();updateSyncControls();};midiOut.onChange=[this]{bridge.disconnect();invalidateDevice();updateSyncControls();};refreshPorts();
        deviceStatus.setColour(juce::Label::textColourId,muted);
        deviceStatus.setJustificationType(juce::Justification::centred);
        deviceStatus.setText("Connect BlackBox via USB. Select MIDI IN / OUT, then refresh.",juce::dontSendNotification);
        deviceSlots.setTextWhenNothingSelected("Select device slot");
        deviceSlots.onChange=[this]{cancelConfirmation();updateSyncControls();};
        presetName.onTextChange=[this]{cancelConfirmation();updateSyncControls();};
        deviceRefresh.onClick=[this]{refreshDeviceSlots();};
        deviceRead.onClick=[this]{requestDeviceRead();};
        deviceSend.onClick=[this]{requestDeviceWrite();};
        updateSyncControls();
        addAndMakeVisible(presetName);presetName.setTextToShowWhenEmpty("Preset name",muted);
        addAndMakeVisible(savedPresets);savedPresets.setTextWhenNothingSelected("Select saved preset");
        presetName.setJustification(juce::Justification::centred);
        for(auto* box:{&savedPresets,&midiIn,&midiOut,&bankBox,&deviceSlots})
            box->setJustificationType(juce::Justification::centred);
        for(auto* b:{&saveLocal,&loadLocal,&newLocal})addAndMakeVisible(*b);
        saveLocal.onClick=[this]{saveNamed();};loadLocal.onClick=[this]{loadNamed();};
        newLocal.onClick=[this]{presetName.clear();presetName.grabKeyboardFocus();status.setText("Edit current sound, then Save as",juce::dontSendNotification);};refreshLibrary();
        for(int i=0;i<advancedCount;i++){
            auto& a=advancedSliders[i];const int param=advancedParams[i];
            a.setName(bp_names[param]);a.setSliderStyle(juce::Slider::LinearHorizontal);
            a.setRange(0,bp_max(param),1);a.setTextBoxStyle(juce::Slider::TextBoxRight,true,95,24);
            a.setColour(juce::Slider::trackColourId,lcd);
            a.setColour(juce::Slider::thumbColourId,lcd);
            a.setColour(juce::Slider::textBoxTextColourId,white);
            a.setColour(juce::Slider::textBoxBackgroundColourId,black);
            a.setTextBoxIsEditable(false);
            a.textFromValueFunction=[param](double v){return parameterText(param,v);};
            a.onDragStart=[this,i,param]{beginGesture(advancedGestures[i],param);};
            a.onDragEnd=[this,i]{finishGesture(advancedGestures[i]);};
            a.onValueChange=[this,i,param]{editParam(param,(int)advancedSliders[i].getValue(),advancedGestures[i]);};
            addAndMakeVisible(a);
        }
        holdButton.setClickingTogglesState(true);
        holdButton.onClick=[this]{int gesture=-1;editParam(BP_FREEZE_ON,holdButton.getToggleState()?1:0,gesture);};
        paraPush.onClick=[this]{
            if(model.page==panel::Home){load(model.pending);return;}
            if(model.canEdit()){finishGesture(paraGesture);model.push();syncPara();refreshRows();repaint();}
        };
        prev.onClick=[this]{load(processor.getCurrentProgram()-1);};
        next.onClick=[this]{load(processor.getCurrentProgram()+1);};
        importButton.onClick=[this]{choose(false);};exportButton.onClick=[this]{choose(true);};
        status.setColour(juce::Label::textColourId,muted);status.setJustificationType(juce::Justification::centredLeft);
        status.setText("DSP LIVE / 6 MODELS / BETA",juce::dontSendNotification);addAndMakeVisible(status);
        setSize(1190,744);go(panel::Home);refreshAdvanced();startTimerHz(30);
    }
    ~GlassEditor() override {
        stopTimer();endAllGestures();chooser.reset();setLookAndFeel(nullptr);
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(black);
        g.setColour(body);g.fillRoundedRectangle(8.f,8.f,1174.f,728.f,12.f);
        g.setColour(edge);g.drawRoundedRectangle(8.f,8.f,1174.f,728.f,12.f,1.f);
        drawLogo(g,26,23,3);
        write(g,"0.9.0-BETA.1",244,25,145,24,12.f,muted);
        if(sasLogo) sasLogo->drawWithin(g,juce::Rectangle<float>((float)vintage::sasX(920),(float)vintage::sasTop,(float)vintage::sasWidth,(float)vintage::sasHeight),juce::RectanglePlacement::centred,.9f);
        g.setColour(edge);g.drawHorizontalLine(64,24,896);
        g.setColour(black);g.fillRoundedRectangle(173.f,79.f,574.f,264.f,10.f);
        g.setColour(lcd);g.fillRoundedRectangle(181.f,87.f,558.f,248.f,5.f);
        g.setColour(edge);g.drawRoundedRectangle(181.f,87.f,558.f,248.f,5.f,1.f);
        const auto active=processor.getCurrentProgram();
        const auto code=juce::String("P")+juce::String(active+1).paddedLeft('0',2)+(processor.factoryUnchanged()?"":" *");
        write(g,juce::String(panel::titles[model.page]),198,95,335,23,17.f,ink,true);
        write(g,code,608,95,110,23,15.f,ink,false,juce::Justification::centredRight);
        g.setColour(ink.withAlpha(.65f));g.drawHorizontalLine(120,198.f,722.f);
        if(model.page==panel::Home){
            write(g,modelNames[processor.value(BP_MODE)],198,128,524,22,16.f,ink,true);
            g.setColour(ink);g.fillRect(198,154,524,39);
            write(g,(presetName.getText().isNotEmpty()?presetName.getText():juce::String(programNames[active])).toUpperCase(),206,155,508,37,29.f,lcd,true);
            const char* blocks[]={"SYN","FRZ","MOD","DLY","REV"};
            for(int i=0;i<5;i++){
                const int x=198+i*106;
                const bool enabled=i==0||(i==1&&processor.parameter(BP_FREEZE_ON).get())||(i==2&&processor.parameter(BP_CH_ON).get())||(i==3&&processor.parameter(BP_DL_ON).get())||(i==4&&processor.parameter(BP_RV_ON).get());
                g.setColour(enabled?ink:lcdTrack);g.fillRoundedRectangle((float)x,201.f,100.f,33.f,3.f);
                write(g,juce::String(blocks[i])+(enabled?" ON":" OFF"),x,201,100,33,13.f,enabled?lcd:ink,true,juce::Justification::centred);
            }
            meter(g,"IN",heldInput,244);meter(g,"OUT",heldOutput,266);
            write(g,juce::String("SELECT: ")+programNames[model.pending],198,288,524,18,14.f,ink);
            write(g,"PARA: SELECT  /  PUSH: LOAD",198,309,524,18,12.f,ink);
        }else{
            write(g,model.editing?"PARA: VALUE  /  PUSH: OK":"PARA: SELECT  /  PUSH: EDIT",198,309,524,18,12.f,ink);
        }
        write(g,"MASTER",25,94,133,25,15.f,white,true,juce::Justification::centred);
        write(g,juce::String(processor.parameter(GS_LEVEL).get())+"%",25,242,133,24,18.f,white,true,juce::Justification::centred);
        write(g,"PARA",762,94,133,25,15.f,white,true,juce::Justification::centred);
        for(int i=0;i<7;i++)write(g,panel::subtitles[i],25+i*125,397,120,18,11.f,i==model.page?lcd:muted,false,juce::Justification::centred);
        // Desktop only: always-visible direct controls and a parameter illustration.
        g.setColour(black);g.fillRoundedRectangle(25.f,466.f,870.f,214.f,7.f);
        g.setColour(edge);g.drawRoundedRectangle(25.f,466.f,870.f,214.f,7.f,1.f);
        write(g,"ENVELOPE",42,476,278,22,15.f,white,true);
        g.setColour(edge);g.drawRect(42,504,298,151);
        const float attack=sx_attack_ms(processor.parameter(GS_ATTACK).get()*.01f);
        const float release=sx_release_ms(processor.parameter(GS_RELEASE).get()*.01f);
        const float total=attack+release+200.f;
        const float a=juce::jlimit(10.f,248.f,280.f*attack/total);
        const float r=juce::jlimit(10.f,280.f-a,280.f*release/total);
        const float x=48.f,y=647.f,top=516.f;
        juce::Path envelope;envelope.startNewSubPath(x,y);
        for(int k=1;k<=32;k++){float t=k/32.f;envelope.lineTo(x+a*t,y-(y-top)*(t*t*(3.f-2.f*t)));}
        const float end=x+280.f-r;
        envelope.lineTo(end,top);
        for(int k=1;k<=40;k++){float t=k/40.f;envelope.lineTo(end+r*t,top+(y-top)*(1.f-(1.f-t)*(1.f-t)));}
        g.setColour(lcd);g.strokePath(envelope,juce::PathStrokeType(2.f));
        write(g,"ATTACK / RELEASE",42,656,298,16,10.f,muted);
        for(int i=0;i<advancedCount;i++)write(g,advancedLabels[i],365,476+i*27,164,26,12.f,white,true);
        write(g,"FREEZE / HOLD",365,476+advancedCount*27,164,26,12.f,white,true);
        g.setColour(edge);g.drawVerticalLine(916,72,722);
        write(g,"PRESET LIBRARY",934,90,230,25,17.f,white,true,juce::Justification::centred);
        write(g,"Local presets",934,120,230,24,12.f,muted,false,juce::Justification::centred);
        write(g,"BLACKBOX / USB",934,333,230,27,17.f,white,true,juce::Justification::centred);
        write(g,"Stop playing before transfers",934,666,230,20,12.f,muted,false,juce::Justification::centred);
    }
    void resized() override {
        master.setBounds(27,119,130,130);para.setBounds(763,119,130,130);
        paraPush.setBounds(779,270,99,32);
        importButton.setBounds(584,23,94,30);exportButton.setBounds(686,23,94,30);syncButton.setBounds(788,23,106,30);
        for(int i=0;i<7;i++)tabs[i].setBounds(25+i*125,351,120,42);
        for(int i=7;i<panel::pageCount;i++)tabs[i].setBounds(244+(i-7)*145,421,140,34);
        for(int i=0;i<4;i++){rowButtons[i].setBounds(198,132+i*42,170,34);rowSliders[i].setBounds(378,132+i*42,344,34);}
        for(int i=0;i<advancedCount;i++)advancedSliders[i].setBounds(529,476+i*27,348,26);
        holdButton.setBounds(529,476+advancedCount*27,348,25);
        prev.setBounds(25,690,178,34);next.setBounds(717,690,178,34);status.setBounds(216,690,489,34);
        presetName.setBounds(934,155,230,32);savedPresets.setBounds(934,197,230,32);saveLocal.setBounds(934,240,112,34);loadLocal.setBounds(1052,240,112,34);newLocal.setBounds(934,282,230,32);
        midiIn.setBounds(934,362,230,27);midiOut.setBounds(934,394,230,27);deviceRefresh.setBounds(934,426,112,29);bankSelect.setBounds(1052,426,112,29);bankBox.setBounds(934,460,230,27);deviceSlots.setBounds(934,491,230,27);deviceRead.setBounds(934,523,230,29);deviceSend.setBounds(934,557,230,30);backupBank.setBounds(934,592,112,29);restoreBank.setBounds(1052,592,112,29);deviceStatus.setBounds(934,625,230,38);
    }
private:
    static constexpr int advancedCount=6;
    static constexpr int advancedParams[advancedCount]={GS_ATTACK,GS_RELEASE,BP_SENS,BP_FOCUS,BP_SHAPE,BP_BODY};
    static constexpr const char* advancedLabels[advancedCount]={"ATTACK","RELEASE","SENSITIVITY","LOW END FOCUS","HARMONIC SHAPE","BODY MODEL"};
    static juce::String parameterText(int param,double v){
        if(param==GS_ATTACK)return juce::String((int)(sx_attack_ms((float)v*.01f)+.5f))+" ms";
        if(param==GS_RELEASE)return juce::String((int)(sx_release_ms((float)v*.01f)+.5f))+" ms";
        if(param==BP_BODY){const char* names[]={"OFF","STRINGS","GLASS","REED","VELVET"};return names[juce::jlimit(0,4,(int)v)];}
        if(param==BP_SHAPE)return juce::String((int)(100*v/63.+.5))+"%";
        return juce::String((int)v)+"%";
    }
    void drawLogo(juce::Graphics& g,int x,int y,int scale){
        g.setColour(lcd);
        for(unsigned l=0;l<DREAM_LOGO_LETTERS;l++)for(unsigned row=0;row<DREAM_GLYPH_H;row++)for(unsigned col=0;col<DREAM_GLYPH_W;col++)
            if(dream_logo_pixel(l,col,row))g.fillRect(x+(int)(l*DREAM_GLYPH_STEP+col)*scale,y+(int)row*scale,scale-1,scale-1);
    }
    void write(juce::Graphics& g,const juce::String& text,int x,int y,int w,int h,float size,juce::Colour colour,bool bold=false,juce::Justification j=juce::Justification::centredLeft){
        g.setColour(colour);
        if((colour==ink||colour==lcd)&&lcdFace!=nullptr)
            g.setFont(juce::FontOptions(lcdFace).withHeight(size));
        else g.setFont(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain));
        g.drawFittedText(text,x,y,w,h,j,1);
    }
    void meter(juce::Graphics& g,const char* label,float peak,int y){
        write(g,label,198,y,34,15,12.f,ink,true);
        const int n=vintage::segments(peak);
        for(int i=0;i<16;++i){
            g.setColour(i<n?(i==15?juce::Colour(0xff995724):ink):lcdTrack);
            g.fillRect(240+i*30,y+3,27,10);
        }
    }
    float heldInput=0.f,heldOutput=0.f;
    int rowIndex(int row) const {return row>=0&&row<panel::counts[model.page]?panel::rows[model.page][row]:-1;}
    void setupDial(juce::Slider& s,const char* name){
        s.setName(name);s.setTooltip(name);s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
        s.setRotaryParameters(juce::MathConstants<float>::pi*1.25f,juce::MathConstants<float>::pi*2.75f,true);
        addAndMakeVisible(s);
    }
    void editParam(int i,int v,int gesture){
        if(i<0||i>=BP_COUNT)return;
        auto& param=processor.parameter(i);
        if(processor.value(i)==v)return;
        const bool ongoing=gesture==i;
        if(!ongoing)param.beginChangeGesture();
        processor.setParam(i,v);
        if(!ongoing)param.endChangeGesture();
        repaint();
    }
    void beginGesture(int& slot,int param){finishGesture(slot);if(param>=0){slot=param;processor.parameter(param).beginChangeGesture();}}
    void finishGesture(int& slot){if(slot>=0){processor.parameter(slot).endChangeGesture();slot=-1;}}
    void beginRowGesture(int i){selectRow(i);beginGesture(rowGesture[i],rowIndex(i));}
    void endAllGestures(){finishGesture(masterGesture);finishGesture(paraGesture);for(auto& i:rowGesture)finishGesture(i);for(auto& i:advancedGestures)finishGesture(i);}
    void selectRow(int i){finishGesture(paraGesture);model.select(i);syncPara();refreshRows();repaint();}
    void load(int i){endAllGestures();presetName.clear();processor.setCurrentProgram(panel::wrapPreset(i));go(panel::Home);}
    void go(panel::Page page){
        endAllGestures();model.go(page,processor.getCurrentProgram());
        for(int i=0;i<panel::pageCount;i++)tabs[i].setToggleState(i==page,juce::dontSendNotification);
        syncPara();refreshRows();repaint();
    }
    void syncPara(){
        const bool home=model.page==panel::Home,editable=model.canEdit();
        para.setEnabled(home||editable);paraPush.setEnabled(home||editable);
        if(home){para.setRange(0,BP_TOTAL_PROGRAMS-1,1);para.setValue(model.pending,juce::dontSendNotification);paraPush.setButtonText("LOAD");}
        else if(editable){
            if(model.editing){para.setRange(0,bp_max(model.parameter()),1);para.setValue(processor.value(model.parameter()),juce::dontSendNotification);}
            else {para.setRange(0,panel::counts[model.page]-1,1);para.setValue(model.cursor,juce::dontSendNotification);}
            paraPush.setButtonText(model.editing?"OK":"EDIT");
        }else paraPush.setButtonText("N/A");
    }
    void refreshRows(){
        for(int i=0;i<4;i++){
            const int param=rowIndex(i);const bool visible=param>=0;
            rowButtons[i].setVisible(visible);rowSliders[i].setVisible(visible);
            if(!visible)continue;
            rowButtons[i].setButtonText(panel::parameterLabels[param]);
            rowButtons[i].setColour(juce::TextButton::buttonColourId,lcdTrack);
            rowButtons[i].setColour(juce::TextButton::textColourOffId,ink);
            rowButtons[i].setToggleState(model.cursor==i,juce::dontSendNotification);
            if(!rowSliders[i].isMouseButtonDown()){
                if(rowSliders[i].getMaximum()!=bp_max(param))rowSliders[i].setRange(0,bp_max(param),1);
                if(param==BP_MODE)rowSliders[i].textFromValueFunction=[](double v){return juce::String(modelNames[juce::jlimit(0,BP_MODEL_COUNT-1,(int)v)]);};
                else if(param==BP_CH_ON||param==BP_RV_ON||param==BP_DL_ON||param==BP_LEGATO||param==BP_VINTAGE||param==BP_FREEZE_ON)rowSliders[i].textFromValueFunction=[](double v){return juce::String(v>=.5?"ON":"OFF");};
                else if(param==BP_BODY)rowSliders[i].textFromValueFunction=[](double v){const char* names[]={"OFF","STRINGS","GLASS","REED","VELVET"};return juce::String(names[juce::jlimit(0,4,(int)v)]);};
                else if(param==GS_ATTACK)rowSliders[i].textFromValueFunction=[](double v){return juce::String((int)(sx_attack_ms((float)v*.01f)+.5f))+" ms";};
                else if(param==GS_RELEASE)rowSliders[i].textFromValueFunction=[](double v){return juce::String((int)(sx_release_ms((float)v*.01f)+.5f))+" ms";};
                else if(param==BP_DL_TIME)rowSliders[i].textFromValueFunction=[](double v){return juce::String((int)(bfx_delay_ms((float)v*.01f)+.5f))+" ms";};
                else rowSliders[i].textFromValueFunction=nullptr;
                // Text entry is deliberately read-only: the time readout is a
                // physical display of the normalized 0..100 dial position.
                rowSliders[i].setTextBoxIsEditable(false);
                rowSliders[i].setValue(processor.value(param),juce::dontSendNotification);
                rowSliders[i].updateText();
            }
        }
    }
    void timerCallback() override {
        if(++syncTick>=6){syncTick=0;if(auto reply=bridge.poll())finishDeviceRequest(*reply);}
        heldInput=vintage::decay(heldInput,processor.takeInputPeak());
        heldOutput=vintage::decay(heldOutput,processor.takeOutputPeak());
        if(!master.isMouseButtonDown())master.setValue(processor.parameter(GS_LEVEL).get(),juce::dontSendNotification);
        if(model.editing&&model.canEdit()&&!para.isMouseButtonDown())para.setValue(processor.value(model.parameter()),juce::dontSendNotification);
        refreshRows();refreshAdvanced();repaint();
        // Preview branch only: native editor capture after the real GUI refresh.
        static bool captured=false;
        if(!captured && juce::SystemStats::getEnvironmentVariable("DREAM_CAPTURE_UI","0")=="1"){
            captured=true;
            const auto directory=juce::File::getCurrentWorkingDirectory().getChildFile("validation");
            directory.createDirectory();
            const auto capture=[&](const char* name){
                auto image=createComponentSnapshot(getLocalBounds(),true,1.0f);
                juce::FileOutputStream stream(directory.getChildFile(name));
                juce::PNGImageFormat png;
                if(stream.openedOk()){png.writeImageToStream(image,stream);stream.flush();}
            };
            capture("Dream-Synth-Beta-UI-Home.png");
            go(panel::FX);capture("Dream-Synth-Beta-UI-Synth.png");
            go(panel::Home);
        }
    }
    void refreshAdvanced(){
        for(int i=0;i<advancedCount;i++)if(!advancedSliders[i].isMouseButtonDown()){
            advancedSliders[i].setValue(processor.parameter(advancedParams[i]).get(),juce::dontSendNotification);
            advancedSliders[i].updateText();
        }
        const bool hold=processor.parameter(BP_FREEZE_ON).get()!=0;
        holdButton.setToggleState(hold,juce::dontSendNotification);holdButton.setButtonText(hold?"ON / FROZEN":"OFF / LIVE");
    }
    void bridgeMessage(const juce::String& text){deviceStatus.setText(text,juce::dontSendNotification);}
    void cancelConfirmation(){stagedWrite=juce::var{};stagedRestore=juce::var{};bankArmed=false;deviceSend.setButtonText("SEND TO DEVICE");}
    bool haveDevice() const{return deviceSession.isNotEmpty()&&deviceNames.size()==40;}
    bool slotReady() const{return haveDevice()&&bankBox.getSelectedId()==activeBank+1&&deviceSlots.getSelectedId()>=1&&deviceSlots.getSelectedId()<=40;}
    void updateSyncControls(){
        const bool idle=!bridge.busy();
        deviceRefresh.setEnabled(idle);syncButton.setEnabled(idle);syncButton.setButtonText(haveDevice()?"DISCONNECT":"SYNC USB");midiIn.setEnabled(idle);midiOut.setEnabled(idle);deviceSlots.setEnabled(idle&&haveDevice()&&bankBox.getSelectedId()==activeBank+1);
        deviceRead.setEnabled(idle&&slotReady()&&!deviceNames[deviceSlots.getSelectedId()-1].isVoid());
        deviceSend.setEnabled(idle&&slotReady());bankBox.setEnabled(idle&&haveDevice());bankSelect.setEnabled(idle&&haveDevice()&&!hardwareDirty&&bankBox.getSelectedId()>0&&bankBox.getSelectedId()-1!=activeBank);bankSelect.setButtonText(bankArmed?"CONFIRM":"OPEN BANK");backupBank.setEnabled(idle&&haveDevice()&&bankBox.getSelectedId()>0);restoreBank.setEnabled(idle&&haveDevice());restoreBank.setButtonText(stagedRestore.isObject()?"CONFIRM":"RESTORE");
    }
    void invalidateDevice(){deviceSession.clear();deviceNames.clear();bankRows.clear();bankBox.clear(juce::dontSendNotification);activeBank=-1;bankArmed=false;deviceSlots.clear(juce::dontSendNotification);cancelConfirmation();}
    void queueDevice(juce::var request,const juce::String& op){
        auto error=bridge.start(request);if(error.isNotEmpty()){invalidateDevice();bridgeMessage(error);updateSyncControls();return;}
        bridgeOp=op;bridgeMessage("Communicating with BlackBox USB...");updateSyncControls();
    }
    void refreshPorts(){
        auto refill=[](juce::ComboBox& box,juce::Array<juce::MidiDeviceInfo>& old,const juce::Array<juce::MidiDeviceInfo>& now){
            juce::String previous;int selected=box.getSelectedId()-1;if(juce::isPositiveAndBelow(selected,old.size()))previous=old[selected].identifier;
            old=now;box.clear(juce::dontSendNotification);int found=0,automatic=0,matches=0;
            for(int i=0;i<old.size();++i){auto n=old[i].name;box.addItem(n,i+1);if(old[i].identifier==previous)found=i+1;
                auto compact=n.toLowerCase().removeCharacters(" -_");if(compact.contains("blackbox")){automatic=i+1;++matches;}}
            box.setSelectedId(found?found:matches==1?automatic:0,juce::dontSendNotification);
        };
        refill(midiIn,inputPorts,juce::MidiInput::getAvailableDevices());refill(midiOut,outputPorts,juce::MidiOutput::getAvailableDevices());
    }
    void refreshDeviceSlots(){
        if(bridge.busy())return;
        refreshPorts();invalidateDevice();const int in=midiIn.getSelectedId()-1,out=midiOut.getSelectedId()-1;
        if(!juce::isPositiveAndBelow(in,inputPorts.size())||!juce::isPositiveAndBelow(out,outputPorts.size())){bridgeMessage("Select BlackBox USB MIDI IN and OUT, then refresh.");updateSyncControls();return;}
        bridge.selectPorts(inputPorts[in].identifier,outputPorts[out].identifier);auto req=DreamSyncClient::object();DreamSyncClient::put(req,"op","list");queueDevice(req,"list");
    }
    juce::var slotRequest(const char* op){
        auto req=DreamSyncClient::object();DreamSyncClient::put(req,"op",op);
        DreamSyncClient::put(req,"session",deviceSession);DreamSyncClient::put(req,"bank",deviceBank);
        const int slot=deviceSlots.getSelectedId()-1;DreamSyncClient::put(req,"slot",slot);
        DreamSyncClient::put(req,"expectedName",deviceNames[slot]);return req;
    }
    void requestDeviceRead(){
        if(bridge.busy()||!slotReady()||deviceNames[deviceSlots.getSelectedId()-1].isVoid())return;
        cancelConfirmation();queueDevice(slotRequest("read"),"read");
    }
    void requestDeviceWrite(){
        if(bridge.busy()||!slotReady())return;
        if(stagedWrite.isObject()){
            auto req=stagedWrite;cancelConfirmation();queueDevice(req,"write");return;
        }
        auto name=presetName.getText().trim();
        if(name.isEmpty())name=juce::String(programNames[processor.getCurrentProgram()]).substring(0,16);
        bool valid=name.isNotEmpty()&&name.getNumBytesAsUTF8()<=16;
        for(auto p=name.toRawUTF8();*p;++p)if((unsigned char)*p<32||(unsigned char)*p>126)valid=false;
        if(!valid){bridgeMessage("Use a preset name of 1–16 printable ASCII characters.");return;}
        auto req=slotRequest("write");DreamSyncClient::put(req,"name",name);
        DreamSyncClient::put(req,"preset",juce::JSON::parse(processor.exportJson()));DreamSyncClient::put(req,"confirm",true);
        bankArmed=false;stagedRestore=juce::var{};stagedWrite=req;deviceSend.setButtonText("CONFIRM SEND");updateSyncControls();
        const auto old=deviceNames[deviceSlots.getSelectedId()-1];
        bridgeMessage((old.isVoid()?juce::String("Save to empty slot"):juce::String("Overwrite ")+(old.toString().isEmpty()?juce::String("UNNAMED"):old.toString()))+
            " P"+juce::String(deviceSlots.getSelectedId()-1).paddedLeft('0',2)+" with "+name+"? Stop playing, then confirm. Snapshot captured.");
    }
    void requestBackup(){
        int idx=bankBox.getSelectedId()-1;if(bridge.busy()||!haveDevice()||!juce::isPositiveAndBelow(idx,bankRows.size()))return;
        cancelConfirmation();auto req=DreamSyncClient::object();DreamSyncClient::put(req,"op","backup");DreamSyncClient::put(req,"session",deviceSession);
        DreamSyncClient::put(req,"index",idx);DreamSyncClient::put(req,"revision",bankRows[idx].getProperty("revision",{}));DreamSyncClient::put(req,"uid",bankRows[idx].getProperty("uid",{}));queueDevice(req,"backup");
    }
    void requestRestore(){
        if(bridge.busy()||!haveDevice())return;
        if(stagedRestore.isObject()){
            auto req=DreamSyncClient::object();DreamSyncClient::put(req,"op","restore");DreamSyncClient::put(req,"session",deviceSession);DreamSyncClient::put(req,"archive",stagedRestore);DreamSyncClient::put(req,"confirm",true);cancelConfirmation();queueDevice(req,"restore");return;
        }
        cancelConfirmation();auto session=deviceSession;
        chooser=std::make_unique<juce::FileChooser>("Restore Dream Bank (new bank)",presetFolder(),"*.dreambank");
        auto safe=juce::Component::SafePointer<GlassEditor>(this);
        chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe,session](const juce::FileChooser& f){
            if(!safe||safe->bridge.busy()||safe->deviceSession!=session)return;auto file=f.getResult();if(!file.existsAsFile())return;
            if(file.getSize()>160000||file.getSize()<=0){safe->bridgeMessage("Invalid bank file size");return;}
            auto v=juce::JSON::parse(file.loadFileAsString());if(!v.isObject()||v.getProperty("format",{}).toString()!="DreamBank-1"){safe->bridgeMessage("Invalid bank file");return;}
            safe->cancelConfirmation();safe->stagedRestore=v;safe->bridgeMessage("Restore to NEW bank. Stop playing and confirm.");safe->updateSyncControls();
        });
    }
    void saveBackup(juce::var archive){
        auto name=juce::File::createLegalFileName(archive.getProperty("name","Dream Bank").toString());
        chooser=std::make_unique<juce::FileChooser>("Save Dream Bank",presetFolder().getChildFile(name+".dreambank"),"*.dreambank");
        auto safe=juce::Component::SafePointer<GlassEditor>(this);
        chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,[safe,archive](const juce::FileChooser& f){
            if(!safe)return;auto file=f.getResult();if(file==juce::File{})return;
            safe->bridgeMessage(file.withFileExtension("dreambank").replaceWithText(juce::JSON::toString(archive))?"Bank backup saved":"Backup save failed");
        });
    }
    void requestBank(){
        if(bridge.busy()||!haveDevice()||hardwareDirty)return;int idx=bankBox.getSelectedId()-1;
        if(!juce::isPositiveAndBelow(idx,bankRows.size())||idx==activeBank)return;
        if(!bankArmed){cancelConfirmation();bankArmed=true;bridgeMessage("Bank switch may recall preset. Stop playing, then confirm.");updateSyncControls();return;}
        bankArmed=false;auto req=DreamSyncClient::object();DreamSyncClient::put(req,"op","bank");DreamSyncClient::put(req,"session",deviceSession);
        DreamSyncClient::put(req,"index",idx);DreamSyncClient::put(req,"uid",bankRows[idx].getProperty("uid",{}));DreamSyncClient::put(req,"revision",bankRows[idx].getProperty("revision",{}));DreamSyncClient::put(req,"confirm",true);queueDevice(req,"bank");
    }
    bool installDeviceList(const juce::var& value,int keep){
        auto names=value.getProperty("names",{});auto* list=names.getArray();auto session=value.getProperty("session",{}).toString();
        auto bank=value.getProperty("bank",{});auto n=(juce::int64)bank;
        if(!list||list->size()!=40||session.isEmpty()||session.length()>100||(!bank.isInt()&&!bank.isInt64())||n<0||n>0xffffffffLL)return false;
        for(auto item:*list)if(!item.isVoid()&&(!item.isString()||item.toString().length()>16))return false;
        auto banks=value.getProperty("banks",{});auto* rows=banks.getArray();int active=int(value.getProperty("activeBank",-1));
        if(!rows||rows->size()!=8||active<0||active>=8)return false;
        bankRows=*rows;activeBank=active;hardwareDirty=bool(value.getProperty("dirty",false));bankArmed=false;bankBox.clear(juce::dontSendNotification);
        for(int i=0;i<8;++i)if(juce::int64(bankRows[i].getProperty("uid",0))>0){auto name=bankRows[i].getProperty("name",{}).toString();if(name.isEmpty()||name.length()>31)return false;bankBox.addItem(name,i+1);}
        bankBox.setSelectedId(active+1,juce::dontSendNotification);deviceSession=session;deviceBank=bank;deviceNames=*list;deviceSlots.clear(juce::dontSendNotification);
        for(int i=0;i<40;i++)deviceSlots.addItem("P"+juce::String(i).paddedLeft('0',2)+"  "+(deviceNames[i].isVoid()?juce::String("EMPTY"):(deviceNames[i].toString().isEmpty()?juce::String("UNNAMED"):deviceNames[i].toString())),i+1);
        if(keep>=1&&keep<=40)deviceSlots.setSelectedId(keep,juce::dontSendNotification);
        return true;
    }
    void finishDeviceRequest(const juce::var& value){
        cancelConfirmation();
        if(!(bool)value.getProperty("ok",false)){
            invalidateDevice();bridgeMessage(value.getProperty("error","USB request failed").toString());updateSyncControls();return;
        }
        if(bridgeOp=="backup"){saveBackup(value.getProperty("archive",{}));bridgeMessage("Bank read. Save the backup.");}
        else if(bridgeOp=="restore"){if(installDeviceList(value,0))bridgeMessage("Restored new bank / verified");else{invalidateDevice();bridgeMessage("Restore outcome unknown. Refresh.");}}
        else if(bridgeOp=="list"||bridgeOp=="bank"){
            if(!installDeviceList(value,0)){invalidateDevice();bridgeMessage("Invalid device directory");}
            else bridgeMessage(hardwareDirty?"Save unsaved hardware edits before bank switch.":"Connected / "+value.getProperty("firmware",{}).toString()+" / Select slot");
        }else if(bridgeOp=="read"){
            if(processor.importJson(juce::JSON::toString(value.getProperty("preset",{})))){
                presetName.setText(value.getProperty("name",{}).toString(),false);go(panel::Home);
                bridgeMessage("Read to plugin. SAVE AS to keep a local copy.");
            }else bridgeMessage("Unsupported preset; plugin settings unchanged.");
        }else if(bridgeOp=="write"){
            if((bool)value.getProperty("verified",false)&&installDeviceList(value,deviceSlots.getSelectedId()))bridgeMessage("Saved to BlackBox / read-back verified");
            else {invalidateDevice();bridgeMessage("Write outcome unknown. Refresh before retry.");}
        }
        updateSyncControls();
    }
    juce::File presetFolder() const {return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Dream Synth OS").getChildFile("Presets");}
    void refreshLibrary(){savedPresets.clear(juce::dontSendNotification);savedFiles.clear();presetFolder().findChildFiles(savedFiles,juce::File::findFiles,false,"*.json");for(int i=0;i<savedFiles.size();i++)savedPresets.addItem(savedFiles[i].getFileNameWithoutExtension(),i+1);}
    void saveNamed(){
        auto name=juce::File::createLegalFileName(presetName.getText().trim());
        if(name.isEmpty())name=programNames[processor.getCurrentProgram()];
        auto folder=presetFolder();if(folder.createDirectory().failed()){status.setText("Cannot create preset folder",juce::dontSendNotification);return;}
        auto file=folder.getNonexistentChildFile(name,".json",false);
        if(file.replaceWithText(processor.exportJson())){presetName.setText(file.getFileNameWithoutExtension(),false);refreshLibrary();status.setText("Preset saved locally",juce::dontSendNotification);}
        else status.setText("Preset save failed",juce::dontSendNotification);
    }
    void loadNamed(){int i=savedPresets.getSelectedId()-1;if(!juce::isPositiveAndBelow(i,savedFiles.size()))return;auto file=savedFiles[i];if(file.getSize()<4096&&processor.importJson(file.loadFileAsString())){presetName.setText(file.getFileNameWithoutExtension(),false);go(panel::Home);status.setText("Preset loaded",juce::dontSendNotification);}else status.setText("Preset invalid",juce::dontSendNotification);}
    void choose(bool save){
        chooser=std::make_unique<juce::FileChooser>(save?"Export preset":"Import preset",save?presetFolder().getChildFile(juce::File::createLegalFileName(presetName.getText().isNotEmpty()?presetName.getText():juce::String(programNames[processor.getCurrentProgram()]))+".json"):presetFolder(),"*.json");
        auto safe=juce::Component::SafePointer<GlassEditor>(this);
        chooser->launchAsync(juce::FileBrowserComponent::canSelectFiles|(save?juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::warnAboutOverwriting:juce::FileBrowserComponent::openMode),[safe,save](const juce::FileChooser& f){
            if(!safe)return;auto file=f.getResult();if(file==juce::File{})return;
            const bool ok=save?file.withFileExtension("json").replaceWithText(safe->processor.exportJson()):(file.getSize()<4096&&safe->processor.importJson(file.loadFileAsString()));
            if(ok&&!save){safe->presetName.setText(file.getFileNameWithoutExtension(),false);safe->go(panel::Home);}
            safe->status.setText(ok?(save?"Preset exported":"Preset loaded"):"Preset / file error",juce::dontSendNotification);
        });
    }
    GlassProcessor& processor;HardwareLook skin;panel::Model model;
    std::unique_ptr<juce::Drawable> sasLogo;
    juce::Typeface::Ptr lcdFace=juce::Typeface::createSystemTypefaceFor(BinaryData::dream_lcd_ttf,BinaryData::dream_lcd_ttfSize);
    std::array<juce::TextButton,panel::pageCount> tabs;
    std::array<juce::TextButton,4> rowButtons;
    std::array<juce::Slider,4> rowSliders;
    juce::Slider master,para;
    std::array<juce::Slider,advancedCount> advancedSliders;
    juce::TextButton paraPush{"LOAD"},prev{"< PREV"},next{"NEXT >"},importButton{"IMPORT"},exportButton{"EXPORT"},syncButton{"TO DEVICE"},holdButton{"OFF / LIVE"};
    juce::TextEditor presetName;juce::ComboBox savedPresets;juce::Array<juce::File> savedFiles;juce::TextButton saveLocal{"SAVE AS"},loadLocal{"LOAD"},newLocal{"NEW PRESET"};
    juce::Label status;std::unique_ptr<juce::FileChooser> chooser;
    DreamSyncClient bridge;juce::String bridgeOp,deviceSession;juce::var deviceBank,stagedWrite,stagedRestore;
    juce::Array<juce::var> deviceNames;juce::ComboBox deviceSlots,midiIn,midiOut,bankBox;juce::Array<juce::var> bankRows;int activeBank=-1;bool bankArmed=false,hardwareDirty=false;juce::TextButton bankSelect{"OPEN BANK"},backupBank{"BACKUP"},restoreBank{"RESTORE"};juce::Array<juce::MidiDeviceInfo> inputPorts,outputPorts;
    juce::TextButton deviceRefresh{"REFRESH DEVICE"},deviceRead{"READ TO PLUGIN"},deviceSend{"SEND TO DEVICE"};
    juce::Label deviceStatus;int syncTick=0;
    int masterGesture=-1,paraGesture=-1;std::array<int,4> rowGesture{{-1,-1,-1,-1}};
    std::array<int,advancedCount> advancedGestures{{-1,-1,-1,-1,-1,-1}};
};
juce::AudioProcessorEditor* GlassProcessor::createEditor(){return new GlassEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new GlassProcessor();}
