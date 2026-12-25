#include "Machine.h"

#include "Text.h"

namespace
{
using juce::String;

String registry (const char* place, const char* name)
{
   #if JUCE_WINDOWS
    return juce::WindowsRegistry::getValue (String ("HKEY_LOCAL_MACHINE\\") + place + "\\" + name).trim();
   #else
    juce::ignoreUnused (place, name);
    return {};
   #endif
}

constexpr const char* kBios = "HARDWARE\\DESCRIPTION\\System\\BIOS";
constexpr const char* kWindows = "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";

// Muitas placas-mae saem de fabrica com o texto de exemplo no lugar do nome.
String clean (const String& written)
{
    auto s = written.trim();
    if (s.length() > 5 && s[4] == '_' && s.substring (0, 4).containsOnly ("0123456789ABCDEF")) s = s.fromFirstOccurrenceOf (" ", false, false).trim();        // "103C_5335KV HP Pavilion"
    static const char* fillers[] { "to be filled", "system manufacturer", "system product", "system version", "system sku", "default string", "not applicable", "not available",
                                   "not specified", "none", "unknown", "undefined", "invalid", "o.e.m", "oem", "n/a", "all series", "type1", "sku" };
    for (const auto* f : fillers) if (s.startsWithIgnoreCase (f)) return {};
    return s.containsAnyOf ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789") ? s : String();
}

// A marca so entra se o modelo ainda nao comeca por ela: "HP" + "HP Pavilion Laptop"
String branded (const String& maker, const String& model)
{
    const auto brand = maker.upToFirstOccurrenceOf (" ", false, false);
    return maker.isEmpty() || model.startsWithIgnoreCase (brand) ? model : (maker + " " + model).trim();
}
}

namespace machine
{
String describe (const Names& raw)
{
    const auto maker = clean (raw.maker), family = clean (raw.family), product = clean (raw.product), version = clean (raw.version);
    auto model = product;
    if (maker.startsWithIgnoreCase ("lenovo") && version.isNotEmpty())                      // a Lenovo grava o nome aqui, e no lugar dele um codigo
        model = product.isEmpty() || version.containsIgnoreCase (product) ? version : version + " (" + product + ")";
    if (family.isNotEmpty() && ! model.containsIgnoreCase (family)) model = model.isEmpty() ? family : family + " " + model;
    if (model.isNotEmpty()) return branded (maker, model);
    const auto board = branded (clean (raw.boardMaker), clean (raw.board));
    return board.isEmpty() ? maker : say ("PC montado, placa-mãe ", "Custom PC, motherboard ") + board;
}

String edition (const String& id)
{
    static const std::pair<const char*, const char*> names[] {
        { "CoreSingleLanguage", "Home Single Language" }, { "CoreCountrySpecific", "Home China" }, { "CoreN", "Home N" }, { "Core", "Home" },
        { "ProfessionalWorkstation", "Pro for Workstations" }, { "ProfessionalEducation", "Pro Education" }, { "ProfessionalN", "Pro N" }, { "Professional", "Pro" },
        { "EnterpriseS", "Enterprise LTSC" }, { "IoTEnterprise", "IoT Enterprise" } };
    for (const auto& [from, to] : names) if (id == from) return to;
    return id;
}

String model()
{
    return describe ({ registry (kBios, "SystemManufacturer"), registry (kBios, "SystemFamily"), registry (kBios, "SystemProductName"), registry (kBios, "SystemVersion"),
                       registry (kBios, "BaseBoardManufacturer"), registry (kBios, "BaseBoardProduct") });
}

String system() { return (juce::SystemStats::getOperatingSystemName() + " " + edition (registry (kWindows, "EditionID"))).trim(); }

String version()
{
    const auto build = registry (kWindows, "CurrentBuild"), patch = registry (kWindows, "UBR");
    auto name = registry (kWindows, "DisplayVersion");
    if (name.isEmpty()) name = registry (kWindows, "ReleaseId");
    return build.isEmpty() ? name : (name + " (" + build + (patch.isEmpty() ? String() : "." + patch) + ")").trim();
}

String processor()
{
    auto name = juce::SystemStats::getCpuModel().replace ("(R)", "", true).replace ("(TM)", "", true).replace (" CPU", "").trim();
    while (name.contains ("  ")) name = name.replace ("  ", " ");
    const int memory = juce::SystemStats::getMemorySizeInMegabytes();                       // um pouco menos que o instalado: uma parte e do video
    return name + (memory > 0 ? ", " + String ((memory + 1023) / 1024) + " GB" : String());
}
}
