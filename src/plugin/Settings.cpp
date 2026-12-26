#include "Settings.h"

#include "params/Language.h"

namespace
{
juce::File& custom() { static juce::File f; return f; }

es3::Language systemLanguage()
{
    return juce::SystemStats::getDisplayLanguage().startsWithIgnoreCase ("pt") ? es3::Language::Portuguese : es3::Language::English;
}

template <typename E> E choice (const juce::XmlElement& xml, const char* name, E fallback, int last)
{
    const int v = xml.getIntAttribute (name, (int) fallback);
    return v >= 0 && v <= last ? (E) v : fallback;
}
}

juce::File Settings::file()
{
    if (custom() != juce::File()) return custom();
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("ES3").getChildFile ("Preferencias.xml");
}

void Settings::setFile (const juce::File& f) { custom() = f; }

// O instalador grava "ES3-instalado.txt" ao lado do programa a cada instalacao. Na versao portatil o arquivo nao existe, e so a versao conta.
juce::String Settings::installation()
{
    const juce::String version = juce::String (" ") + JucePlugin_VersionString;
    const auto program = juce::File::getSpecialLocation (juce::File::currentApplicationFile);
    for (auto folder = program.isDirectory() ? program : program.getParentDirectory(), last = juce::File(); folder != last; last = folder, folder = folder.getParentDirectory())
        if (const auto stamp = folder.getChildFile ("ES3-instalado.txt"); stamp.existsAsFile()) return stamp.loadFileAsString().trim() + version;
    // o plugin fica longe da pasta do programa, onde o instalador grava o carimbo
    const auto stamp = juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory).getChildFile ("ES3").getChildFile ("ES3-instalado.txt");
    return (stamp.existsAsFile() ? stamp.loadFileAsString().trim() : juce::String ("portatil")) + version;
}

Settings::Settings() { read(); apply(); }

void Settings::read()
{
    const auto xml = juce::parseXMLIfTagMatches (file(), "ES3Preferencias");
    if (xml == nullptr) return;
    Values v;
    v.language = choice (*xml, "language", v.language, 2);
    v.skin = choice (*xml, "skin", v.skin, 2);
    v.topBar = choice (*xml, "topBar", v.topBar, 1);
    v.tips = xml->getBoolAttribute ("tips", v.tips);
    v.animations = xml->getBoolAttribute ("animations", v.animations);
    v.wheel = xml->getBoolAttribute ("wheel", v.wheel);
    v.knobSpeed = choice (*xml, "knobSpeed", v.knobSpeed, 2);
    v.quality = choice (*xml, "quality", v.quality, 2);
    v.hqOffline = xml->getBoolAttribute ("hqOffline", v.hqOffline);
    // ate a 1.5.3, "basicWaves"; na 1.5.4 havia mais opcoes, e so a do ES3 (1) continua sendo outra coisa
    v.waves = xml->getIntAttribute ("waves", xml->getBoolAttribute ("basicWaves", true) ? 0 : 1) == (int) Waves::Es3 ? Waves::Es3 : Waves::Es2;
    for (size_t i = 0; i < kDefaults.size(); ++i)
        if (const auto name = "default_" + juce::String (es3::spec (kDefaults[i]).id); xml->hasAttribute (name))
            v.defaults[i] = es3::constrain (es3::spec (kDefaults[i]), (float) xml->getDoubleAttribute (name));
    v.followSynth = xml->getBoolAttribute ("followSynth", v.followSynth);
    for (const auto& key : juce::StringArray::fromTokens (xml->getStringAttribute ("faces"), false))
        if (const auto s = es3::synthFromKey (key.toStdString()); es3::isFamily (s)) v.faces[(size_t) s] = true;
    v.welcomed = xml->getStringAttribute ("welcomed");
    v.updates = xml->getBoolAttribute ("updates", v.updates);
    const auto scale = xml->getDoubleAttribute ("scale", 0.0);
    v.scale = scale >= 0.5 && scale <= 4.0 ? (float) scale : 0.0f;
    values = v;
}

void Settings::apply()
{
    offline.store (values.hqOffline, std::memory_order_relaxed);
    es3::languageSetting() = values.language == LanguageChoice::Automatic ? systemLanguage()
                           : (values.language == LanguageChoice::English ? es3::Language::English : es3::Language::Portuguese);
    counter.fetch_add (1, std::memory_order_release);
}

Settings::Values Settings::get() const { const juce::ScopedLock l (lock); return values; }

std::vector<es3::Synth> Settings::unlock (const std::array<bool, es3::kNumSynths>& synths)
{
    std::vector<es3::Synth> fresh;
    auto v = get();
    for (int i = 0; i < es3::kNumSynths; ++i)
        if (const auto s = (es3::Synth) i; synths[(size_t) i] && ! v.unlocked (s)) { v.faces[(size_t) i] = true; fresh.push_back (s); }
    if (! fresh.empty()) set (v);
    return fresh;
}

void Settings::set (const Values& v)
{
    const juce::ScopedLock l (lock);
    if (v == values) return;
    values = v;
    apply();

    juce::XmlElement xml ("ES3Preferencias");
    xml.setAttribute ("language", (int) v.language);
    xml.setAttribute ("skin", (int) v.skin);
    xml.setAttribute ("topBar", (int) v.topBar);
    xml.setAttribute ("tips", v.tips);
    xml.setAttribute ("animations", v.animations);
    xml.setAttribute ("wheel", v.wheel);
    xml.setAttribute ("knobSpeed", v.knobSpeed);
    xml.setAttribute ("quality", (int) v.quality);
    xml.setAttribute ("hqOffline", v.hqOffline);
    xml.setAttribute ("waves", (int) v.waves);
    for (size_t i = 0; i < kDefaults.size(); ++i) if (v.defaults[i]) xml.setAttribute (juce::Identifier ("default_" + juce::String (es3::spec (kDefaults[i]).id)), *v.defaults[i]);
    xml.setAttribute ("followSynth", v.followSynth);
    juce::StringArray faces;
    for (int s = 0; s < es3::kNumSynths; ++s) if (v.faces[(size_t) s]) faces.add (es3::synthInfo ((es3::Synth) s).key);
    xml.setAttribute ("faces", faces.joinIntoString (" "));
    xml.setAttribute ("welcomed", v.welcomed);
    xml.setAttribute ("updates", v.updates);
    xml.setAttribute ("scale", v.scale);
    if (const auto f = file(); f.getParentDirectory().createDirectory().wasOk()) xml.writeTo (f);
}
