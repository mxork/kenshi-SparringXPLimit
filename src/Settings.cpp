#include "Settings.h"

#include <Debug.h>

#include <cstdlib>
#include <fstream>
#include <string>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

Settings g_settings = { true, true, true, true, 100, 101.0f, false };

namespace
{
    // settings.ini lives next to this DLL, i.e. in the mod folder
    std::string settingsPath()
    {
        HMODULE module = NULL;
        char path[MAX_PATH] = { 0 };
        if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCSTR>(&g_settings), &module)
            || !GetModuleFileNameA(module, path, MAX_PATH))
            return "";
        std::string result(path);
        size_t slash = result.find_last_of("\\/");
        if (slash == std::string::npos)
            return "";
        return result.substr(0, slash + 1) + "settings.ini";
    }
}

void loadSettings()
{
    std::ifstream file(settingsPath().c_str());
    std::string line;
    while (std::getline(file, line)) // a missing file keeps the defaults
    {
        size_t equals = line.find('=');
        if (equals == std::string::npos)
            continue;
        std::string key = line.substr(0, equals);
        int value = std::atoi(line.c_str() + equals + 1);
        if (key == "limitAttributes")
            g_settings.limitAttributes = value != 0;
        else if (key == "limitCombat")
            g_settings.limitCombat = value != 0;
        else if (key == "limitWeapons")
            g_settings.limitWeapons = value != 0;
        else if (key == "limitRanged")
            g_settings.limitRanged = value != 0;
        else if (key == "capRatioPercent")
            g_settings.capRatioPercent = value < 0 ? 0 : (value > 200 ? 200 : value);
        else if (key == "maxSkill")
        {
            float max = static_cast<float>(std::atof(line.c_str() + equals + 1));
            if (max > 0)
                g_settings.maxSkill = max;
        }
        else if (key == "logChanges")
            g_settings.logChanges = value != 0;
    }
}

void saveSettings()
{
    std::ofstream file(settingsPath().c_str());
    file << "limitAttributes=" << (g_settings.limitAttributes ? 1 : 0) << "\n"
         << "limitCombat=" << (g_settings.limitCombat ? 1 : 0) << "\n"
         << "limitWeapons=" << (g_settings.limitWeapons ? 1 : 0) << "\n"
         << "limitRanged=" << (g_settings.limitRanged ? 1 : 0) << "\n"
         << "capRatioPercent=" << g_settings.capRatioPercent << "\n"
         << "maxSkill=" << g_settings.maxSkill << "\n"
         << "logChanges=" << (g_settings.logChanges ? 1 : 0) << "\n";
    if (!file)
        ErrorLog("SparringXPLimit: could not save settings.ini");
}
