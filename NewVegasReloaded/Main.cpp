#define WaitForDebugger 0
#define HookDevice 0

#include "Hooks/NewVegas/Hooks.h"
#include "Device/Hook.h"

namespace {
	struct Message { const char* Sender; UInt32 Type, Size; void* Data; };
	struct Messaging {
		UInt32 Version;
		bool (*Listen)(UInt32, const char*, void (*)(Message*));
	};
	struct ClassicCamera { float X, Y, Z, Width, Distance; const bool* Pass; };
	static_assert(sizeof(ClassicCamera) == 24, "Classic camera message v1");
	Messaging* Messages;
	UInt32 Handle;

	void ReceiveCamera(Message* InMessage) {
		if (InMessage->Type != 0x49534F31 || InMessage->Size != sizeof(ClassicCamera) || !InMessage->Data) return;
		ClassicCamera* Camera = static_cast<ClassicCamera*>(InMessage->Data);
		if (!(Camera->Width > 0 && Camera->Distance > 0)) return;
		RenderManager::ClassicFocus = D3DXVECTOR4(Camera->X, Camera->Y, Camera->Z, Camera->Width);
		RenderManager::ClassicUpdated = GetTickCount();
		static bool Logged = false;
		if (!Logged) {
			Logger::Log("Classic camera connected, width %.1f, distance %.1f", Camera->Width, Camera->Distance);
			Logged = true;
		}
		Camera->Pass = &RenderManager::InReloadedPass;
	}

	void ReceiveNVSE(Message* InMessage) {
		if (InMessage->Type == 0) Messages->Listen(Handle, "isometric", ReceiveCamera);
	}
}

extern "C" {

	bool NVSEPlugin_Query(const PluginInterface* Interface, PluginInfo* Info) {
		
		Info->InfoVersion = PluginInfo::kInfoVersion;
		Info->Name = "NewVegasReloaded";
		Info->Version = 4;
		return true;

	}

	bool NVSEPlugin_Load(const PluginInterface* Interface) {

#if _DEBUG
	#if WaitForDebugger
		while (!IsDebuggerPresent()) Sleep(10);
	#endif
#endif
#if HookDevice
		AttachDeviceHooks();
#endif

		Logger::Initialize("NewVegasReloaded.log");
		CommandManager::Initialize(Interface);

		if (!Interface->IsEditor) {
			Messages = static_cast<Messaging*>(Interface->QueryInterface(PluginInterface::kInterface_Messaging));
			Handle = Interface->GetPluginHandle();
			if (Messages) Messages->Listen(Handle, "NVSE", ReceiveNVSE);
			PluginVersion::CreateVersionString();
			SettingManager::Initialize();
			TheSettingManager->Interface = const_cast<PluginInterface*>(Interface);
			TheSettingManager->SetGame(ffi::Game::NewVegas);
			TheSettingManager->LoadSettings();
			AttachHooks();
		}
		return true;

	}

};