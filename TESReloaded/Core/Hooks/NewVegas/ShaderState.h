#pragma once
#include <unordered_map>

// Shader packages can return engine-sized objects from multiple allocators.
template<class Native, class Record, class Handle>
class ShaderState {
	Native* Owner = nullptr;
	Handle* LastHandle = nullptr;
	using Table = std::unordered_map<Native*, ShaderState>;

	static Table& States() {
		static Table Entries;
		return Entries;
	}

	void ReleasePrograms() {
		delete ShaderProgE;
		delete ShaderProgI;
		delete ShaderProg;
		ShaderProgE = ShaderProgI = ShaderProg = nullptr;
	}

public:
	Record* ShaderProg = nullptr;
	Record* ShaderProgE = nullptr;
	Record* ShaderProgI = nullptr;
	Handle* ShaderHandleBackup = nullptr;
	char ShaderName[128] = {};

	static ShaderState* Find(Native* InShader) {
		if (!InShader) return nullptr;
		typename Table::iterator It = States().find(InShader);
		if (It == States().end() || It->second.LastHandle != InShader->ShaderHandle) return nullptr;
		return &It->second;
	}

	static ShaderState* Register(Native* InShader, const char* InName) {
		if (!InShader || !InName || !*InName || !InShader->ShaderHandle) return nullptr;
		ShaderState& State = States()[InShader];
		if (State.Owner && State.LastHandle == InShader->ShaderHandle && !strcmp(State.ShaderName, InName))
			return &State;

		// An address can be reused after the game releases a shader.
		State.ReleasePrograms();
		State.Owner = InShader;
		State.LastHandle = State.ShaderHandleBackup = InShader->ShaderHandle;
		if (strnlen(InName, sizeof(State.ShaderName)) == sizeof(State.ShaderName)) {
			States().erase(InShader);
			return nullptr;
		}
		strcpy_s(State.ShaderName, InName);
		return &State;
	}

	void SetupShader(Handle* InCurrent) {
		Record* Program = ShaderProg;
		if (Player && (ShaderProgE || ShaderProgI)) {
			Record* Override = Player->GetWorldSpace() ? ShaderProgE : ShaderProgI;
			if (Override) Program = Override;
		}
		Owner->ShaderHandle = LastHandle = Program ? Program->ShaderHandle : ShaderHandleBackup;
		if (Program && InCurrent != LastHandle) Program->SetCT();
	}

	void DisposeShader() {
		Owner->ShaderHandle = LastHandle = ShaderHandleBackup;
		ReleasePrograms();
	}
};

using NiD3DVertexShaderEx = ShaderState<NiD3DVertexShader, ShaderRecordVertex, IDirect3DVertexShader9>;
using NiD3DPixelShaderEx = ShaderState<NiD3DPixelShader, ShaderRecordPixel, IDirect3DPixelShader9>;
