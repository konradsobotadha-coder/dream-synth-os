// SPDX-License-Identifier: GPL-3.0-only
#include <juce_audio_utils/juce_audio_utils.h>
#include "../../modules/pedal-effects/bowed-core.h"
#include "../../modules/pedal-effects/bowed-harmonic-core.h"
#define BFX_MAX_RATE 192000
#include "../../modules/pedal-effects/bowed-fx.h"
#include "../../modules/pedal-effects/bowed-freeze.h"
#include "../../modules/pedal-effects/bowed-params.h"
#include <array>
#include <cmath>

#include "presets.generated.h"
static const char* const programNames[BP_PROGRAMS]={"Dream Police Lead","Dream Police Rhythm","Candy Lead","Harmonic Synth","Bowed Swell Pad","Body Strings","Glass Strings","Reed Synth","Velvet Pad"};
static const char* const bp_names[BP_COUNT]={"Mix","Texture","Overtone","Tone","Sweep","Attack","Release","Level","Resonance","Chorus On","Chorus Mix","Chorus Rate","Chorus Depth","Reverb On","Reverb Mix","Reverb Decay","Reverb Damp","Synth Mode","Delay On","Delay Mix","Delay Time","Delay Feedback","Sensitivity","Velvet Attack","Harmonic Balance","Legato","Sustain","Low-End Focus","Body Resonance","Harmonic Shape","Vintage Chorus","Freeze Hold","Freeze Mix"};
static const char* const bp_ids[BP_COUNT]={"mix","drive","octave","tone","sweep","attack","release","level","resonance","chorus_on","chorus_mix","chorus_rate","chorus_depth","reverb_on","reverb_mix","reverb_decay","reverb_damp","synth_mode","delay_on","delay_mix","delay_time","delay_feedback","sensitivity","velvet","harmonic_balance","legato","sustain","low_focus","body_resonance","harmonic_shape","vintage_chorus","freeze_hold","freeze_mix"};
static int bp_max(int i){if(i==BP_BODY)return 4;if(i==BP_SHAPE)return 63;return i==BP_CH_ON||i==BP_RV_ON||i==BP_MODE||i==BP_DL_ON||i==BP_LEGATO||i==BP_VINTAGE||i==BP_FREEZE_ON?1:100;}
#include <atomic>
#include "PanelModel.h"
#include "VintagePanel.h"
#include "BinaryData.h"

