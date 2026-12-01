// SparringXPLimit, a RE_Kenshi plugin. GPLv3, see LICENSE.
#include "Hooks.h"
#include "Kep.h"
#include "OptionsUi.h"
#include "Settings.h"
#include "StatLog.h"

__declspec(dllexport) void startPlugin()
{
    loadSettings();
    installKep(); // before installStatLog, which logs what it read
    installXpHooks();
    installStatLog();
    installOptionsUi();
}
