#pragma once
#include "Core.h"

// small program run in parallel on the GPU
// always have a pair of VS and PS
// VS output struct must match PS input struct
class Shaders {
public:
	ID3DBlob* vertexShader; // transform to clip space, outputs position and attributes to interpolate
	ID3DBlob* pixelShader;  // calculate colour for every covered pixel with consuming interpolated attributes
	std::string vertexShaderStr;
	std::string pixelShaderStr;

	ID3DBlob* status;
	HRESULT hr;
	std::vector<ConstantBuffer> vsConstantBuffers, psConstantBuffers;
	std::map<std::string, int> textureBindPoints;

	void init(Core* core, std::string vs, std::string ps) {
		vertexShaderStr = Read("Shaders/" + vs + ".txt");
		VS_compiler();
		reflect(core, vertexShader, vsConstantBuffers);
		pixelShaderStr = Read("Shaders/" + ps + ".txt");
		PS_compiler();
		reflect(core, pixelShader, psConstantBuffers);
	}
	std::string Read(std::string filename) {
		std::ifstream file(filename);
		std::stringstream buffer;
		buffer << file.rdbuf();
		return buffer.str();
	}
	void VS_compiler() {
		hr = D3DCompile(vertexShaderStr.c_str(), strlen(vertexShaderStr.c_str()), NULL,
			NULL, NULL, "VS", "vs_5_0", 0, 0, &vertexShader, &status);
		if (FAILED(hr)) {
			MessageBoxA(NULL, (char*)status->GetBufferPointer(), "Vertex shader compilation failed", 0);
			exit(0);
		}
	}
	void PS_compiler() {
		hr = D3DCompile(pixelShaderStr.c_str(), strlen(pixelShaderStr.c_str()), NULL, NULL,
			NULL, "PS", "ps_5_0", 0, 0, &pixelShader, &status);
		if (FAILED(hr)) {
			MessageBoxA(NULL, (char*)status->GetBufferPointer(), "Shader compilation failed", 0);
			exit(0);
		}
	}
	// reads cbuffer names, variable names, offsets and sizes from the compiled blob
	// removes the need for hand-written CPU structs and manual padding
	void reflect(Core* core, ID3DBlob* shader, std::vector<ConstantBuffer>& targetBuffers);
	void apply(Core* core) {
		for (int i = 0; i < vsConstantBuffers.size(); i++) {
			core->getCommandList()->SetGraphicsRootConstantBufferView(0, vsConstantBuffers[i].getGPUAddress());
			vsConstantBuffers[i].next();
		}
		for (int i = 0; i < psConstantBuffers.size(); i++) {
			core->getCommandList()->SetGraphicsRootConstantBufferView(1, psConstantBuffers[i].getGPUAddress());
			psConstantBuffers[i].next();
		}
	}
	void updateConstantBuffers(std::string variablename, void* data) {
		for (int i = 0; i < vsConstantBuffers.size(); i++) {
			if (vsConstantBuffers[i].constantBufferData.find(variablename) != vsConstantBuffers[i].constantBufferData.end())
				vsConstantBuffers[i].update(variablename, data);
		}
		for (int i = 0; i < psConstantBuffers.size(); i++) {
			if (psConstantBuffers[i].constantBufferData.find(variablename) != psConstantBuffers[i].constantBufferData.end())
				psConstantBuffers[i].update(variablename, data);
		}
	}
	void updateTexturePS(Core* core, std::string name, int heapOffset) {
		UINT bindPoint = textureBindPoints[name];
		D3D12_GPU_DESCRIPTOR_HANDLE handle = core->srvHeap.gpuHandle;
		handle.ptr = handle.ptr + (UINT64)(heapOffset - bindPoint) * (UINT64)core->srvHeap.incrementSize;
		core->getCommandList()->SetGraphicsRootDescriptorTable(2, handle);
	}
};
// compile each shader once, reuse by name
class ShadersManager {
public:
	std::map<std::string, Shaders> shaders;

	// name = shadername
	void load(Core* core, std::string vs, std::string ps, std::string name) {
		if (shaders.find(name) != shaders.end())
			return;
		Shaders s;
		s.init(core, vs, ps);
		shaders.insert({ name, s });
	}
	Shaders& get(std::string name) {
		if (shaders.find(name) == shaders.end()) exit(0);
		return shaders[name];
	}
};
