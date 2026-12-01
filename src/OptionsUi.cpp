// A button on the last tab (MODS) of Kenshi's options screen opens our own
// window, the same arrangement RE_Kenshi uses for its settings.
#include "OptionsUi.h"
#include "Settings.h"
#include "StatLog.h"

#include <Debug.h>
#include <core/Functions.h>
#include <kenshi/gui/OptionsWindow.h>

#include <mygui/MyGUI_Button.h>
#include <mygui/MyGUI_Delegate.h>
#include <mygui/MyGUI_Gui.h>
#include <mygui/MyGUI_LayerManager.h>
#include <mygui/MyGUI_ScrollBar.h>
#include <mygui/MyGUI_TabControl.h>
#include <mygui/MyGUI_TabItem.h>
#include <mygui/MyGUI_TextBox.h>
#include <mygui/MyGUI_Window.h>

#include <iomanip>
#include <sstream>

namespace
{
    MyGUI::Window* s_window = NULL;
    MyGUI::TextBox* s_ratioLabel = NULL;

    void showRatio()
    {
        std::ostringstream text;
        text << "Skill cap: " << std::fixed << std::setprecision(2)
             << g_settings.capRatioPercent / 100.0f << "x the higher skill";
        s_ratioLabel->setCaption(text.str());
    }

    void onChanged()
    {
        saveSettings();
        recordSettings();
    }

    // one handler per tick box
    template <bool Settings::*Field>
    void onTick(MyGUI::Widget* sender)
    {
        MyGUI::Button* box = sender->castType<MyGUI::Button>();
        g_settings.*Field = !(g_settings.*Field);
        box->setStateSelected(g_settings.*Field);
        onChanged();
    }

    void onRatio(MyGUI::ScrollBar*, size_t position)
    {
        g_settings.capRatioPercent = static_cast<int>(position);
        showRatio();
        onChanged();
    }

    void onWindowButton(MyGUI::Window* sender, const std::string& name)
    {
        if (name == "close")
            sender->setVisible(false);
    }

    void addTick(MyGUI::Widget* parent, float y, const char* caption, bool value,
        void (*handler)(MyGUI::Widget*), const char* name)
    {
        MyGUI::TextBox* label = parent->createWidgetReal<MyGUI::TextBox>("Kenshi_GenericTextBoxFlat",
            0.04f, y, 0.80f, 0.09f, MyGUI::Align::Default, std::string(name) + "Label");
        label->setCaption(caption);
        MyGUI::Button* box = parent->createWidgetReal<MyGUI::Button>("Kenshi_TickBoxSkin",
            0.87f, y, 0.08f, 0.09f, MyGUI::Align::Default, name);
        box->setStateSelected(value);
        box->eventMouseButtonClick += MyGUI::newDelegate(handler);
    }

    void createSettingsWindow()
    {
        s_window = MyGUI::Gui::getInstance().createWidgetReal<MyGUI::Window>("Kenshi_WindowCX",
            0.33f, 0.25f, 0.34f, 0.50f, MyGUI::Align::Center, "Window", "SparringXPLimitWindow");
        s_window->setCaption("Sparring XP Limit");
        s_window->eventWindowButtonPressed += MyGUI::newDelegate(onWindowButton);
        MyGUI::Widget* client = s_window->getClientWidget();

        addTick(client, 0.02f, "Limit attributes",
            g_settings.limitAttributes, onTick<&Settings::limitAttributes>, "SXLAttributes");
        addTick(client, 0.15f, "Limit combat skills", g_settings.limitCombat,
            onTick<&Settings::limitCombat>, "SXLCombat");
        addTick(client, 0.28f, "Limit weapon skills", g_settings.limitWeapons,
            onTick<&Settings::limitWeapons>, "SXLWeapons");
        addTick(client, 0.41f, "Limit ranged skills", g_settings.limitRanged,
            onTick<&Settings::limitRanged>, "SXLRanged");

        s_ratioLabel = client->createWidgetReal<MyGUI::TextBox>("Kenshi_GenericTextBoxFlat",
            0.04f, 0.56f, 0.91f, 0.09f, MyGUI::Align::Default, "SXLRatioLabel");
        showRatio();
        MyGUI::ScrollBar* ratio = client->createWidgetReal<MyGUI::ScrollBar>("Kenshi_ScrollBar",
            0.04f, 0.68f, 0.91f, 0.07f, MyGUI::Align::Default, "SXLRatio");
        ratio->setScrollRange(201); // positions 0..200
        ratio->setScrollPosition(g_settings.capRatioPercent);
        ratio->eventScrollChangePosition += MyGUI::newDelegate(onRatio);

        addTick(client, 0.83f, "Log stat changes", g_settings.logChanges,
            onTick<&Settings::logChanges>, "SXLLog");
    }

    void onOpen(MyGUI::Widget*)
    {
        if (!s_window)
            createSettingsWindow();
        s_window->setVisible(true);
        // showing it again does not raise it above the options window
        MyGUI::LayerManager::getInstance().upLayerItem(s_window);
    }

    void (*create_orig)(OptionsWindow*);
    void create_hook(OptionsWindow* self)
    {
        create_orig(self);

        MyGUI::TabControl* tabs = self->tabs;
        if (!tabs || tabs->getItemCount() == 0)
            return;
        MyGUI::TabItem* modsTab = tabs->getItemAt(tabs->getItemCount() - 1);
        if (modsTab->findWidget("SparringXPLimitOpen"))
            return;
        // below RE_Kenshi's own button, which sits at y = 0.02
        MyGUI::Button* button = modsTab->createWidgetReal<MyGUI::Button>("Kenshi_Button1",
            0.7f, 0.08f, 0.25f, 0.05f, MyGUI::Align::Top | MyGUI::Align::Left, "SparringXPLimitOpen");
        button->setCaption("Sparring XP settings");
        button->eventMouseButtonClick += MyGUI::newDelegate(onOpen);
    }
}

void installOptionsUi()
{
    if (KenshiLib::SUCCESS != KenshiLib::AddHook(
            KenshiLib::GetRealAddress(&OptionsWindow::create), create_hook, &create_orig))
        ErrorLog("SparringXPLimit: could not hook OptionsWindow::create");
}
