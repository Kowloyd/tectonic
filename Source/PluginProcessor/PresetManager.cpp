#include "PresetManager.h"
using namespace juce;

PresetManager::PresetManager (File f) : folder (std::move (f)) { rescan(); }
File PresetManager::defaultFolder() { return File::getSpecialLocation (File::userApplicationDataDirectory)
   #if JUCE_MAC
    .getChildFile ("Application Support")
   #endif
    .getChildFile ("TECTON").getChildFile ("Presets"); }
File PresetManager::fileFor (const String& n) const { return folder.getChildFile (File::createLegalFileName (n.trim()) + ".tecton"); }

void PresetManager::rescan()
{
    list.clear();
    int i = 0; for (auto& p : tecton::factoryPresets()) list.push_back ({ String (p.name), String (p.category), true, i++, {} });
    auto files = folder.findChildFiles (File::findFiles, false, "*.tecton"); files.sort();
    for (auto& f : files) { tecton::Preset p; if (f.getSize() < 1 << 20 && tecton::fromText (f.loadFileAsString().toStdString(), p)) list.push_back ({ String::fromUTF8 (p.name.c_str()), "User", false, -1, f }); }
}
StringArray PresetManager::categories() const { StringArray a { "All" }; for (auto& c : tecton::presetCategories()) a.add (c); a.add ("User"); return a; }
std::vector<int> PresetManager::filtered (const String& c, const String& s) const
{
    std::vector<int> v; for (int i = 0; i < (int) list.size(); ++i) { auto& e = list[(size_t) i]; if ((c.isEmpty() || c == "All" || e.category == c) && (s.isEmpty() || e.name.containsIgnoreCase (s) || e.category.containsIgnoreCase (s))) v.push_back (i); }
    return v;
}
int PresetManager::find (const String& n, bool factory) const { for (int i = 0; i < (int) list.size(); ++i) if (list[(size_t) i].name == n && list[(size_t) i].factory == factory) return i; return -1; }
bool PresetManager::load (int i, tecton::Preset& p) const
{
    if (i < 0 || i >= (int) list.size()) return false;
    auto& e = list[(size_t) i]; if (e.factory) { p = tecton::factoryPresets()[(size_t) e.factoryIndex]; return true; }
    return tecton::fromText (e.file.loadFileAsString().toStdString(), p);
}
Result PresetManager::saveUser (tecton::Preset p, bool overwrite)
{
    const auto n = String::fromUTF8 (p.name.c_str()).trim().removeCharacters ("\r\n");
    if (n.isEmpty() || File::createLegalFileName (n).isEmpty()) return Result::fail ("Please enter a name.");
    if (find (n, true) >= 0) return Result::fail ("\"" + n + "\" is a factory preset. Please choose another name.");
    const auto f = fileFor (n);
    if (f.existsAsFile() && ! overwrite) return Result::fail ("A user preset with this name already exists.");
    if (const auto r = folder.createDirectory(); r.failed()) return r;
    p.name = n.toStdString(); p.category = "User";
    if (! f.replaceWithText (String::fromUTF8 (tecton::toText (p).c_str()))) return Result::fail ("The preset could not be written to " + f.getFullPathName());
    rescan(); return Result::ok();
}
Result PresetManager::rename (int i, const String& n)
{
    tecton::Preset p; if (i < 0 || i >= (int) list.size() || list[(size_t) i].factory) return Result::fail ("Factory presets cannot be renamed.");
    const auto old = list[(size_t) i].file; if (! load (i, p)) return Result::fail ("The preset could not be read.");
    p.name = n.toStdString(); const auto target = fileFor (n);
    if (const auto r = saveUser (p, target == old); r.failed()) return r;
    if (target != old) old.deleteFile(); rescan(); return Result::ok();
}
Result PresetManager::remove (int i)
{
    if (i < 0 || i >= (int) list.size() || list[(size_t) i].factory) return Result::fail ("Factory presets cannot be deleted.");
    if (! list[(size_t) i].file.moveToTrash() && ! list[(size_t) i].file.deleteFile()) return Result::fail ("The file could not be deleted.");
    rescan(); return Result::ok();
}
