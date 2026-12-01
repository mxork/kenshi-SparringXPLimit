#include "Kep.h"
#include "StatLog.h"

#include <Debug.h>
#include <core/Functions.h>
#include <kenshi/GameWorld.h>

#include <fstream>
#include <iterator>
#include <string>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

namespace
{
    // kep_settings.json beside its DLL, which it writes at startup and on saving options
    bool readCombatExpansion()
    {
        HMODULE module = GetModuleHandleA("KenshiExtensionPlugin.dll");
        char path[MAX_PATH] = { 0 };
        if (!module || !GetModuleFileNameA(module, path, MAX_PATH))
            return false;
        std::string settings(path);
        settings.erase(settings.find_last_of("\\/") + 1);
        std::ifstream file((settings + "kep_settings.json").c_str());
        std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

        const std::string key("\"combat_ex\"");
        size_t at = text.find(key);
        if (at == std::string::npos)
            return false;
        at = text.find_first_not_of(" \t\r\n:", at + key.size());
        return at != std::string::npos && text.compare(at, 4, "true") == 0;
    }

    bool s_rangedDodge = false;

    void (*loadAllPlatoons_orig)(GameWorld*);
    void loadAllPlatoons_hook(GameWorld* self)
    {
        s_rangedDodge = readCombatExpansion();
        recordSettings();
        loadAllPlatoons_orig(self);
    }
}

void installKep()
{
    s_rangedDodge = readCombatExpansion();
    if (KenshiLib::SUCCESS != KenshiLib::AddHook(
            KenshiLib::GetRealAddress(&GameWorld::loadAllPlatoons), loadAllPlatoons_hook, &loadAllPlatoons_orig))
        ErrorLog("SparringXPLimit: could not hook loadAllPlatoons; KEP settings are only read at startup");
}

bool kepRangedDodge()
{
    return s_rangedDodge;
}
