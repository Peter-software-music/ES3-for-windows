#include "Settings.h"

#include <juce_events/juce_events.h>

#include "ES3Assets.h"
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

Settings::Settings() { read(); apply(); }

void Settings::read()
{
    const auto xml = juce::parseXMLIfTagMatches (file(), "ES3Preferencias");
    if (xml == nullptr) return;
    Values v;
    v.language = choice (*xml, "language", v.language, 2);
    v.skin = choice (*xml, "skin", v.skin, 1);
    v.topBar = choice (*xml, "topBar", v.topBar, 1);
    v.tips = xml->getBoolAttribute ("tips", v.tips);
    v.animations = xml->getBoolAttribute ("animations", v.animations);
    v.wheel = xml->getBoolAttribute ("wheel", v.wheel);
    v.knobSpeed = choice (*xml, "knobSpeed", v.knobSpeed, 2);
    v.quality = choice (*xml, "quality", v.quality, 2);
    v.hqOffline = xml->getBoolAttribute ("hqOffline", v.hqOffline);
    v.basicWaves = xml->getBoolAttribute ("basicWaves", v.basicWaves);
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
    if (juce::JUCEApplicationBase::isStandaloneApp())       // a janela de audio e MIDI do programa independente vem do JUCE, em ingles
        juce::LocalisedStrings::setCurrentMappings (es3::english() ? nullptr
            : new juce::LocalisedStrings (juce::String::fromUTF8 (ES3Assets::portugues_txt, ES3Assets::portugues_txtSize), false));
    counter.fetch_add (1, std::memory_order_release);
}

Settings::Values Settings::get() const { const juce::ScopedLock l (lock); return values; }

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
    xml.setAttribute ("basicWaves", v.basicWaves);
    xml.setAttribute ("updates", v.updates);
    xml.setAttribute ("scale", v.scale);
    if (const auto f = file(); f.getParentDirectory().createDirectory().wasOk()) xml.writeTo (f);
}
