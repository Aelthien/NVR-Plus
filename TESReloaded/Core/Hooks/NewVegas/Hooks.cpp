#include "Hooks.h"
#include "DayNightClock.h"

namespace {
	DayNightClock preview;
	constexpr UInt32 calendarHour = 0x00867DA0;

	// Only the calendar read in Sky::Update gets a preview hour. AI, scripts and saves
	// keep using the unmodified calendar and the normal time scale.
	float __fastcall PreviewSkyHour(void* calendar, void*) {
		const float real = reinterpret_cast<float (__thiscall*)(void*)>(calendarHour)(calendar);
		const DWORD now = GetTickCount();
		static DWORD checked = 0;
		static bool loaded = false, enabled = false;
		static unsigned seconds = 60;
		if (!loaded || now - checked >= 1000) {
			const char* path = ".\\Data\\NVSE\\Plugins\\ClassicDayNight.ini";
			enabled = GetPrivateProfileIntA("DayNightTest", "Enabled", 0, path) != 0;
			seconds = GetPrivateProfileIntA("DayNightTest", "CycleSeconds", 60, path);
			if (seconds < 10 || seconds > 3600) seconds = 60;
			checked = now;
			loaded = true;
		}
		const bool paused = !InterfaceManager || !InterfaceManager->IsActive(Menu::MenuType::kMenuType_None);
		const bool outdoors = Player && Player->GetWorldSpace();
		const bool classic = RenderManager::ClassicUpdated && now - RenderManager::ClassicUpdated <= 250;
		const bool wasActive = preview.active;
		float hour = preview.Tick(now, real, enabled && outdoors && (classic || (paused && wasActive)), paused, seconds);
		if (preview.active != wasActive)
			Logger::Log("Classic day/night preview %s at %.2f, %u seconds per day", preview.active ? "started" : "stopped", hour, seconds);
		return hour;
	}

	void InstallSkyPreview() {
		// New Vegas 1.4.0.525. Require one direct call to Calendar::GetHour in the
		// opening part of Sky::Update. Leave replaced or ambiguous calls alone.
		UInt32 call = 0;
		for (UInt32 addr = 0x0063AC70; addr < 0x0063AD10; ++addr) {
			if (*reinterpret_cast<const UInt8*>(addr) != 0xE8) continue;
			UInt32 displacement;
			memcpy(&displacement, reinterpret_cast<const void*>(addr + 1), sizeof(displacement));
			if (addr + 5 + displacement != calendarHour) continue;
			if (call) { call = 0; break; }
			call = addr;
		}
		if (!call) {
			Logger::Log("Classic day/night preview unavailable: Sky calendar call did not match");
			return;
		}
		SafeWriteCall(call, reinterpret_cast<UInt32>(PreviewSkyHour));
		Logger::Log("Classic day/night preview installed at %08X", call);
	}
}

bool ClassicDayNightActive() { return preview.active; }

