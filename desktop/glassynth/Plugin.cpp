// SPDX-License-Identifier: GPL-3.0-only
#include <juce_audio_utils/juce_audio_utils.h>
#include "../../modules/pedal-effects/glassynth-core.h"
#include <array>
#include <cmath>

#include "presets.generated.h"
#include <atomic>
#include "PanelModel.h"

class GlassProcessor : public juce::AudioProcessor {
public:
    GlassProcessor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)) {
        for(int i=0;i<GS_COUNT;i++) { auto* v=new juce::AudioParameterInt(juce::ParameterID(ds_ids[i],1),ds_names[i],0,100,ds_presets[0][i]); addParameter(v); params[i]=v; }
    }
    const juce::String getName() const override { return "Dream Synth"; }
    void prepareToPlay(double sr,int) override { rate=(float)(sr>1000.0?sr:48000.0); state={}; }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        auto in=l.getMainInputChannelSet(),out=l.getMainOutputChannelSet();
        return in==out && (in==juce::AudioChannelSet::mono()||in==juce::AudioChannelSet::stereo());
    }
    void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&) override {
        juce::ScopedNoDenormals noDenormals;
        uint8_t values[GS_COUNT]; for(int i=0;i<GS_COUNT;i++) values[i]=(uint8_t)params[i]->get();
        for(int c=0;c<b.getNumChannels() && c<2;c++) { auto* p=b.getWritePointer(c); for(int n=0;n<b.getNumSamples();n++) p[n]=gs_sample(&state[(size_t)c],std::isfinite(p[n])?p[n]:0.f,values,rate); }
    }
    bool acceptsMidi() const override {return false;}
    bool producesMidi() const override {return false;}
    bool isMidiEffect() const override {return false;}
    double getTailLengthSeconds() const override {return .15;}
    int getNumPrograms() override {return 3;}
    int getCurrentProgram() override {return program.load();}
    void setCurrentProgram(int p) override {if(p<0||p>=3)return; program.store(p); for(int i=0;i<GS_COUNT;i++) setParam(i,ds_presets[p][i]);}
    const juce::String getProgramName(int p) override {return p>=0&&p<3?ds_preset_names[p]:"";}
    void changeProgramName(int,const juce::String&) override {}
    bool factoryUnchanged() const {
        const int p=program.load();
        for(int i=0;i<GS_COUNT;i++)if(params[i]->get()!=ds_presets[p][i])return false;
        return true;
    }
    juce::AudioParameterInt& parameter(int i) {return *params[(size_t)i];}
    void setParam(int i,int v) {params[i]->setValueNotifyingHost(params[i]->convertTo0to1((float)v));}
    juce::String exportJson() const {
        auto* obj=new juce::DynamicObject(); obj->setProperty("format","DreamSynth-2"); obj->setProperty("module","4753594e"); obj->setProperty("program",program.load());
        juce::Array<juce::var> arr; for(auto* p:params)arr.add(p->get()); obj->setProperty("values",arr);
        return juce::JSON::toString(juce::var(obj));
    }
    bool importJson(const juce::String& txt) {
        auto v=juce::JSON::parse(txt); auto* o=v.getDynamicObject();
        if(!o||o->getProperty("module").toString()!="4753594e")return false;
        auto format=o->getProperty("format").toString();
        bool legacy=format=="Glassynth-1";
        if(!legacy&&format!="DreamSynth-2")return false;
        const auto values=o->getProperty("values"); auto* arr=values.getArray(); if(!arr||arr->size()!=(legacy?8:GS_COUNT))return false;
        for(auto& a:*arr)if(!a.isInt()||(int)a<0||(int)a>100)return false;
        for(int i=0;i<arr->size();i++)setParam(i,(int)(*arr)[i]);
        if(legacy)setParam(GS_RESONANCE,ds_presets[0][GS_RESONANCE]);
        auto hint=o->getProperty("program");
        int selected=hint.isInt()&&(int)hint>=0&&(int)hint<3?(int)hint:0;
        for(int p=0;p<3;p++) {
            bool equal=true;for(int i=0;i<GS_COUNT;i++)equal&=params[i]->get()==ds_presets[p][i];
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
    std::array<GlassState,2> state{}; std::array<juce::AudioParameterInt*,GS_COUNT> params{}; float rate=48000.f; std::atomic<int> program{0};
};

namespace {
const auto black=juce::Colour(0xff080d15), lcd=juce::Colour(0xff050b13), body=juce::Colour(0xff1a212b),
           blue=juce::Colour(0xff57a9ff), ice=juce::Colour(0xffa6d7ff), muted=juce::Colour(0xffa1b3c9),
           edge=juce::Colour(0xff293a50), white=juce::Colour(0xfff0f6ff);
class HardwareLook final : public juce::LookAndFeel_V4 {
public:
    HardwareLook(){
        setColour(juce::Slider::rotarySliderOutlineColourId,edge);
        setColour(juce::Slider::rotarySliderFillColourId,blue);
        setColour(juce::Slider::thumbColourId,ice);
        setColour(juce::Slider::trackColourId,blue);
        setColour(juce::Slider::backgroundColourId,edge);
        setColour(juce::Slider::textBoxTextColourId,white);
        setColour(juce::Slider::textBoxBackgroundColourId,lcd);
        setColour(juce::Slider::textBoxOutlineColourId,edge);
        setColour(juce::TextButton::buttonColourId,juce::Colour(0xff222e3d));
        setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff1766b5));
        setColour(juce::TextButton::textColourOffId,white);
        setColour(juce::TextButton::textColourOnId,white);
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
            s.setTextBoxStyle(juce::Slider::TextBoxRight,false,48,25);s.setRange(0,100,1);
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
        status.setText("Preset JSON compatible with BlackBox",juce::dontSendNotification);addAndMakeVisible(status);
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
        write(g,"VST3  /  ALPHA 0.3",510,24,221,30,13.f,muted,false,juce::Justification::centredRight);
        g.setColour(black);g.fillRoundedRectangle(139.f,65.f,482.f,300.f,10.f);
        g.setColour(lcd);g.fillRoundedRectangle(146.f,72.f,468.f,286.f,7.f);
        g.setColour(edge);g.drawRoundedRectangle(146.f,72.f,468.f,286.f,7.f,1.f);
        const auto active=processor.getCurrentProgram();
        const auto code=juce::String("P0")+juce::String(active+1)+(processor.factoryUnchanged()?"":" *");
        write(g,juce::String(panel::titles[model.page]),164,87,253,23,17.f,ice,true);
        write(g,code,486,87,110,23,15.f,muted,false,juce::Justification::centredRight);
        g.setColour(edge);g.drawHorizontalLine(119,163.f,597.f);g.drawHorizontalLine(319,163.f,597.f);
        if(model.page==panel::Home){
            write(g,processor.factoryUnchanged()?"FACTORY PRESET":"EDITED PRESET",164,134,432,22,12.f,muted,true);
            write(g,juce::String(ds_preset_names[active]).toUpperCase(),164,157,432,40,28.f,white,true);
            const char* blocks[]={"SYN","MOD","DLY","REV"};
            for(int i=0;i<4;i++){
                const int x=164+i*111;
                g.setColour(i==0?juce::Colour(0xff1766b5):juce::Colour(0xff162231));
                g.fillRoundedRectangle((float)x,215.f,101.f,57.f,5.f);
                write(g,blocks[i],x,220,101,22,15.f,i==0?white:muted,true,juce::Justification::centred);
                write(g,i==0?"ON":"N/A",x,241,101,23,12.f,i==0?white:muted,false,juce::Justification::centred);
            }
            write(g,juce::String("SELECT: ")+ds_preset_names[model.pending],164,280,432,26,15.f,ice);
            write(g,"PARA: SELECT  /  PUSH: LOAD",164,327,432,21,12.f,ice);
        } else if(!model.canEdit()){
            write(g,"NOT INSTALLED IN ALPHA",164,166,432,42,24.f,white,true);
            write(g,"Use your external pedal or DAW effect.",164,211,432,31,16.f,muted);
            write(g,"NO DSP IN THIS BLOCK",164,327,432,21,12.f,ice);
        } else {
            write(g,model.editing?"PARA: VALUE  /  PUSH: OK":"PARA: SELECT  /  PUSH: EDIT",164,327,432,21,12.f,ice);
        }
        write(g,"MASTER",24,235,104,23,14.f,muted,true,juce::Justification::centred);
        write(g,juce::String(processor.parameter(GS_LEVEL).get())+"%",24,258,104,24,20.f,white,true,juce::Justification::centred);
        write(g,"PARA",632,235,104,23,14.f,muted,true,juce::Justification::centred);
        for(int i=0;i<panel::pageCount;i++)
            write(g,panel::subtitles[i],20+i*103,415,102,19,12.f,i==model.page?ice:muted,false,juce::Justification::centred);
        write(g,"PRESET NAVIGATION",240,452,280,18,11.f,muted,true,juce::Justification::centred);
    }
    void resized() override {
        master.setBounds(19,123,114,114);para.setBounds(627,123,114,114);
        paraPush.setBounds(641,265,87,32);
        for(int i=0;i<panel::pageCount;i++)tabs[i].setBounds(23+i*103,381,95,34);
        for(int i=0;i<4;i++){rowButtons[i].setBounds(164,132+i*43,145,35);rowSliders[i].setBounds(320,132+i*43,275,35);}
        prev.setBounds(24,449,150,43);next.setBounds(586,449,150,43);
        importButton.setBounds(202,474,167,34);exportButton.setBounds(391,474,167,34);
        status.setBounds(24,513,712,19);
    }
private:
    void write(juce::Graphics& g,const juce::String& text,int x,int y,int w,int h,float size,juce::Colour colour,bool bold=false,juce::Justification j=juce::Justification::centredLeft){
        g.setColour(colour);g.setFont(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain));g.drawFittedText(text,x,y,w,h,j,1);
    }
    int rowIndex(int row) const {return row>=0&&row<panel::counts[model.page]?panel::rows[model.page][row]:-1;}
    void setupDial(juce::Slider& s,const char* name){
        s.setName(name);s.setTooltip(name);s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
        s.setRotaryParameters(juce::MathConstants<float>::pi*1.25f,juce::MathConstants<float>::pi*2.75f,true);
        addAndMakeVisible(s);
    }
    void editParam(int i,int v,int gesture){
        if(i<0||i>=GS_COUNT)return;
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
        if(home){para.setRange(0,2,1);para.setValue(model.pending,juce::dontSendNotification);paraPush.setButtonText("LOAD");}
        else if(editable){
            if(model.editing){para.setRange(0,100,1);para.setValue(processor.parameter(model.parameter()).get(),juce::dontSendNotification);}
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
            rowButtons[i].setToggleState(model.cursor==i,juce::dontSendNotification);
            if(!rowSliders[i].isMouseButtonDown())
                rowSliders[i].setValue(processor.parameter(param).get(),juce::dontSendNotification);
        }
    }
    void timerCallback() override {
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
    std::array<juce::TextButton,7> tabs;
    std::array<juce::TextButton,4> rowButtons;
    std::array<juce::Slider,4> rowSliders;
    juce::Slider master,para;
    juce::TextButton paraPush{"LOAD"},prev{"< PREV"},next{"NEXT >"},importButton{"Import JSON"},exportButton{"Export JSON"};
    juce::Label status;std::unique_ptr<juce::FileChooser> chooser;
    int masterGesture=-1,paraGesture=-1;std::array<int,4> rowGesture{{-1,-1,-1,-1}};
};
juce::AudioProcessorEditor* GlassProcessor::createEditor(){return new GlassEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new GlassProcessor();}
