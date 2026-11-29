// SparringXPLimit, a RE_Kenshi plugin. GPLv3, see LICENSE.
#include "Hooks.h"
#include "OptionsUi.h"
#include "Settings.h"
#include "StatLog.h"

__declspec(dllexport) void startPlugin()
{
    loadSettings();
    installXpHooks();
    installStatLog();
    installOptionsUi();
}
