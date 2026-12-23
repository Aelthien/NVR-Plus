#pragma once

NiD3DVertexShader* (__thiscall* CreateVertexShader)(BSShader*, char*, char*, char*, char*) = (NiD3DVertexShader* (__thiscall*)(BSShader*, char*, char*, char*, char*))Hooks::CreateVertexShader;
NiD3DVertexShader* __fastcall CreateVertexShaderHook(BSShader* This, UInt32 edx, char* FileName, char* Arg2, char* ShaderType, char* ShaderName) {

	NiD3DVertexShader* Shader = (*CreateVertexShader)(This, FileName, Arg2, ShaderType, ShaderName);
	if (!Shader || !ShaderName || !TheShaderManager) return Shader;

	const char* Name = ShaderName;
	if (!strncmp(ShaderName, "ISNOISESCROLLANDBLEND", 21)) {
		Name = "WATERHEIGHTMAP0.vso";
		TheShaderManager->WaterVertexShaders[0] = Shader;
	}
	else if (!strncmp(ShaderName, "ISNOISENORMALMAP", 16)) {
		Name = "WATERHEIGHTMAP1.vso";
		TheShaderManager->WaterVertexShaders[1] = Shader;
	}
	NiD3DVertexShaderEx* State = NiD3DVertexShaderEx::Register(Shader, Name);
	if (State && !State->ShaderProg && !State->ShaderProgE && !State->ShaderProgI)
		TheShaderManager->LoadShader(Shader);
	return Shader;

}

NiD3DPixelShader* (__thiscall* CreatePixelShader)(BSShader*, char*, char*, char*, char*) = (NiD3DPixelShader* (__thiscall*)(BSShader*, char*, char*, char*, char*))Hooks::CreatePixelShader;
NiD3DPixelShader* __fastcall CreatePixelShaderHook(BSShader* This, UInt32 edx, char* FileName, char* Arg2, char* ShaderType, char* ShaderName) {

	NiD3DPixelShader* Shader = (*CreatePixelShader)(This, FileName, Arg2, ShaderType, ShaderName);
	if (!Shader || !ShaderName || !TheShaderManager) return Shader;

	const char* Name = ShaderName;
	if (!strncmp(ShaderName, "ISNOISESCROLLANDBLEND", 21)) {
		Name = "WATERHEIGHTMAP0.pso";
		TheShaderManager->WaterPixelShaders[0] = Shader;
	}
	else if (!strncmp(ShaderName, "ISNOISENORMALMAP", 16)) {
		Name = "WATERHEIGHTMAP1.pso";
		TheShaderManager->WaterPixelShaders[1] = Shader;
	}
	NiD3DPixelShaderEx* State = NiD3DPixelShaderEx::Register(Shader, Name);
	if (State && !State->ShaderProg && !State->ShaderProgE && !State->ShaderProgI)
		TheShaderManager->LoadShader(Shader);
	return Shader;

}

void (__cdecl* SetShaderPackage)(int, int, UInt8, int, char*, int) = (void (__cdecl*)(int, int, UInt8, int, char*, int))Hooks::SetShaderPackage;
void __cdecl SetShaderPackageHook(int Arg1, int Arg2, UInt8 Force1XShaders, int Arg4, char* GraphicsName, int Arg6) {
	
	UInt32* ShaderPackage = (UInt32*)0x011F91C0;
	UInt32* ShaderPackageMax = (UInt32*)0x011F91BC;

	SetShaderPackage(Arg1, Arg2, Force1XShaders, Arg4, GraphicsName, Arg6);
	*ShaderPackage = 7;
	*ShaderPackageMax = 7;

}