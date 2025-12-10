#include "pch.h"
#include "BoostRefillKey.h"


BAKKESMOD_PLUGIN(BoostRefillKey, "Bind boost refill to a button for easier resets in limited-boost training.", plugin_version, PLUGINTYPE_FREEPLAY)

std::shared_ptr<CVarManagerWrapper> _globalCvarManager;

void BoostRefillKey::onLoad()
{
	_globalCvarManager = cvarManager;
	//LOG("Plugin loaded!");
	// !! Enable debug logging by setting DEBUG_LOG = true in logging.h !!
	//DEBUGLOG("BoostRefillKey debug mode enabled");

	// LOG and DEBUGLOG use fmt format strings https://fmt.dev/latest/index.html
	//DEBUGLOG("1 = {}, 2 = {}, pi = {}, false != {}", "one", 2, 3.14, true);

	//cvarManager->registerNotifier("my_aweseome_notifier", [&](std::vector<std::string> args) {
	//	LOG("Hello notifier!");
	//}, "", 0);

	//auto cvar = cvarManager->registerCvar("template_cvar", "hello-cvar", "just a example of a cvar");
	//auto cvar2 = cvarManager->registerCvar("template_cvar2", "0", "just a example of a cvar with more settings", true, true, -10, true, 10 );

	//cvar.addOnValueChanged([this](std::string cvarName, CVarWrapper newCvar) {
	//	LOG("the cvar with name: {} changed", cvarName);
	//	LOG("the new value is: {}", newCvar.getStringValue());
	//});

	//cvar2.addOnValueChanged(std::bind(&BoostRefillKey::YourPluginMethod, this, _1, _2));

	enabled = std::make_shared<bool>(true);
	cvarManager->registerCvar("BoostRefillKey_Enabled", "1", "Enable/disable the Refill Boost Key plugin", false, true, 0, true, 1).bindTo(enabled);

	boostAmount = std::make_shared<float>(100.0);
	cvarManager->registerCvar("boost_refill_amount", "100.0", "Boost refill amount for 'boost_refill' command", true, true, 0.0, true, 100.0).bindTo(boostAmount);

	keyIdxA = std::make_shared<int>(0);
	keyIdxB = std::make_shared<int>(0);
	cvarManager->registerCvar("BoostRefillKey_IdxA", "0", "", false, true, 0, false).bindTo(keyIdxA);
	cvarManager->registerCvar("BoostRefillKey_IdxB", "0", "", false, true, 0, false).bindTo(keyIdxB);

	cvarManager->registerNotifier("boost_refill", [this](std::vector<std::string> params) {boostRefill(); }, "Set boost to 100 in freeplay/training", PERMISSION_ALL);
	cvarManager->registerNotifier("boost_refill_toggle", [this](std::vector<std::string> params) {pluginToggle(); }, "Toggle the boost_refill command's functionality", PERMISSION_ALL);
	cvarManager->registerNotifier("boost_refill_clearbinds", [this](std::vector<std::string> params) {clearPluginBinds(); }, "Remove any mention of 'boost_refill' in the bakkesmod keybinds", PERMISSION_ALL);
	//cvarManager->registerCvar("CVAR", "DEFAULTVALUE", "DESCRIPTION", true, true, MINVAL, true, MAXVAL);//.bindTo(CVARVARIABLE);
	//gameWrapper->HookEvent("FUNCTIONNAME", std::bind(&TEMPLATE::FUNCTION, this));
	//gameWrapper->HookEventWithCallerPost<ActorWrapper>("FUNCTIONNAME", std::bind(&BoostRefillKey::FUNCTION, this, _1, _2, _3));
	//gameWrapper->RegisterDrawable(bind(&TEMPLATE::Render, this, std::placeholders::_1));
																									//cvarManager->getCvar("BoostRefillKey_IdxA").addOnValueChanged() //implement me pls

	//gameWrapper->HookEvent("Function TAGame.Ball_TA.Explode", [this](std::string eventName) {
	//	LOG("Your hook got called and the ball went POOF");
	//});
	// You could also use std::bind here
	//gameWrapper->HookEvent("Function TAGame.Ball_TA.Explode", std::bind(&BoostRefillKey::YourPluginMethod, this);
}

