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
		// calculate level of detail
		int LODs = 1; 
		int m = (std::max)(width, height);
		while (m > 1) { m >>= 1;LODs++; }

		std::vector<std::vector<unsigned char>> levels(LODs);
		std::vector<int> ws(LODs), hs(LODs);
		ws[0] = width; hs[0] = height;
		levels[0].assign((unsigned char*)data, (unsigned char*)data + width * height * 4);
		for (int i = 1;i < LODs;i++) {
			ws[i] = (std::max)(1, ws[i - 1] / 2);
			hs[i] = (std::max)(1, hs[i - 1] / 2);
			downsample(levels[i - 1].data(), ws[i - 1], hs[i - 1], levels[i], ws[i], hs[i]);
		}
		
		D3D12_HEAP_PROPERTIES heapDesc = {};
		heapDesc.Type = D3D12_HEAP_TYPE_DEFAULT;

		D3D12_RESOURCE_DESC textureDesc = {};
		textureDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		textureDesc.Width = width;
		textureDesc.Height = height;
		textureDesc.DepthOrArraySize = 1;
		textureDesc.MipLevels = LODs;
		textureDesc.Format = format;
		textureDesc.SampleDesc.Count = 1;
		textureDesc.SampleDesc.Quality = 0;
		textureDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
		textureDesc.Flags = D3D12_RESOURCE_FLAG_NONE;

		core->device->CreateCommittedResource(&heapDesc, D3D12_HEAP_FLAG_NONE, &textureDesc,
			D3D12_RESOURCE_STATE_COPY_DEST, NULL, IID_PPV_ARGS(&tex));
		
		D3D12_RESOURCE_DESC desc = tex->GetDesc();
		unsigned long long size;
		// get footprints from all layers.
		std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> footprints(LODs);
		core->device->GetCopyableFootprints(&desc, 0, LODs, 0, footprints.data(), NULL, NULL, &size);

		std::vector<unsigned char> uploadData(size, 0);
		for (int i = 0;i < LODs;i++) {
			unsigned int rowBytes = ws[i] * 4;
			for (int row = 0;row < hs[i];row++) {
				unsigned char* dst = uploadData.data() + footprints[i].Offset + row * footprints[i].Footprint.RowPitch;
				const unsigned char* src = levels[i].data() + row * rowBytes;
				memcpy(dst, src, rowBytes);
			}
		}
		core->uploadTextureMips(tex, uploadData.data(), size, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, footprints.data(), LODs);

		D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = core->srvHeap.getNextCPUHandle();

		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
		srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srvDesc.Format = format;
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = LODs;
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
	static void downsample(const unsigned char* src, int sw, int sh, std::vector<unsigned char>& dst, int dw, int dh) {
		dst.resize(dw * dh * 4);
		for (int y = 0;y < dh;y++) {
			for (int x = 0;x < dw;x++) {
				int x0 = min(x * 2, sw - 1), x1 = min(x * 2 + 1, sw - 1);
				int y0 = min(y * 2, sh - 1), y1 = min(y * 2 + 1, sh - 1);
				for (int c = 0;c < 4;c++) {
					int sum = src[(y0 * sw + x0) * 4 + c] + src[(y0 * sw + x1) * 4 + c]
							+ src[(y1 * sw + x0) * 4 + c] + src[(y1 * sw + x1) * 4 + c];
					dst[(y * dw + x) * 4 + c] = (unsigned char)((sum + 2) / 4);
				}
			}
		}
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