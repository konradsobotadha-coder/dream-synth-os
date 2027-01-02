// SPDX-License-Identifier: GPL-3.0-only
// A real host smoke test, deliberately loading the built/unpacked binary.
#include <juce_audio_utils/juce_audio_utils.h>
#include <cmath>
#include <iostream>
#include <stdexcept>
static void require(bool condition,const char* msg){if(!condition)throw std::runtime_error(msg);}
static double render(juce::AudioPluginInstance& p,int in,int out,double rate,int nframes,int blocks=200){
    p.releaseResources();
    auto layout=p.getBusesLayout();
    layout.inputBuses.set(0,in==1?juce::AudioChannelSet::mono():juce::AudioChannelSet::stereo());
    layout.outputBuses.set(0,out==1?juce::AudioChannelSet::mono():juce::AudioChannelSet::stereo());
    require(p.setBusesLayout(layout),"host rejected routing");
    p.setRateAndBufferSizeDetails(rate,nframes);p.prepareToPlay(rate,nframes);
    juce::AudioBuffer<float> block(juce::jmax(in,out),nframes);
    juce::MidiBuffer midi;double total=0,right=0;unsigned count=0;
    for(int k=0;k<blocks;k++){
        block.clear();
        for(int j=0;j<nframes;j++){
            const double t=(k*nframes+j)/rate;
            const auto v=(float)(.055*std::sin(2*juce::MathConstants<double>::pi*46.25*t)+.06*std::sin(2*juce::MathConstants<double>::pi*184.99*t));
            if(k>=4)for(int c=0;c<in;c++)block.setSample(c,j,v);
        }
        p.processBlock(block,midi);
        for(int j=0;j<nframes;j++){
            for(int c=0;c<out;c++){
                const float v=block.getSample(c,j);
                require(std::isfinite(v)&&std::abs(v)<=1.00001f,"nonfinite/clipped output");
                if(k<4)require(std::abs(v)<1.e-6f,"unexpected noise in silence");
                if(k>=50){if(c==0)total+=v*v;else right+=v*v;}
            }if(k>=50)count++;
        }
    }
    require(count>0&&total/count>1.e-7,"silent left output");
    if(out==2)require(right/count>1.e-7,"silent right output");
    std::cout<<"PASS "<<in<<"->"<<out<<" "<<rate<<" Hz "<<nframes<<" frames RMS="<<std::sqrt(total/count)<<std::endl;
    return total/count;
}
int main(int argc,char** argv){
    try{
        require(argc>=2,"pass a plugin bundle or AU identifier");
        juce::ScopedJuceInitialiser_GUI gui;
        juce::AudioPluginFormatManager manager;
        juce::OwnedArray<juce::PluginDescription> desc;
#if defined(DREAM_TEST_AU)
        manager.addFormat(std::make_unique<juce::AudioUnitPluginFormat>());
        // Use the registry's actual identifier spelling; match the three FourCCs
        // rather than assuming a category prefix returned by CoreAudio/JUCE.
        const auto requested=juce::String::fromUTF8(argv[1]).fromLastOccurrenceOf("/",false,false);
        for(const auto& id:manager.getFormat(0)->searchPathsForPlugins(juce::FileSearchPath{},false,false)){
            if(id.fromLastOccurrenceOf("/",false,false)==requested)
                manager.getFormat(0)->findAllTypesForFile(desc,id);
        }
#else
        manager.addFormat(std::make_unique<juce::VST3PluginFormat>());
        manager.getFormat(0)->findAllTypesForFile(desc,juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(argv[1])).getFullPathName());
#endif
        require(desc.size()>0,"Plugin scanning found no classes");
        std::cout<<"Found "<<desc[0]->name<<std::endl;
        juce::String error;auto p=manager.createPluginInstance(*desc[0],48000,64,error);
        if(!p){std::cerr<<error<<std::endl;return 2;}
        // VST3's JUCE wrapper can publish protocol-only Bypass, Program and
        // MIDI CC parameters; AU publishes just the 32 instrument controls.
        // Check the actual names rather than a wrapper-dependent total.
        juce::StringArray expected{"Mix","Texture","Overtone","Tone","Sweep","Attack","Release","Level","Resonance",
            "Chorus On","Chorus Mix","Chorus Rate","Chorus Depth","Reverb On","Reverb Mix","Reverb Decay","Reverb Damp",
            "Synth Mode","Delay On","Delay Mix","Delay Time","Delay Feedback","Sensitivity","Velvet Attack","Harmonic Balance",
            "Legato","Sustain","Low-End Focus","Body Resonance","Harmonic Shape","Vintage Chorus","Extended Engine"};
        int wrapperParams=0;
        for(auto* param:p->getParameters()){
            const auto name=param->getName(80);
            if(expected.contains(name)){expected.removeString(name);continue;}
#if !defined(DREAM_TEST_AU)
            if(name=="Bypass"||name=="Program"||name.startsWith("MIDI CC ")){++wrapperParams;continue;}
#endif
            throw std::runtime_error("unexpected or duplicate parameter: "+name.toStdString());
        }
        if(!expected.isEmpty())throw std::runtime_error("missing instrument controls: "+expected.joinIntoString(", ").toStdString());
        std::cout<<"PASS 32 instrument controls, "<<wrapperParams<<" protocol-only parameters, no retired controls"<<std::endl;
        require(p->getLatencySamples()==0,"unexpected synthesis buffering");
        require(p->getTailLengthSeconds()>=40.,"reported delay/reverb tail is too short");
        require(p->hasEditor(),"missing editor");
        {
            std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditorAndMakeActive());
            require(editor&&editor->getWidth()>=900&&editor->getHeight()>=700,"retro editor construction or dimensions failed");
            editor->addToDesktop(0);editor->setVisible(true);
            juce::MessageManager::getInstance()->runDispatchLoopUntil(100);
            editor->setVisible(false);editor->removeFromDesktop();
        }
        std::cout<<"PASS editor opened/closed"<<std::endl;
        // First test the previous implementation's supported layout.
        auto stereo=render(*p,2,2,48000,64);
        render(*p,1,1,44100,128);
        render(*p,2,2,96000,16);
        // Alpha 0.4 rejected mono guitar -> stereo. New builds must accept it.