void BoostRefillKey::boostRefill()
{
	//Don't allow running the command unless we're in freeplay
	if (!(gameWrapper->IsInFreeplay())) {
		return;
	}

	//Don't allow running the command if the plugin is disabled. 
	//Intended to prevent behavior where plugin is disabled, yet functionality remains (since we're using bakkesmod's binding system).
	static auto pluginCvar = cvarManager->getCvar("BoostRefillKey_Enabled");
	if (!pluginCvar) { return; }
	auto pluginEnabled = pluginCvar.getBoolValue();
	if (!pluginEnabled) { return; }

	static auto boostAmountCvar = cvarManager->getCvar("boost_refill_amount");
	if (!boostAmountCvar) { return; }
	auto boostAmountValue = boostAmountCvar.getFloatValue();

	//work down the chain to get the BoostWrapper of your car
	ServerWrapper server = gameWrapper->GetCurrentGameState();
	if (!server) { return; }
	ArrayWrapper<CarWrapper> cars = server.GetCars();
	if (cars.IsNull()) { return; }
	CarWrapper car = cars.Get(0);
	if (!car) { return; }
	BoostWrapper boost = car.GetBoostComponent();
	if (!boost) { return; }

	//now that we have the BoostWrapper safely, set boost amt
	boost.SetCurrentBoostAmount(boostAmountValue);

}

void BoostRefillKey::pluginToggle()
{
	//actually toggle the plugin off
	static auto pluginEnabledCvar = cvarManager->getCvar("BoostRefillKey_Enabled");
	if (!pluginEnabledCvar) { return; }
	auto pluginEnabled = pluginEnabledCvar.getBoolValue();
	pluginEnabledCvar.setValue(!pluginEnabled);
	cvarManager->executeCommand("writeconfig", false);
	
	//discard any unsaved changes to combo boxes
	static auto keyIdxACvar = cvarManager->getCvar("BoostRefillKey_IdxA");
	if (!keyIdxACvar) { return; }
	auto keyIdxAOld = keyIdxACvar.getIntValue();
	static auto keyIdxBCvar = cvarManager->getCvar("BoostRefillKey_IdxB");
	if (!keyIdxBCvar) { return; }
	auto keyIdxBOld = keyIdxBCvar.getIntValue();
	
	*keyIdxA.get() = keyIdxAOld;
	*keyIdxB.get() = keyIdxBOld;
}

void BoostRefillKey::clearPluginBinds()
{
	//TODO now that there are more console commands starting with "boost_refill", need to update search methods.
	//iterate over all binds rather than just clearing last saved bind to cover the case where someone manually runs 'bind key boost_refill', then forgets & can't figure out how to unbind.
	static auto keyIdxACvar = cvarManager->getCvar("BoostRefillKey_IdxA");
	if (!keyIdxACvar) { return; }
	static auto keyIdxBCvar = cvarManager->getCvar("BoostRefillKey_IdxB");
	if (!keyIdxBCvar) { return; }

	//iterate over the list of bindable keys,...
	for (std::string keyName : keyNames) {
		removeBindNondestructive(keyName); //...and remove any mention of 'boost_refill'
	}
	//then, clear the current selection in the combo box,
	*keyIdxA.get() = 0;			//todo-ifneeded does this work? seems like bad shared_ptr practice...
	*keyIdxB.get() = 0;
	//and update/save Cvars
	keyIdxACvar.setValue(*keyIdxA.get());
	keyIdxBCvar.setValue(*keyIdxB.get());
	cvarManager->executeCommand("writeconfig", false);
}

//Shoutout blaku2u and martinn89 in the discord, I kept trying to find ImGui::BeginDisabled() before learning about these functions
void BoostRefillKey::pushDisabledImGui(bool disabled)
{
	if (disabled) {
		ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
		ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
	}
}

void BoostRefillKey::popDisabledImGui(bool disabled)
{
	if (disabled) {
		ImGui::PopItemFlag();
		ImGui::PopStyleVar();
	}
}

