#pragma once

#include "GuiBase.h"
#include "bakkesmod/plugin/bakkesmodplugin.h"
#include "bakkesmod/plugin/pluginwindow.h"
#include "bakkesmod/plugin/PluginSettingsWindow.h"

#include "IMGUI/imgui.h" //needed for PushItemFlag disabling of buttons
#include "IMGUI/imgui_internal.h" //needed for PushItemFlag disabling

#include "KeyNames.h" //accessing valid keys list
#include "version.h"
constexpr auto plugin_version = stringify(VERSION_MAJOR) "." stringify(VERSION_MINOR) "." stringify(VERSION_PATCH) "." stringify(VERSION_BUILD);


class BoostRefillKey: public BakkesMod::Plugin::BakkesModPlugin
	,public SettingsWindowBase // Uncomment if you wanna render your own tab in the settings menu
	//,public PluginWindowBase // Uncomment if you want to render your own plugin window
{
	//cvars
	std::shared_ptr<bool> enabled;
	std::shared_ptr<float> boostAmount;
	std::shared_ptr<int> keyIdxA;
	std::shared_ptr<int> keyIdxB;

	//Boilerplate
	void onLoad() override;
	//void onUnload() override; // Uncomment and implement if you need a unload method
	
	//Gameplay functionality
	void boostRefill();
	void pluginToggle();
	void clearPluginBinds();

	//Utility
	void pushDisabledImGui(bool disabled);
	void popDisabledImGui(bool disabled);
	std::string trimCommand(std::string oldCommand);
	std::string appendCommand(std::string oldCommand);
	void removeBindNondestructive(std::string keyToRemove);
	void addBindNondestructive(std::string keyToAdd);

public:
	void RenderSettings() override; // Uncomment if you wanna render your own tab in the settings menu
	//void RenderWindow() override; // Uncomment if you want to render your own plugin window
};