class GlassProcessor : public juce::AudioProcessor {
public:
    GlassProcessor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)) {
        for(int i=0;i<BP_COUNT;i++) { auto* v=new juce::AudioParameterInt(juce::ParameterID(bp_ids[i],1),bp_names[i],0,bp_max(i),bp_presets[0][i]); addParameter(v); params[i]=v; }
    }
    const juce::String getName() const override { return "Dream Synth"; }
    void prepareToPlay(double sr,int) override { rate=(float)(std::isfinite(sr)&&sr>=8000.0?sr:48000.0); state={}; harmonic={}; lastMode=-1; chorus={}; delay={}; reverb={}; freeze.rate=0.f; resetFreeze.store(false); setLatencySamples(0); inputPeak.store(0); outputPeak.store(0); }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        auto in=l.getMainInputChannelSet(),out=l.getMainOutputChannelSet();
        return (in==juce::AudioChannelSet::mono()||in==juce::AudioChannelSet::stereo())
            && (out==juce::AudioChannelSet::mono()||out==juce::AudioChannelSet::stereo());
    }
    void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&) override {
        juce::ScopedNoDenormals noDenormals;
        uint8_t values[BP_COUNT]; for(int i=0;i<BP_COUNT;i++) values[i]=(uint8_t)params[i]->get();
        uint8_t synth[SX_COUNT];bp_synth_values(values,synth);
        uint8_t chorusParams[BC_COUNT];bp_chorus_values(values,chorusParams);
        if(resetFreeze.exchange(false))freeze.rate=0.f;
        const int mode=values[BP_MODE];
        if(lastMode!=mode){state={};harmonic={};lastMode=mode;}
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
            float l=values[BP_MODE]==BP_HARMONIC?hs_sample(&harmonic[0],x,synth,rate):bow_sample(&state[0],x,synth,rate);
            float r=in>1?(values[BP_MODE]==BP_HARMONIC?hs_sample(&harmonic[1],y,synth,rate):bow_sample(&state[1],y,synth,rate)):l;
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
    int getNumPrograms() override {return BP_PROGRAMS;}
    int getCurrentProgram() override {return program.load();}
    void setCurrentProgram(int p) override {if(p<0||p>=BP_PROGRAMS)return; program.store(p); for(int i=0;i<BP_COUNT;i++) setParam(i,bp_presets[p][i]);}
    const juce::String getProgramName(int p) override {return p>=0&&p<BP_PROGRAMS?programNames[p]:"";}
    void changeProgramName(int,const juce::String&) override {}
    bool factoryUnchanged() const {
        const int p=program.load();
        for(int i=0;i<BP_COUNT;i++)if(params[i]->get()!=bp_presets[p][i])return false;
        return true;
    }
    juce::AudioParameterInt& parameter(int i) {return *params[(size_t)i];}
    void setParam(int i,int v) {params[i]->setValueNotifyingHost(params[i]->convertTo0to1((float)v));}
    juce::String exportJson() const {
        auto* obj=new juce::DynamicObject(); obj->setProperty("format","DreamSynth-6"); obj->setProperty("module","42575044"); obj->setProperty("program",program.load());
        juce::Array<juce::var> arr; for(auto* p:params)arr.add(p->get()); obj->setProperty("values",arr);
        return juce::JSON::toString(juce::var(obj));
    }
    bool importJson(const juce::String& txt) {
        auto v=juce::JSON::parse(txt); auto* o=v.getDynamicObject();
        if(!o)return false;
        const auto format=o->getProperty("format").toString();
        const auto module=o->getProperty("module").toString();
        const bool legacy=format=="Glassynth-1", old=format=="DreamSynth-2", bowed3=format=="DreamBowed-3", bowed4=format=="DreamSynth-4", bowed5=format=="DreamSynth-5";
        if((legacy||old)?module!="4753594e":((!bowed3&&!bowed4&&!bowed5&&format!="DreamSynth-6")||module!="42575044"))return false;
        const auto values=o->getProperty("values"); auto* arr=values.getArray();
        const int count=legacy?8:old?(int)GS_COUNT:bowed3?(int)BP_MODE:bowed4?(int)BP_DL_ON:bowed5?(int)BP_FOCUS:(int)BP_COUNT;
        if(!arr||arr->size()!=count)return false;
        for(int i=0;i<count;i++)if(!(*arr)[i].isInt()||(int)(*arr)[i]<0||(int)(*arr)[i]>bp_max(i))return false;
        for(int i=0;i<count;i++)setParam(i,(int)(*arr)[i]);
        if(legacy)setParam(GS_RESONANCE,bp_presets[0][GS_RESONANCE]);
        if(legacy||old){for(int i=GS_COUNT;i<BP_COUNT;i++)setParam(i,(i==BP_CH_ON||i==BP_RV_ON)?0:bp_presets[0][i]);}
        if(bowed3)setParam(BP_MODE,BP_BOWED);
        if(count<BP_FOCUS){for(int i=BP_DL_ON;i<BP_FOCUS;i++)setParam(i,bp_presets[0][i]);setParam(BP_DL_ON,0);}
        if(legacy||old)setParam(BP_MODE,BP_HARMONIC);
        if(count<BP_COUNT)for(int i=BP_FOCUS;i<BP_COUNT;++i)setParam(i,bp_presets[0][i]);
        resetFreeze.store(true);
        auto hint=o->getProperty("program");
        int selected=hint.isInt()&&(int)hint>=0&&(int)hint<BP_PROGRAMS?(int)hint:0;
        for(int p=0;p<BP_PROGRAMS;p++) {
            bool equal=true;for(int i=0;i<BP_COUNT;i++)equal&=params[i]->get()==bp_presets[p][i];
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
    std::array<BowState,2> state{}; std::array<HarmonicState,2> harmonic{}; BowChorus chorus{}; BowDelay delay{}; BowReverb reverb{}; BowFreeze freeze{}; std::atomic<bool> resetFreeze{false}; std::array<juce::AudioParameterInt*,BP_COUNT> params{}; float rate=48000.f; int lastMode=-1; std::atomic<int> program{0};
};

namespace {
const auto black=juce::Colour(0xff15171a),lcd=juce::Colour(vintage::lcd),body=juce::Colour(vintage::graphite),
           blue=juce::Colour(vintage::amber),ice=juce::Colour(0xffd5aa64),muted=juce::Colour(0xffa5aa9d),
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
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff495361),inner.getX(),inner.getY(),juce::Colour(0xff141922),inner.getRight(),inner.getBottom(),false));
        g.fillEllipse(inner);g.setColour(juce::Colour(0xff526071));g.drawEllipse(inner,1.3f);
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
            s.setTextBoxStyle(juce::Slider::TextBoxRight,true,90,25);s.setRange(0,100,1);
            s.setColour(juce::Slider::trackColourId,ink);s.setColour(juce::Slider::backgroundColourId,lcdTrack);s.setColour(juce::Slider::thumbColourId,ink);
            s.onDragStart=[this,i]{beginRowGesture(i);};
            s.onDragEnd=[this,i]{finishGesture(rowGesture[i]);};
            s.onValueChange=[this,i]{const int param=rowIndex(i);if(param>=0)editParam(param,(int)rowSliders[i].getValue(),rowGesture[i]);};
            addChildComponent(s);
        }
        setupDial(master,"MASTER — LEVEL");setupDial(para,"PARA — select or edit");
        master.setRange(0,100,1);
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
        for(auto* b:{&paraPush,&prev,&next,&importButton,&exportButton})addAndMakeVisible(*b);
        paraPush.onClick=[this]{
            if(model.page==panel::Home){load(model.pending);return;}
            if(model.canEdit()){finishGesture(paraGesture);model.push();syncPara();refreshRows();repaint();}
        };
        prev.onClick=[this]{load(processor.getCurrentProgram()-1);};
        next.onClick=[this]{load(processor.getCurrentProgram()+1);};
        importButton.onClick=[this]{choose(false);};exportButton.onClick=[this]{choose(true);};
        status.setColour(juce::Label::textColourId,muted);status.setJustificationType(juce::Justification::centredLeft);
        status.setText("BOWED  /  BODY + FREEZE  /  native DSP prototype",juce::dontSendNotification);addAndMakeVisible(status);
        setSize(760,548);go(panel::Home);startTimerHz(30);
    }
    ~GlassEditor() override {
        stopTimer();endAllGestures();chooser.reset();setLookAndFeel(nullptr);
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(black);
        g.setColour(body);g.fillRoundedRectangle(8.f,8.f,744.f,532.f,18.f);
        g.setColour(edge);g.drawRoundedRectangle(8.f,8.f,744.f,532.f,18.f,1.f);
        write(g,"DREAM SYNTH OS",24,24,370,30,25.f,white,true);
        write(g,"ALPHA 0.5.0",510,24,221,30,13.f,muted,false,juce::Justification::centredRight);
        g.setColour(black);g.fillRoundedRectangle(139.f,65.f,482.f,300.f,10.f);
        g.setColour(lcd);g.fillRoundedRectangle(146.f,72.f,468.f,286.f,7.f);
        g.setColour(edge);g.drawRoundedRectangle(146.f,72.f,468.f,286.f,7.f,1.f);
        const auto active=processor.getCurrentProgram();
        const auto code=juce::String("P0")+juce::String(active+1)+(processor.factoryUnchanged()?"":" *");
        write(g,juce::String(panel::titles[model.page]),164,87,253,23,17.f,ink,true);
        write(g,code,486,87,110,23,15.f,ink,false,juce::Justification::centredRight);
        g.setColour(ink.withAlpha(.65f));g.drawHorizontalLine(119,163.f,597.f);g.drawHorizontalLine(319,163.f,597.f);
        if(model.page==panel::Home){
            write(g,processor.parameter(BP_MODE).get()==BP_HARMONIC?"HARMONIC SYNTH":"BOWED STRINGS",164,125,432,22,12.f,ink,true);
            write(g,juce::String(programNames[active]).toUpperCase(),164,146,432,40,28.f,ink,true);
            const char* blocks[]={"SYN","MOD","DLY","REV"};
            for(int i=0;i<4;i++){
                const int x=164+i*111;
                const bool enabled=i==0||(i==1&&processor.parameter(BP_CH_ON).get())||(i==2&&processor.parameter(BP_DL_ON).get())||(i==3&&processor.parameter(BP_RV_ON).get());
                g.setColour(enabled?ink:lcdTrack);
                g.fillRoundedRectangle((float)x,192.f,101.f,43.f,5.f);
                write(g,blocks[i],x,193,101,22,15.f,enabled?lcd:ink,true,juce::Justification::centred);
                write(g,enabled?"ON":"OFF",x,213,101,20,12.f,enabled?lcd:ink,false,juce::Justification::centred);
            }
            meter(g,"IN",heldInput,246);meter(g,"OUT",heldOutput,270);
            write(g,juce::String("SELECT: ")+programNames[model.pending],164,295,432,20,15.f,ink);
            write(g,"PARA: SELECT  /  PUSH: LOAD",164,327,432,21,12.f,ink);
        } else if(!model.canEdit()){
            write(g,"NOT INSTALLED IN ALPHA",164,166,432,42,24.f,ink,true);
            write(g,"Use your external pedal or DAW effect.",164,211,432,31,16.f,ink);
            write(g,"NO DSP IN THIS BLOCK",164,327,432,21,12.f,ink);
        } else {
            write(g,model.editing?"PARA: VALUE  /  PUSH: OK":"PARA: SELECT  /  PUSH: EDIT",164,327,432,21,12.f,ink);
        }
        write(g,"MASTER",24,235,104,23,14.f,muted,true,juce::Justification::centred);
        write(g,juce::String(processor.parameter(GS_LEVEL).get())+"%",24,258,104,24,20.f,white,true,juce::Justification::centred);
        write(g,"PARA",632,235,104,23,14.f,muted,true,juce::Justification::centred);
        for(int i=0;i<panel::pageCount;i++)
            write(g,panel::subtitles[i],20+i*72,415,72,19,12.f,i==model.page?ice:muted,false,juce::Justification::centred);
        write(g,"PRESET NAVIGATION",240,452,280,18,11.f,muted,true,juce::Justification::centred);
    }
    void resized() override {
        master.setBounds(19,123,114,114);para.setBounds(627,123,114,114);
        paraPush.setBounds(641,265,87,32);
        for(int i=0;i<panel::pageCount;i++)tabs[i].setBounds(21+i*72,381,68,34);
        for(int i=0;i<4;i++){rowButtons[i].setBounds(164,132+i*43,145,35);rowSliders[i].setBounds(320,132+i*43,275,35);}
        prev.setBounds(24,449,150,43);next.setBounds(586,449,150,43);
        importButton.setBounds(202,474,167,34);exportButton.setBounds(391,474,167,34);
        status.setBounds(24,513,712,19);
    }