std::string BoostRefillKey::trimCommand(std::string oldCommand)
{
	//Expected behavior:
	// trimCommand("") returns ""
	// trimCommand("boost_refill") returns ""
	// trimCommand("default_up;boost_refill") returns "default_up"
	// trimCommand("default_up;boost_refill;third_command") returns "default_up;third_command"

	size_t oldCommandIndex = oldCommand.find("boost_refill");
	std::string newCommand = oldCommand;
	if (oldCommandIndex != std::string::npos) {
		newCommand = oldCommand.replace(oldCommandIndex, 12, ""); //remove first (only, hopefully) mention of 'boost_refill'
		if (newCommand.back() == ';') newCommand.pop_back(); //remove possible trailing semicolons
		size_t doubleSemicolonIndex = newCommand.find(";;");
		if (doubleSemicolonIndex != std::string::npos) newCommand = newCommand.replace(doubleSemicolonIndex, 2, ";"); //remove possible double semicolons
	}
	return newCommand;
}

std::string BoostRefillKey::appendCommand(std::string oldCommand)
{
	//Expected behavior:
	// appendCommand("") returns "boost_refill"
	// appendCommand("default_up") returns "default_up;boost_refill"
	// appendCommand("default_up;second_command") returns "default_up;second_command;boost_refill"

	return (oldCommand.empty() ? "boost_refill" : oldCommand + ";boost_refill");
}

void BoostRefillKey::removeBindNondestructive(std::string keyToRemove)
{
	//It's possible that this function could be destructive if you're doing weird things with your keybinds. 
	//If you think of a case where this could happen, please dm me, I'm not a bakkesmod keybinding expert
	if (keyToRemove == "") { return; } //don't try to remove null bind
	std::string oldCommand = cvarManager->getBindStringForKey(keyToRemove);
	std::string newCommand = trimCommand(oldCommand);
	if (newCommand == "") {
		cvarManager->removeBind(keyToRemove); //if existing bind was just 'boost_refill', just clear it
	}
	else {
		cvarManager->setBind(keyToRemove, newCommand); //otherwise, overwrite the old bind with the new trimmed bind
	}
}

void BoostRefillKey::addBindNondestructive(std::string keyToAdd)
{
	if (keyToAdd == "") { return; } //don't try to set null bind
	std::string oldCommand = cvarManager->getBindStringForKey(keyToAdd);
	std::string newCommand = appendCommand(oldCommand);
	cvarManager->setBind(keyToAdd, newCommand);
}