void AttachHooks() {
	InstallSkyPreview();
	
	ffi::MainStruct* SettingsMain = &TheSettingManager->Config->Main;

	DetourTransactionBegin();
	DetourUpdateThread(GetCurrentThread());
	DetourAttach(&(PVOID&)ReadSetting,					&ReadSettingHook);
	DetourAttach(&(PVOID&)WriteSetting,					&WriteSettingHook);
	DetourAttach(&(PVOID&)LoadGame,						&LoadGameHook);
	DetourAttach(&(PVOID&)NewMain,						&NewMainHook);
	DetourAttach(&(PVOID&)InitializeRenderer,			&InitializeRendererHook);
	DetourAttach(&(PVOID&)NewTES,						&NewTESHook);
	DetourAttach(&(PVOID&)NewPlayerCharacter,			&NewPlayerCharacterHook);
	DetourAttach(&(PVOID&)NewSceneGraph,				&NewSceneGraphHook);
	DetourAttach(&(PVOID&)NewMainDataHandler,			&NewMainDataHandlerHook);
	DetourAttach(&(PVOID&)NewMenuInterfaceManager,		&NewMenuInterfaceManagerHook);
	DetourAttach(&(PVOID&)NewQueuedModelLoader,			&NewQueuedModelLoaderHook);
	DetourAttach(&(PVOID&)CreateVertexShader,			&CreateVertexShaderHook);
	DetourAttach(&(PVOID&)CreatePixelShader,			&CreatePixelShaderHook);
	DetourAttach(&(PVOID&)SetShaderPackage,				&SetShaderPackageHook);
	DetourAttach(&(PVOID&)Render,						&RenderHook);
	DetourAttach(&(PVOID&)ProcessImageSpaceShaders,		&ProcessImageSpaceShadersHook);
	DetourAttach(&(PVOID&)RenderWorldSceneGraph,		&RenderWorldSceneGraphHook);
	DetourAttach(&(PVOID&)RenderFirstPerson,			&RenderFirstPersonHook);
	DetourAttach(&(PVOID&)SetShaders,					&SetShadersHook);
	DetourAttach(&(PVOID&)SetSamplerState,				&SetSamplerStateHook);
	DetourAttach(&(PVOID&)RenderReflections,			&RenderReflectionsHook);
	DetourAttach(&(PVOID&)WaterManager_4E8EC0,			&WaterManager_4E8EC0Hook);
	DetourAttach(&(PVOID&)RenderPipboy,					&RenderPipboyHook);
	DetourAttach(&(PVOID&)ShowDetectorWindow,			&ShowDetectorWindowHook);
	DetourAttach(&(PVOID&)LoadForm,						&LoadFormHook);
	DetourAttach(&(PVOID&)GetWaterHeightLOD, &GetWaterHeightLODHook);
	if (TheSettingManager->Config->FlyCam.Enabled) DetourAttach(&(PVOID&)UpdateFlyCam, &UpdateFlyCamHook);
	DetourTransactionCommit();
	
	
	SafeWrite8(0x00466877,	sizeof(TESRegionEx));
	SafeWrite8(0x004F1107,	sizeof(TESRegionEx));
	SafeWrite32(0x00E7624D, sizeof(RenderManager));
	SafeWrite32(0x00466606, sizeof(TESWeatherEx));
	SafeWrite32(0x0046CF9B, sizeof(TESWeatherEx));

	SafeWrite8(0x008751C0, 0);				// Stops to clear the depth buffer when rendering the 1st person node
	SafeWrite16(0x0086A170, 0x9090);		// Avoids to pause the game when ALT-TAB

	SafeWriteJump(Jumpers::DetectorWindow::CreateTreeViewHook,	(UInt32)DetectorWindowCreateTreeViewHook);
	SafeWriteJump(Jumpers::DetectorWindow::DumpAttributesHook,	(UInt32)DetectorWindowDumpAttributesHook);
	SafeWriteJump(Jumpers::DetectorWindow::ConsoleCommandHook,	(UInt32)DetectorWindowConsoleCommandHook);
	SafeWriteCall(Jumpers::DetectorWindow::SetNodeName,			(UInt32)DetectorWindowSetNodeName);
	SafeWriteJump(Jumpers::RenderInterface::Hook,				(UInt32)RenderInterfaceHook);
	SafeWriteJump(Jumpers::SetRegionEditorName::Hook,			(UInt32)SetRegionEditorNameHook);
	SafeWriteJump(Jumpers::SetWeatherEditorName::Hook,			(UInt32)SetWeatherEditorNameHook);
	SafeWriteJump(Jumpers::Shadows::RenderShadowMapHook,		(UInt32)RenderShadowMapHook);
//	SafeWriteJump(Jumpers::Shadows::RenderShadowMap1Hook,		(UInt32)RenderShadowMap1Hook);
	SafeWriteJump(Jumpers::Shadows::AddCastShadowFlagHook,		(UInt32)AddCastShadowFlagHook);
	SafeWriteJump(Jumpers::Shadows::LeavesNodeNameHook,			(UInt32)LeavesNodeNameHook);
	SafeWriteCall(Jumpers::MainMenuMusic::Fix1,					(UInt32)MainMenuMusicFix);
	SafeWriteCall(Jumpers::MainMenuMusic::Fix2,					(UInt32)MainMenuMusicFix);

	SafeWriteJump(0x004E4C3B, 0x004E4C42); // Fixes reflections when cell water height is not like worldspace water height
	SafeWriteJump(0x004E4DA4, 0x004E4DAC); // Fixes reflections on the distant water
	SafeWriteCall(0x00875B86, 0x00710AB0); // Sets the world fov at the end of 1st person rendering
	SafeWriteCall(0x00875B9D, 0x00710AB0); // Sets the world fov at the end of 1st person rendering
	SafeWriteJump(0x00C03F49, 0x00C03F5A); // Fixes wrong rendering for image space effects
	
	//if (SettingsMain->Shaders.Water) {
		//*Pointers::ShaderParams::WaterHighResolution = 1;
		SafeWriteCall(Jumpers::MultiBoundWaterHeight::Fix1, (UInt32)MultiBoundWaterHeightFix);
		SafeWriteCall(Jumpers::MultiBoundWaterHeight::Fix2, (UInt32)MultiBoundWaterHeightFix);
	//}

	if (TheSettingManager->Config->Main.ReplaceIntroAndMainMenuBackgroundVideos) SafeWriteJump(Jumpers::SetTileShaderConstants::Hook, (UInt32)SetTileShaderConstantsHook);
	
	if (TheSettingManager->Config->Main.RemovePrecipitations) {
		SafeWriteJump(0x0063AFC4, 0x0063AFD8);
		SafeWriteJump(0x0063A5CB, 0x0063A5DE);
	}
	
	if (TheSettingManager->Config->FlyCam.Enabled) {
		SafeWriteJump(Jumpers::FlyCam::UpdateForwardFlyCamHook, (UInt32)UpdateForwardFlyCamHook);
		SafeWriteJump(Jumpers::FlyCam::UpdateBackwardFlyCamHook, (UInt32)UpdateBackwardFlyCamHook);
		SafeWriteJump(Jumpers::FlyCam::UpdateRightFlyCamHook, (UInt32)UpdateRightFlyCamHook);
		SafeWriteJump(Jumpers::FlyCam::UpdateLeftFlyCamHook, (UInt32)UpdateLeftFlyCamHook);
	}

}