private:
    void write(juce::Graphics& g,const juce::String& text,int x,int y,int w,int h,float size,juce::Colour colour,bool bold=false,juce::Justification j=juce::Justification::centredLeft){
        g.setColour(colour);
        if((colour==ink||colour==lcd)&&lcdFace!=nullptr)
            g.setFont(juce::FontOptions(lcdFace).withHeight(size));
        else g.setFont(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain));
        g.drawFittedText(text,x,y,w,h,j,1);
    }
    void meter(juce::Graphics& g,const char* label,float peak,int y){
        write(g,label,164,y,34,15,12.f,ink,true);
        const int n=vintage::segments(peak);
        for(int i=0;i<16;++i){
            g.setColour(i<n?(i==15?juce::Colour(0xff995724):ink):lcdTrack);
            g.fillRect(204+i*24,y+3,21,10);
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
        if(param.get()==v)return;
        const bool ongoing=gesture==i;
        if(!ongoing)param.beginChangeGesture();
        processor.setParam(i,v);
        if(!ongoing)param.endChangeGesture();
        repaint();
    }
    void beginGesture(int& slot,int param){finishGesture(slot);if(param>=0){slot=param;processor.parameter(param).beginChangeGesture();}}
    void finishGesture(int& slot){if(slot>=0){processor.parameter(slot).endChangeGesture();slot=-1;}}
    void beginRowGesture(int i){selectRow(i);beginGesture(rowGesture[i],rowIndex(i));}
    void endAllGestures(){finishGesture(masterGesture);finishGesture(paraGesture);for(auto& i:rowGesture)finishGesture(i);}
    void selectRow(int i){finishGesture(paraGesture);model.select(i);syncPara();refreshRows();repaint();}
    void load(int i){endAllGestures();processor.setCurrentProgram(panel::wrapPreset(i));go(panel::Home);}
    void go(panel::Page page){
        endAllGestures();model.go(page,processor.getCurrentProgram());
        for(int i=0;i<panel::pageCount;i++)tabs[i].setToggleState(i==page,juce::dontSendNotification);
        syncPara();refreshRows();repaint();
    }
    void syncPara(){
        const bool home=model.page==panel::Home,editable=model.canEdit();
        para.setEnabled(home||editable);paraPush.setEnabled(home||editable);
        if(home){para.setRange(0,BP_PROGRAMS-1,1);para.setValue(model.pending,juce::dontSendNotification);paraPush.setButtonText("LOAD");}
        else if(editable){
            if(model.editing){para.setRange(0,bp_max(model.parameter()),1);para.setValue(processor.parameter(model.parameter()).get(),juce::dontSendNotification);}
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
                if(param==BP_MODE)rowSliders[i].textFromValueFunction=[](double v){return juce::String(v>=.5?"SYN":"BOW");};
                else if(param==BP_CH_ON||param==BP_RV_ON||param==BP_DL_ON||param==BP_LEGATO||param==BP_VINTAGE||param==BP_FREEZE_ON)rowSliders[i].textFromValueFunction=[](double v){return juce::String(v>=.5?"ON":"OFF");};
                else if(param==BP_BODY)rowSliders[i].textFromValueFunction=[](double v){const char* names[]={"OFF","STRINGS","GLASS","REED","VELVET"};return juce::String(names[juce::jlimit(0,4,(int)v)]);};
                else if(param==GS_ATTACK)rowSliders[i].textFromValueFunction=[](double v){return juce::String((int)(sx_attack_ms((float)v*.01f)+.5f))+" ms";};
                else if(param==GS_RELEASE)rowSliders[i].textFromValueFunction=[](double v){return juce::String((int)(sx_release_ms((float)v*.01f)+.5f))+" ms";};
                else if(param==BP_DL_TIME)rowSliders[i].textFromValueFunction=[](double v){return juce::String((int)(bfx_delay_ms((float)v*.01f)+.5f))+" ms";};
                else rowSliders[i].textFromValueFunction=nullptr;
                // Text entry is deliberately read-only: the time readout is a
                // physical display of the normalized 0..100 dial position.
                rowSliders[i].setTextBoxIsEditable(false);
                rowSliders[i].setValue(processor.parameter(param).get(),juce::dontSendNotification);
            }
        }
    }
    void timerCallback() override {
        heldInput=vintage::decay(heldInput,processor.takeInputPeak());
        heldOutput=vintage::decay(heldOutput,processor.takeOutputPeak());
        if(!master.isMouseButtonDown())master.setValue(processor.parameter(GS_LEVEL).get(),juce::dontSendNotification);
        if(model.editing&&model.canEdit()&&!para.isMouseButtonDown())para.setValue(processor.parameter(model.parameter()).get(),juce::dontSendNotification);
        refreshRows();repaint();
    }
    void choose(bool save){
        chooser=std::make_unique<juce::FileChooser>(save?"Export preset":"Import preset",juce::File{},"*.json");
        auto safe=juce::Component::SafePointer<GlassEditor>(this);
        chooser->launchAsync(juce::FileBrowserComponent::canSelectFiles|(save?juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::warnAboutOverwriting:juce::FileBrowserComponent::openMode),[safe,save](const juce::FileChooser& f){
            if(!safe)return;auto file=f.getResult();if(file==juce::File{})return;
            const bool ok=save?file.withFileExtension("json").replaceWithText(safe->processor.exportJson()):(file.getSize()<4096&&safe->processor.importJson(file.loadFileAsString()));
            if(ok&&!save)safe->go(panel::Home);
            safe->status.setText(ok?(save?"Preset exported":"Preset loaded"):"Preset / file error",juce::dontSendNotification);
        });
    }
    GlassProcessor& processor;HardwareLook skin;panel::Model model;
    juce::Typeface::Ptr lcdFace=juce::Typeface::createSystemTypefaceFor(BinaryData::dream_lcd_ttf,BinaryData::dream_lcd_ttfSize);
    std::array<juce::TextButton,panel::pageCount> tabs;
    std::array<juce::TextButton,4> rowButtons;
    std::array<juce::Slider,4> rowSliders;
    juce::Slider master,para;
    juce::TextButton paraPush{"LOAD"},prev{"< PREV"},next{"NEXT >"},importButton{"Import JSON"},exportButton{"Export JSON"};
    juce::Label status;std::unique_ptr<juce::FileChooser> chooser;
    int masterGesture=-1,paraGesture=-1;std::array<int,4> rowGesture{{-1,-1,-1,-1}};
};
juce::AudioProcessorEditor* GlassProcessor::createEditor(){return new GlassEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new GlassProcessor();}
