#include "Hooks.h"
#include "FormLoader.h"
#include "Settings.h"
#include "Events.h"

void InitListener(SKSE::MessagingInterface::Message* a_msg)
{
	switch (a_msg->type) {
	case SKSE::MessagingInterface::kDataLoaded:
        FormLoader::GetSingleton()->LoadAllForms();
        Settings::GetSingleton()->LoadSettings();
        Hooks::Install();
        Events::OnCombatEventHandler::Register();
		break;
	}
}

SKSE_PLUGIN_LOAD(const SKSE::LoadInterface* skse)
{
    SKSE::Init(skse, { .logPattern = "[%T.%e UTC%z] [%L] [%=5t] %v", .trampoline = true, .trampolineSize = 42 });

    auto messaging = SKSE::GetMessagingInterface();
    if (!messaging->RegisterListener(InitListener)) {
        return false;
    }

    logger::info("DragonWar loaded successfully");
    return true;
}