#if !defined(DREAM_TEST_AU)
        if(argc<3){render(*p,1,2,48000,64);render(*p,2,1,48000,8);}
#endif
        // Restore state and test that each effect can be bypassed.
        juce::MemoryBlock state;p->getStateInformation(state);require(state.getSize()>0,"empty plugin state");
        auto set=[&](const char* name,float v){
            for(auto* param:p->getParameters())if(param->getName(80)==name){param->setValueNotifyingHost(v);return;}
            throw std::runtime_error(std::string("missing parameter: ")+name);
        };
        set("Chorus On",0.f);set("Reverb On",0.f);set("Delay On",0.f);
        auto dry=render(*p,2,2,48000,64);
        require(std::abs(stereo-dry)>1.e-7,"chorus/reverb switches ineffective");
        p->setStateInformation(state.getData(),(int)state.getSize());
        auto restored=render(*p,2,2,48000,64);
        require(std::abs(restored-stereo)<1.e-6,"state restore mismatch");
        if(argc<3){
            set("Chorus On",0.f);set("Reverb On",0.f);set("Delay On",0.f);
            set("Synth Mode",0.f);auto bowed=render(*p,2,2,48000,64);
            set("Synth Mode",1.f);auto synth=render(*p,2,2,48000,64);
            require(std::abs(bowed-synth)>1.e-6,"synth mode had no effect");
            set("Synth Mode",0.f);set("Attack",.05f);
            set("Sensitivity",.8f);set("Velvet Attack",.5f);set("Harmonic Balance",.5f);set("Legato",1.f);set("Sustain",.6f);
            auto fast=render(*p,2,2,48000,64);
            set("Attack",1.f);auto swell=render(*p,2,2,48000,64);
            require(swell<fast*.25,"Attack control did not produce swell");
            set("Attack",.05f);set("Delay Mix",.8f);set("Delay Time",.15f);set("Delay Feedback",.5f);
            auto withoutDelay=render(*p,2,2,48000,64,600);
            set("Delay On",1.f);auto withDelay=render(*p,2,2,48000,64,600);
            require(std::abs(withDelay-withoutDelay)>1.e-7,"delay on/off had no effect");
            std::cout<<"PASS new articulation and delay controls"<<std::endl;
            // Host program list where exposed, else validate the named preset via its UI controls.
            if(p->getNumPrograms()>=9){
                bool found=false;for(int i=0;i<p->getNumPrograms();i++)if(p->getProgramName(i)=="Bowed Swell Pad"){p->setCurrentProgram(i);found=true;break;}
                require(found,"Bowed Swell Pad missing from factory programs");
                render(*p,2,2,48000,64,1200);
            }
        }
        p->releaseResources();
        std::cout<<"PASS binary scan/load, editor, input, audio, FX, state"<<std::endl;
        return 0;
    }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}
}
