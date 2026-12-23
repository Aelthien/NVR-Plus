#pragma once

class ReloadedPass {
	IDirect3DDevice9* Device;
	DWORD Planes;
	bool Previous;
public:
	explicit ReloadedPass(IDirect3DDevice9* InDevice) : Device(InDevice), Planes(0), Previous(RenderManager::InReloadedPass) {
		RenderManager::InReloadedPass = true;
		if (SUCCEEDED(Device->GetRenderState(D3DRS_CLIPPLANEENABLE, &Planes)) && Planes)
			Device->SetRenderState(D3DRS_CLIPPLANEENABLE, 0);
	}
	~ReloadedPass() {
		if (Planes) Device->SetRenderState(D3DRS_CLIPPLANEENABLE, Planes);
		RenderManager::InReloadedPass = Previous;
	}
};
