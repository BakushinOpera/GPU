#pragma once
#include "SceneTypes.h"
#include "Mesh.h"
#include "PSOManager.h"

class Skybox {
public:
	Cube cube;
	std::vector<std::string> path;
	std::vector<int> meshStart;

	void load(Core* core, TextureManager* tm, Table& table) {
		int i = 0;
		for (auto& p : table["Skybox"]) {
			path.push_back(std::get<std::string>(p));
			tm->load(core, path[i]);
			D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = core->srvHeap.getNextCPUHandle();
			D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
			srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
			srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
			srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
			srvDesc.Texture2D.MipLevels = 1;
			core->device->CreateShaderResourceView(tm->get(path[i])->tex, &srvDesc, srvHandle);
			meshStart.push_back(core->srvHeap.used - 1);
			i++;
		}

		cube.init(core);
	}
	void draw(Core* core, PSOManager& psos, Shaders* s, Matrix* vp, int currentSky) {
		s->updateConstantBuffers("VP", vp);
		s->apply(core);
		psos.bind(core, "Skybox");
		s->updateTexturePS(core, "tex", meshStart[currentSky]);
		cube.mesh.draw(core);
	}
};
class Water {
public:
	Vec3 pos;
	float scale;
	Plane plane;
	std::vector<std::string> skyPath;
	std::string waterPath;
	std::vector<int> meshStart;
	int level = 1;

	void load(Core* core, TextureManager* tm, Table& table) {
		waterPath = std::get<object>(table["Water"][0]).meshPath;
		pos = std::get<object>(table["Water"][0]).pos;
		scale = std::get<object>(table["Water"][0]).scale;
		level = std::get<object>(table["Water"][0]).level;

		tm->load(core, waterPath, DXGI_FORMAT_R8G8B8A8_UNORM);

		int i = 0;
		for (auto& p : table["Skybox"]) {
			D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = core->srvHeap.getNextCPUHandle();
			D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
			srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
			srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
			srvDesc.Texture2D.MipLevels = -1;
			core->device->CreateShaderResourceView(tm->get(waterPath)->tex, &srvDesc, srvHandle);
			meshStart.push_back(core->srvHeap.used - 1);

			skyPath.push_back(std::get<std::string>(p));
			tm->load(core, skyPath[i]); 
			srvHandle = core->srvHeap.getNextCPUHandle();
			srvDesc = {};
			srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
			srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
			srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
			srvDesc.Texture2D.MipLevels = 1;
			core->device->CreateShaderResourceView(tm->get(skyPath[i])->tex, &srvDesc, srvHandle);
			i++;
		}

		plane.init(core);
	}
	void draw(Core* core, PSOManager& psos, Shaders* s, void* vp, float* time, void* camPos, int currentSky) {
		Vec3 c = *(Vec3*)camPos;
		Matrix w = Matrix::Translation(Vec3(c.x, pos.y, c.z)) * Matrix::scaling(scale);
		s->updateConstantBuffers("VP", vp);
		s->updateConstantBuffers("W", &w);
		s->updateConstantBuffers("camPos", camPos);
		s->updateConstantBuffers("time", time);
		s->apply(core);
		psos.bind(core, "Water");
		s->updateTexturePS(core, "waterNormal", meshStart[currentSky]);

		plane.mesh.draw(core);
	}
};
class Ground {
public:
	Plane plane;
	std::vector<object> list;
	void load(Core* core, Table& table) {
		for (auto& v : table["Ground"]) {
			list.push_back(std::get<object>(v));
		}
		plane.init(core);
	}
	void draw(Core* core, PSOManager& psos, Shaders* s, void* vp, Light* light, int level) {
		for (auto& g : list) {
			if (g.level != level) continue;
			Matrix w = Matrix::Translation(g.pos) * Matrix::scaling(g.scale / 30.0f);
			s->updateConstantBuffers("VP", vp);
			s->updateConstantBuffers("W", &w);
			s->updateConstantBuffers("lightDir", &light->lightDir);
			s->updateConstantBuffers("lightColour", &light->lightColour);
			s->updateConstantBuffers("plightPos", &light->plightPos);
			s->updateConstantBuffers("plightCol", &light->plightCol);
			s->apply(core);
			psos.bind(core, "Ground");
			plane.mesh.draw(core);
		}
	}
};