void BoostRefillKey::RenderSettings()
{
	static auto pluginEnabledCvar = cvarManager->getCvar("BoostRefillKey_Enabled");
	if (!pluginEnabledCvar) { return; }
	auto pluginEnabled = pluginEnabledCvar.getBoolValue();

	static auto keyIdxACvar = cvarManager->getCvar("BoostRefillKey_IdxA");
	if (!keyIdxACvar) { return; }
	auto keyIdxAOld = keyIdxACvar.getIntValue();
	static auto keyIdxBCvar = cvarManager->getCvar("BoostRefillKey_IdxB");
	if (!keyIdxBCvar) { return; }
	auto keyIdxBOld = keyIdxBCvar.getIntValue();

	//Plugin enable/disable checkbox
	if (ImGui::Checkbox("Enable Plugin", &pluginEnabled)) {
		pluginEnabledCvar.setValue(pluginEnabled);
		cvarManager->executeCommand("writeconfig", false);
		
		//Discard any unsaved changes to combo boxes
		*keyIdxA.get() = keyIdxAOld;
		*keyIdxB.get() = keyIdxBOld;
	}
	if (ImGui::IsItemHovered()) {
		ImGui::SetTooltip("Can be bound to 'boost_refill_toggle' if desired");
	}


	if (pluginEnabled) {
		//give full menu for changing keybinds

		////Primary Keybind
		ImGui::SearchableCombo("Primary Keybind", keyIdxA.get(), keyNames, "", "");

		//Check if keybind is already applied
		//todo-ifneeded is it safe to getBindStringForKey on the "" empty key? expecting this to return ""
		std::string keyACommand = cvarManager->getBindStringForKey(keyNames[*keyIdxA.get()]); //I'm a cpp noob so the dereference combined with .get() feels very very odd

		bool keyACommandFound = keyACommand.find("boost_refill") != std::string::npos;
		bool keyACommandExact = keyACommand == "boost_refill";

		//Non-destructive apply button
		ImGui::SameLine();
		pushDisabledImGui(keyACommandFound); //disable apply button if command already contains 'boost_refill'
		if (ImGui::Button("Apply")) {
			//nondestructively remove old keybind
			removeBindNondestructive(keyNames[keyIdxAOld]);
			if (*keyIdxA.get() != 0) {
				//nondestructively add new keybind
				addBindNondestructive(keyNames[*keyIdxA.get()]);
			}
			//update Cvar & save
			keyIdxACvar.setValue(*keyIdxA.get());
			cvarManager->executeCommand("writeconfig", false);
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Apply the keybind, appending boost_refill to the existing bakkesmod keybind if it exists.\nNote that this plugin will never alter your base rocket league binds, only your bakkesmod binds.");
		}
		popDisabledImGui(keyACommandFound);

		//Destructive apply button
		ImGui::SameLine();
		pushDisabledImGui(keyACommandExact); //disable overwrite button if command is already exactly 'boost_refill'
		if (ImGui::Button("Overwrite")) {
			//nondestructively remove old keybind
			removeBindNondestructive(keyNames[keyIdxAOld]);
			if (*keyIdxA.get() != 0) {
				//destructively add new keybind
				cvarManager->setBind(keyNames[*keyIdxA.get()], "boost_refill");
			}
			//update Cvar & save
			keyIdxACvar.setValue(*keyIdxA.get());
			cvarManager->executeCommand("writeconfig", false);
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Apply the keybind, replacing the existing bakkesmod keybind.\nNote that this plugin will never alter your base rocket league binds, only your bakkesmod binds.");
		}
		popDisabledImGui(keyACommandExact);

		//Clear/undo bind button
		ImGui::SameLine();
		if (*keyIdxA.get() == keyIdxAOld) {
			//clear bind button
			pushDisabledImGui(keyIdxAOld == 0);
			if (ImGui::Button("Clear")) {
				//clear the selector box
				*keyIdxA.get() = 0;
				//clear the old keybinding
				removeBindNondestructive(keyNames[keyIdxAOld]);
				//update/save Cvars
				keyIdxACvar.setValue(*keyIdxA.get());
				cvarManager->executeCommand("writeconfig", false);
			}
			if (ImGui::IsItemHovered()) {
				ImGui::SetTooltip("Clear the primary boost refill bind.");
			}
			popDisabledImGui(keyIdxAOld == 0);
		}
		else {
			//undo changes button
			if (ImGui::Button("Undo Change")) {
				//reset the current selection in the combo box
				*keyIdxA.get() = keyIdxAOld;
			}
			if (ImGui::IsItemHovered()) {
				std::string newTooltip = "Revert primary keybind to " + (keyNames[keyIdxAOld] == "" ? "[unbound]" : keyNames[keyIdxAOld]);
				ImGui::SetTooltip(newTooltip.c_str());
			}
		}

		////Secondary Keybind
		ImGui::SearchableCombo("Secondary Keybind", keyIdxB.get(), keyNames, "", "");

		//Check if keybind is already applied
		//todo-ifneeded is it safe to getBindStringForKey on the "" empty key? expecting this to return ""
		std::string keyBCommand = cvarManager->getBindStringForKey(keyNames[*keyIdxB.get()]); //But seeeeems to work exactly how I want

		bool keyBCommandFound = keyBCommand.find("boost_refill") != std::string::npos;
		bool keyBCommandExact = keyBCommand == "boost_refill";

		//Non-destructive apply button
		ImGui::SameLine();
		pushDisabledImGui(keyBCommandFound); //disable apply button if command already contains 'boost_refill'
		if (ImGui::Button("Apply")) {
			//nondestructively remove old keybind
			removeBindNondestructive(keyNames[keyIdxBOld]);
			if (*keyIdxB.get() != 0) {
				//nondestructively add new keybind
				addBindNondestructive(keyNames[*keyIdxB.get()]);
			}
			//update Cvar & save
			keyIdxBCvar.setValue(*keyIdxB.get());
			cvarManager->executeCommand("writeconfig", false);
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Apply the keybind, appending boost_refill to the existing bakkesmod keybind if it exists.\nNote that this plugin will never alter your base rocket league binds, only your bakkesmod binds.");
		}
		popDisabledImGui(keyBCommandFound);

		//Destructive apply button
		ImGui::SameLine();
		pushDisabledImGui(keyBCommandExact); //disable overwrite button if command is already exactly 'boost_refill'
		if (ImGui::Button("Overwrite")) {
			//nondestructively remove old keybind
			removeBindNondestructive(keyNames[keyIdxBOld]);
			if (*keyIdxB.get() != 0) {
				//destructively add new keybind
				cvarManager->setBind(keyNames[*keyIdxB.get()], "boost_refill");
			}
			//update Cvar & save
			keyIdxBCvar.setValue(*keyIdxB.get());
			cvarManager->executeCommand("writeconfig", false);
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Apply the keybind, replacing the existing bakkesmod keybind.\nNote that this plugin will never alter your base rocket league binds, only your bakkesmod binds.");
		}
		popDisabledImGui(keyBCommandExact);

		//Clear/undo bind button
		ImGui::SameLine();
		if (*keyIdxB.get() == keyIdxBOld) { 
			//clear bind button
			pushDisabledImGui(keyIdxBOld == 0);
			if (ImGui::Button("Clear")) {
				//clear the selector box
				*keyIdxB.get() = 0;
				//clear the old keybinding
				removeBindNondestructive(keyNames[keyIdxBOld]);
				//update/save Cvars
				keyIdxACvar.setValue(*keyIdxB.get());
				cvarManager->executeCommand("writeconfig", false);
			}
			if (ImGui::IsItemHovered()) {
				ImGui::SetTooltip("Clear the secondary boost refill bind.");
			}
			popDisabledImGui(keyIdxBOld == 0);
		}
		else {
			//undo changes button
			if (ImGui::Button("Undo Change")) {
				//reset the current selection in the combo box
				*keyIdxB.get() = keyIdxBOld;
			}
			if (ImGui::IsItemHovered()) {
				std::string newTooltip = "Revert secondary keybind to " + (keyNames[keyIdxBOld] == "" ? "[unbound]" : keyNames[keyIdxBOld]);
				ImGui::SetTooltip(newTooltip.c_str());
			}
		}
	}
	else {
		//primary bind
		//show the current selection in a disabled dropdown
		pushDisabledImGui(true);
		ImGui::SearchableCombo("Primary Keybind", &keyIdxAOld, keyNames, "", "");
		popDisabledImGui(true);
		//give an option to clear keybindings without having to enable plugin
		ImGui::SameLine();
		if (ImGui::Button("Clear")) {
			//clear the selector box
			*keyIdxA.get() = 0;
			//clear the old keybinding
			removeBindNondestructive(keyNames[keyIdxAOld]);
			//update/save Cvars
			keyIdxACvar.setValue(*keyIdxA.get());
			cvarManager->executeCommand("writeconfig", false);
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Clear the primary boost refill bind.");
		}
		
		//secondary bind
		//show the current selection in a disabled dropdown
		pushDisabledImGui(true);
		ImGui::SearchableCombo("Secondary Keybind", &keyIdxBOld, keyNames, "", "");
		popDisabledImGui(true);
		//give an option to clear keybindings without having to enable plugin
		ImGui::SameLine();
		if (ImGui::Button("Clear")) {
			//clear the selector box
			*keyIdxB.get() = 0;
			//clear the old keybinding
			removeBindNondestructive(keyNames[keyIdxBOld]);
			//update/save Cvars
			keyIdxBCvar.setValue(*keyIdxB.get());
			cvarManager->executeCommand("writeconfig", false);
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Clear the secondary boost refill bind.");
		}

		if (ImGui::Button("Clear All Plugin Keybinds")) {
			clearPluginBinds();
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Looks through all of your bakkesmod keybinds and removes any mention of 'boost_refill'.\nIf you don't trust this, you can just look through the 'bindings' tab yourself in the settings menu.");
		}

		//Remind user that plugin won't do anything when disabled
		ImGui::TextUnformatted("Note that the 'boost_refill' command will not function while the plugin is disabled.");
		ImGui::TextUnformatted("This is so bakkesmod can harmlessly store your keybindings while the plugin is off.");
		ImGui::TextUnformatted("If you'd like to clear your keybinds anyway, you can do so above.");
	}
}
