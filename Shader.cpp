#include "Shader.h"

// Shaders class
void Shaders::reflect(Core* core, ID3DBlob* shader, std::vector<ConstantBuffer>& targetBuffers) {
	ID3D12ShaderReflection* reflection;
	D3DReflect(shader->GetBufferPointer(), shader->GetBufferSize(), IID_PPV_ARGS(&reflection));
	D3D12_SHADER_DESC desc;
	reflection->GetDesc(&desc);

	for (int i = 0;i < desc.ConstantBuffers;i++) {
		ConstantBuffer buffer;
		ID3D12ShaderReflectionConstantBuffer* constantBuffer = reflection->GetConstantBufferByIndex(i);
		D3D12_SHADER_BUFFER_DESC cbDesc;
		constantBuffer->GetDesc(&cbDesc);
		buffer.cbuffname = cbDesc.Name;
		for (int j = 0;j < cbDesc.Variables;j++) {
			ID3D12ShaderReflectionVariable* var = constantBuffer->GetVariableByIndex(j);
			D3D12_SHADER_VARIABLE_DESC vDesc;
			var->GetDesc(&vDesc);
			ConstantBufferVariable bufferVariable;
			// offsets are decided by the HLSL compiler (16-byte packing)
			bufferVariable.offset = vDesc.StartOffset;
			bufferVariable.size = vDesc.Size;
			buffer.constantBufferData.insert({ vDesc.Name, bufferVariable });
		}
		buffer.init(core, cbDesc.Size);
		targetBuffers.push_back(buffer);
	}
	for (int i = 0; i < desc.BoundResources; i++) {
		D3D12_SHADER_INPUT_BIND_DESC bindDesc;
		reflection->GetResourceBindingDesc(i, &bindDesc);
		if (bindDesc.Type == D3D_SIT_TEXTURE) {
			textureBindPoints.insert({ bindDesc.Name, bindDesc.BindPoint });
		}
	}
	reflection->Release();
}
