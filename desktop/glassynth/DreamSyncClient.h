// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <optional>

// File mailbox shared with the user-started, loopback-only Dream editor.
// Small bounded messages are read/written on the editor thread, never processBlock.
class DreamSyncClient {
public:
    bool busy() const { return id.isNotEmpty(); }
    static juce::var object() { return juce::var(new juce::DynamicObject()); }
    static void put(juce::var& v,const char* key,const juce::var& value){v.getDynamicObject()->setProperty(key,value);}
    static juce::var resultError(const juce::String& message){auto v=object();put(v,"ok",false);put(v,"error",message);return v;}
    juce::String start(juce::var message) {
        if(busy())return "Another transfer is pending";
        auto root=juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile(".dream-synth-os").getChildFile("bridge-v1");
        auto requests=root.getChildFile("requests"), replies=root.getChildFile("replies");
        // Only the launcher creates the mailbox; do not silently create an offline queue.
        if(!requests.isDirectory()||!replies.isDirectory())return "Start Dream USB editor and enable plugin sync";
        auto next=juce::Uuid().toString().toLowerCase();
        put(message,"id",next);
        auto json=juce::JSON::toString(message);
        if(json.getNumBytesAsUTF8()>16384)return "Preset request too large";
        auto target=requests.getChildFile(next+".json");
        juce::TemporaryFile temp(target);
        if(!temp.getFile().replaceWithText(json)||!temp.overwriteTargetFileWithTemporary())return "Could not queue sync request";
        id=next;request=target;reply=replies.getChildFile(id+".json");
        deadline=juce::Time::getMillisecondCounterHiRes()+60000.0;
        return {};
    }
    std::optional<juce::var> poll() {
        if(!busy())return std::nullopt;
        if(reply.existsAsFile()){
            auto value=reply.getSize()<=16384?juce::JSON::parse(reply.loadFileAsString()):juce::var{};
            if(!value.isObject()||value.getProperty("id",{}).toString()!=id||!value.getProperty("ok",{}).isBool())
                value=resultError("Invalid reply. Refresh device before retry.");
            reply.deleteFile();id.clear();return value;
        }
        if(juce::Time::getMillisecondCounterHiRes()>=deadline){
            request.deleteFile();
            id.clear();
            return resultError("No reply. Transfer outcome unknown. Refresh device before retry.");
        }
        return std::nullopt;
    }
    ~DreamSyncClient(){if(busy())request.deleteFile();}
private:
    juce::String id;juce::File request,reply;double deadline=0;
};
