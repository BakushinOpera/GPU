#pragma once
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <iostream>
#include "Core.h"
class Texture {
public:
	int width = 0;
	int height = 0;
	int channels = 0;
	DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	ID3D12Resource* tex;
	int heapOffset;

	void init(Core* core, int width, int height, int channels, void* data) {
		D3D12_HEAP_PROPERTIES heapDesc;
		memset(&heapDesc, 0, sizeof(D3D12_HEAP_PROPERTIES));
		heapDesc.Type = D3D12_HEAP_TYPE_DEFAULT;

		D3D12_RESOURCE_DESC textureDesc;
		memset(&textureDesc, 0, sizeof(D3D12_RESOURCE_DESC));
		textureDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		textureDesc.Width = width;
		textureDesc.Height = height;
		textureDesc.DepthOrArraySize = 1;
		textureDesc.MipLevels = 1;
		textureDesc.Format = format;
		textureDesc.SampleDesc.Count = 1;
		textureDesc.SampleDesc.Quality = 0;
		textureDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
		textureDesc.Flags = D3D12_RESOURCE_FLAG_NONE;

		core->device->CreateCommittedResource(&heapDesc, D3D12_HEAP_FLAG_NONE, &textureDesc,
			D3D12_RESOURCE_STATE_COPY_DEST, NULL, IID_PPV_ARGS(&tex));
		D3D12_RESOURCE_DESC desc = tex->GetDesc();
		unsigned long long size;
		D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint;
		core->device->GetCopyableFootprints(&desc, 0, 1, 0, &footprint, NULL, NULL, &size);

		//unsigned int alignedWidth = ((width * channels) + 255) & ~255;
		//core->uploadResource(tex, data, alignedWidth * height,
		//	D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, &footprint);

		std::vector<unsigned char> uploadData(size, 0);
		unsigned int bytesPerPixel = 4;
		unsigned int rowBytesToCopy = width * bytesPerPixel;
		for (unsigned int i = 0;i < height;i++) {
			void* destPtr = uploadData.data() + i * footprint.Footprint.RowPitch;
			const void* srcPtr = reinterpret_cast<const unsigned char*>(data) + i * rowBytesToCopy;
			memcpy(destPtr, srcPtr, rowBytesToCopy);
		}
		core->uploadResource(tex, uploadData.data(), size, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, &footprint);

		D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = core->srvHeap.getNextCPUHandle();

		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
		srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srvDesc.Format = format;
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = 1;
		core->device->CreateShaderResourceView(tex, &srvDesc, srvHandle);

		heapOffset = core->srvHeap.used - 1;
	}
	void read(Core* core, std::string filename) {
		unsigned char* texels = stbi_load(filename.c_str(), &width, &height, &channels, 4);
		if (!texels) {
			MessageBoxA(NULL, stbi_failure_reason(), "failed to load file", 0);
			exit(0);
		}
		init(core, width, height, 4, texels);
		stbi_image_free(texels);
	}
};
class TextureManager {
public:
	std::map<std::string, Texture> textures;
	void load(Core* core, std::string name, DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB) {
		if (textures.find(name) != textures.end()) return;
		Texture t;
		t.format = format;
		t.read(core, name);
		textures.insert({ name, t });
	}
	int find(std::string filename) {
		if (textures.find(filename) != textures.end()) return textures[filename].heapOffset;
		return 0;
	}
	Texture* get(std::string filename) {
		return &textures[filename];
	}
};