// Build in an x86 Visual Studio developer prompt with cl /EHsc /O2 ShaderStateTest.cpp
#include <windows.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <new>

struct FakePlayer {
	bool Outside;
	bool GetWorldSpace() const { return Outside; }
} *Player;
struct IDirect3DVertexShader9 {};
struct IDirect3DPixelShader9 {};
struct NiD3DVertexShader {
	unsigned char Padding[0x34];
	IDirect3DVertexShader9* ShaderHandle;
	void* Declaration;
};
struct NiD3DPixelShader {
	unsigned char Padding[0x2C];
	IDirect3DPixelShader9* ShaderHandle;
};
template<class Handle> struct Record {
	Handle* ShaderHandle;
	int Calls;
	void SetCT() { ++Calls; }
};
using ShaderRecordVertex = Record<IDirect3DVertexShader9>;
using ShaderRecordPixel = Record<IDirect3DPixelShader9>;
#include "../TESReloaded/Core/Hooks/NewVegas/ShaderState.h"

template<class Native, class Handle, class State>
void Check(unsigned char* InEnd) {
	Handle Original, Replacement, Reused;
	Native* Shader = new (InEnd - sizeof(Native)) Native{};
	Shader->ShaderHandle = &Original;
	Native Before = *Shader;
	assert(!State::Register(nullptr, "test"));
	assert(!State::Register(Shader, nullptr));
	assert(!State::Find(Shader));
	State* Entry = State::Register(Shader, "WATER004");
	assert(Entry && Entry == State::Find(Shader));
	assert(!memcmp(&Before, Shader, sizeof(Before)));
	Entry->ShaderProg = new Record<Handle>{&Replacement, 0};
	Entry->SetupShader(&Original);
	assert(Shader->ShaderHandle == &Replacement && Entry->ShaderProg->Calls == 1);
	assert(Entry == State::Register(Shader, "WATER004"));
	Entry->DisposeShader();
	assert(!memcmp(&Before, Shader, sizeof(Before)));
	Shader->ShaderHandle = &Reused;
	assert(!State::Find(Shader));
	Entry = State::Register(Shader, "WATER008");
	assert(Entry && Entry->ShaderHandleBackup == &Reused);
	Entry->DisposeShader();
	assert(Shader->ShaderHandle == &Reused);
}

int main() {
	static_assert(sizeof(NiD3DVertexShader) == 0x3C && sizeof(NiD3DPixelShader) == 0x30, "Use x86");
	SYSTEM_INFO Info;
	GetSystemInfo(&Info);
	unsigned char* Memory = (unsigned char*)VirtualAlloc(nullptr, 2 * Info.dwPageSize, MEM_RESERVE, PAGE_NOACCESS);
	if (!Memory || !VirtualAlloc(Memory, Info.dwPageSize, MEM_COMMIT, PAGE_READWRITE)) return 1;
	unsigned char* End = Memory + Info.dwPageSize;
	Check<NiD3DVertexShader, IDirect3DVertexShader9, NiD3DVertexShaderEx>(End);
	Check<NiD3DPixelShader, IDirect3DPixelShader9, NiD3DPixelShaderEx>(End);
	VirtualFree(Memory, 0, MEM_RELEASE);
	puts("Vertex and pixel shader guard-page checks passed.");
}
