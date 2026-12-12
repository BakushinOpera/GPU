// PSO: immutable pipeline state object, created once at startup
// Root signature must exist before creating PSOs
#include "Core.h"
class PSOManager {
public:
	std::unordered_map<std::string, ID3D12PipelineState*> psos;

	// call after creating shaders and layout
	void createPSO(Core* core, std::string name, ID3DBlob* vs, ID3DBlob* ps, D3D12_INPUT_LAYOUT_DESC layout);
	void createDebugBox(Core* core, std::string name, ID3DBlob* vs, ID3DBlob* ps, D3D12_INPUT_LAYOUT_DESC layout);
	void createTextPSO(Core* core, std::string name, ID3DBlob* vs, ID3DBlob* ps, D3D12_INPUT_LAYOUT_DESC layout);
	void createSkyboxPSO(Core* core, std::string name, ID3DBlob* vs, ID3DBlob* ps, D3D12_INPUT_LAYOUT_DESC layout);
	void createWaterPSO(Core* core, std::string name, ID3DBlob* vs, ID3DBlob* ps, D3D12_INPUT_LAYOUT_DESC layout);
	void bind(Core* core, std::string name) {
		core->getCommandList()->SetPipelineState(psos[name]);
	}
};
#pragma once
