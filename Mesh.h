#pragma once
#include "Math.h"
#include <d3d12.h>
#include "Core.h"
#include "GEMLoader.h"
#include "Shader.h"
#include "Texture.h"
#include "Box.h"
#include <variant>

struct STATIC_VERTEX {
	Vec3 pos;
	Vec3 normal;
	Vec4 tangent;
	float tu;
	float tv;
};
struct Light {
	Vec3 lightDir, lightColour;
	Light() :lightDir(Vec3(1, 2, 0.5)), lightColour(Vec3(0.6, 0.6, 0.6)) {
		lightDir = lightDir.normalize();
	}
};

struct object {
	std::string name;
	std::string meshPath;
	Vec3 pos;
	float scale;
	bool autoCollide, visible = true;
	Vec3 sizeWHL;
	float wave = 0;
	Box worldBox;
};
struct triggerAction {
	std::string type;
	std::string param;
};
struct trigger {
	std::string name;
	Box worldBox;
	bool isTrigger = false;
	std::vector<triggerAction> actions;
};

using Variance = std::variant<std::string, object, trigger>;
using Table = std::map<std::string, std::vector<Variance>>;

// update layout for shader
class VertexLayoutCache {
public:
	static const D3D12_INPUT_LAYOUT_DESC& getLayout() {
		static const D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
			D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		};
		static const D3D12_INPUT_LAYOUT_DESC desc = { inputLayout, 4 };
		return desc;
	}
	static const D3D12_INPUT_LAYOUT_DESC& getStaticLayout() {
		static const D3D12_INPUT_ELEMENT_DESC inputLayoutStatic[] = {
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
			D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },

			{ "WORLD",0,DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0,
			D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
			{ "WORLD",1,DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16,
			D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
			{ "WORLD",2,DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32,
			D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
			{ "WORLD",3,DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48,
			D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
			{ "WAVE",0,DXGI_FORMAT_R32_FLOAT, 1, 64,
			D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
		};
		static const D3D12_INPUT_LAYOUT_DESC desc = { inputLayoutStatic, 9 };
		return desc;
	}
	static const D3D12_INPUT_LAYOUT_DESC& getTextLayout() {
		static const D3D12_INPUT_ELEMENT_DESC inputLayoutText[] = {
			// slot 0
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
			D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },

			// slot 1, different per instance
			{ "SCREENRECT",0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0,
			D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA,1 },
			{ "UVRECT",0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16,
			D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA,1 }
		};
		static const D3D12_INPUT_LAYOUT_DESC desc = { inputLayoutText, 6 };
		return desc;
	}
};

class InstanceBuffer {
public:
	ID3D12Resource* instantBuffers[2];
	unsigned char* buffer[2];
	unsigned int bytesPerIns;
	unsigned int maxInstances;

	void init(Core* core, unsigned int _bytesPerIns, unsigned int _maxInstances) {
		bytesPerIns = _bytesPerIns;
		maxInstances = _maxInstances;

		D3D12_HEAP_PROPERTIES heapprops = {};
		heapprops.Type = D3D12_HEAP_TYPE_UPLOAD;
		heapprops.CreationNodeMask = 1;
		heapprops.VisibleNodeMask = 1;

		D3D12_RESOURCE_DESC desc = {};
		desc.Width = bytesPerIns * maxInstances;
		desc.Height = 1;
		desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
		desc.DepthOrArraySize = 1;
		desc.MipLevels = 1;
		desc.SampleDesc.Count = 1;
		desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

		for (int i = 0;i < 2;i++) {
			core->device->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &desc,
				D3D12_RESOURCE_STATE_GENERIC_READ, NULL, IID_PPV_ARGS(&instantBuffers[i]));
			instantBuffers[i]->Map(0, NULL, (void**)&buffer[i]);
		}
	}
	D3D12_VERTEX_BUFFER_VIEW update(Core* core, const void* data, unsigned int count) {
		int index = core->frameIndex();
		memcpy(buffer[index], data, count * bytesPerIns);
		D3D12_VERTEX_BUFFER_VIEW view;
		view.BufferLocation = instantBuffers[index]->GetGPUVirtualAddress();
		view.StrideInBytes = bytesPerIns;
		view.SizeInBytes = count * bytesPerIns;
		return view;
	}
};

struct ModelInstance {
	Matrix w;
	float wave;
};
struct TextInstance {
	Vec4 screenRect;
	Vec4 uvRect;
};
class Mesh {
public:
	ID3D12Resource* vertexBuffer;
	ID3D12Resource* indexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vbView;
	D3D12_INDEX_BUFFER_VIEW ibView;
	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc;
	unsigned int numMeshIndices;

	void init(Core* core, void* vertices, int vertexSizeInBytes, int numVertices,
		unsigned int* indices, int numIndices) {
		D3D12_RESOURCE_DESC ibDesc;
		memset(&ibDesc, 0, sizeof(D3D12_RESOURCE_DESC));
		ibDesc.Width = numIndices * sizeof(unsigned int);
		ibDesc.Height = 1;
		ibDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
		ibDesc.DepthOrArraySize = 1;
		ibDesc.MipLevels = 1;
		ibDesc.SampleDesc.Count = 1;
		ibDesc.SampleDesc.Quality = 0;
		ibDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

		// specify vertex buffer will be in GPU memory heap
		D3D12_HEAP_PROPERTIES heapprops = {};
		heapprops.Type = D3D12_HEAP_TYPE_DEFAULT;
		heapprops.CreationNodeMask = 1;
		heapprops.VisibleNodeMask = 1;
		D3D12_RESOURCE_DESC vbDesc = {};

		// create vertex buffer on heap
		vbDesc.Width = numVertices * vertexSizeInBytes;
		vbDesc.Height = 1;
		vbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
		vbDesc.DepthOrArraySize = 1;
		vbDesc.MipLevels = 1;
		vbDesc.SampleDesc.Count = 1;
		vbDesc.SampleDesc.Quality = 0;
		vbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
		// allocate memory
		core->device->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &vbDesc,
			D3D12_RESOURCE_STATE_COMMON, NULL, IID_PPV_ARGS(&vertexBuffer));
		// copy vertices
		core->uploadResource(vertexBuffer, vertices, numVertices * vertexSizeInBytes,
			D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
		// fill in view
		vbView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
		vbView.StrideInBytes = vertexSizeInBytes; //sizeof(PRIM_VERTEX)
		vbView.SizeInBytes = numVertices * vertexSizeInBytes; // total size of the buffer

		core->device->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &ibDesc,
			D3D12_RESOURCE_STATE_COMMON, NULL, IID_PPV_ARGS(&indexBuffer));

		core->uploadResource(indexBuffer, indices, numIndices * sizeof(unsigned int),
			D3D12_RESOURCE_STATE_INDEX_BUFFER);

		ibView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
		ibView.Format = DXGI_FORMAT_R32_UINT;
		ibView.SizeInBytes = numIndices * sizeof(unsigned int);

		numMeshIndices = numIndices;
	}
	void init(Core* core, std::vector<STATIC_VERTEX> vertices, std::vector<unsigned int> indices) {
		init(core, &vertices[0], sizeof(STATIC_VERTEX), vertices.size(), &indices[0], indices.size());
		inputLayoutDesc = VertexLayoutCache::getStaticLayout();
	}
	void draw(Core* core) {
		core->getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		core->getCommandList()->IASetVertexBuffers(0, 1, &vbView);
		core->getCommandList()->IASetIndexBuffer(&ibView);
		core->getCommandList()->DrawIndexedInstanced(numMeshIndices, 1, 0, 0, 0);
	}
	void drawInstanced(Core* core, const D3D12_VERTEX_BUFFER_VIEW& instanceView, unsigned int instanceCount) {
		D3D12_VERTEX_BUFFER_VIEW views[2] = { vbView, instanceView };
		core->getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		core->getCommandList()->IASetVertexBuffers(0, 2, views);
		core->getCommandList()->IASetIndexBuffer(&ibView);
		core->getCommandList()->DrawIndexedInstanced(numMeshIndices, instanceCount, 0, 0, 0);
	}
};
class StaticMesh {
public:
	std::vector<Mesh*> meshes;
	std::vector<int> meshStart;
	Box localBox;

	// instancing
	InstanceBuffer instances;
	std::vector<ModelInstance> pending;

	// load meshes into vector
	void load(Core* core, std::string filename, TextureManager* tm) {
		GEMLoader::GEMModelLoader loader;
		std::vector<GEMLoader::GEMMesh> gemmeshes;
		loader.load(filename, gemmeshes);
		Vec3 vmin = { FLT_MAX,FLT_MAX,FLT_MAX }, vmax = { -FLT_MAX,-FLT_MAX,-FLT_MAX };
		for (int i = 0; i < gemmeshes.size(); i++) {
			Mesh* mesh = new Mesh();
			std::vector<STATIC_VERTEX> vertices;
			for (int j = 0; j < gemmeshes[i].verticesStatic.size(); j++) {
				STATIC_VERTEX v;
				memcpy(&v, &gemmeshes[i].verticesStatic[j], sizeof(STATIC_VERTEX));
				vertices.push_back(v);

				vmin.x = std::min<float>(vmin.x, v.pos.x);
				vmin.y = std::min<float>(vmin.y, v.pos.y);
				vmin.z = std::min<float>(vmin.z, v.pos.z);
				vmax.x = std::max<float>(vmax.x, v.pos.x);
				vmax.y = std::max<float>(vmax.y, v.pos.y);
				vmax.z = std::max<float>(vmax.z, v.pos.z);
			}
			//textureFilenames.push_back(gemmeshes[i].material.find("albedo").getValue());
			tm->load(core, gemmeshes[i].material.find("albedo").getValue());
			//textureFilenames.push_back(gemmeshes[i].material.find("nh").getValue());
			tm->load(core, gemmeshes[i].material.find("nh").getValue(), DXGI_FORMAT_R8G8B8A8_UNORM);

			D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = core->srvHeap.getNextCPUHandle();
			D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
			srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
			srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
			srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
			srvDesc.Texture2D.MipLevels = 1;
			core->device->CreateShaderResourceView(tm->get(gemmeshes[i].material.find("albedo").getValue())->tex, &srvDesc, srvHandle);
			meshStart.push_back(core->srvHeap.used - 1);

			srvHandle = core->srvHeap.getNextCPUHandle();
			srvDesc = {};
			srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
			srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
			srvDesc.Texture2D.MipLevels = 1;
			core->device->CreateShaderResourceView(tm->get(gemmeshes[i].material.find("nh").getValue())->tex, &srvDesc, srvHandle);

			mesh->init(core, vertices, gemmeshes[i].indices);
			meshes.push_back(mesh);
		}
		localBox.min = vmin;
		localBox.max = vmax;

		instances.init(core, sizeof(ModelInstance), 64);
	}
	void draw(Core* core, PSOManager& psos, Shaders* s, void* vp, TextureManager* tm, Light* light, float* time) {
		if (pending.empty()) return;
		s->updateConstantBuffers("lightDir", &light->lightDir);
		s->updateConstantBuffers("lightColour", &light->lightColour);
		s->updateConstantBuffers("time", time);
		s->updateConstantBuffers("VP", vp);
		s->apply(core);
		psos.bind(core, "StaticModel");
		unsigned int count = (unsigned int)std::min<size_t>(pending.size(), instances.maxInstances);
		D3D12_VERTEX_BUFFER_VIEW view = instances.update(core, pending.data(), count);
		for (int i = 0;i < meshes.size();i++) {
			s->updateTexturePS(core, "tex", meshStart[i]);
			meshes[i]->drawInstanced(core, view, count);
		}
		pending.clear();
	}
};

struct StaticModel {
	StaticMesh* mesh;
	object ob;
};
struct AnimatedModel {
	object ob;
	//...animation things todo
};

class ModelManager {
public:
	std::map<std::string, StaticMesh> meshes;
	//std::map<std::string, AnimatedMesh> meshes;
	std::vector<StaticModel> staticModels;
	//std::vector<AnimatedModel> animatedModels;

	void load(Core* core, TextureManager* tm, std::string meshName, StaticModel& sm) {
		if (meshes.find(meshName) != meshes.end()) {
			auto it = meshes.find(meshName);
			sm.mesh = &it->second;
		}
		else {
			StaticMesh m;
			m.load(core, meshName, tm);
			auto it = meshes.insert({ meshName, m });
			sm.mesh = &it.first->second;
		}
		if (sm.ob.autoCollide == true) {
			sm.ob.worldBox.min = sm.mesh->localBox.min * sm.ob.scale + sm.ob.pos;
			sm.ob.worldBox.max = sm.mesh->localBox.max * sm.ob.scale + sm.ob.pos;
		}
		else {
			// min = (x-w/2, y, z-l/2), max = (x+w/2, y+h, z+l/2)
			sm.ob.worldBox.min = Box::buildWorldBox(sm.ob.pos, sm.ob.sizeWHL).min;
			sm.ob.worldBox.max = Box::buildWorldBox(sm.ob.pos, sm.ob.sizeWHL).max;
		}
		
		staticModels.push_back(sm);
	}
	void build(Core* core, TextureManager* tm, Table& table) {
		for (auto& v: table["StaticModels"]) {
			object& ob = std::get<object>(v);
			StaticModel sm;
			sm.ob = ob;
			load(core, tm, ob.meshPath, sm);
		}
		//for (auto& v : table["AnimatedModels"]) {
		//	object& ob = std::get<object>(v);
		//	StaticModel sm;
		//	sm.ob = ob;
		//	load(core, tm, ob.meshPath, sm);
		//}
	}
	void add(){
		for (int i = 0;i < staticModels.size();i++) {
			if (!staticModels[i].ob.visible) continue;
			
			Matrix w = w.identity().scaling(staticModels[i].ob.scale);
			Matrix t = t.Translation(staticModels[i].ob.pos);
			w = t.mul(w);
			staticModels[i].mesh->pending.push_back({ w, staticModels[i].ob.wave });
		}
	}
	void draw(Core* core, PSOManager& psos, Shaders* s, void* vp, TextureManager* tm, Light* light, float* time) {
		add();
		for (auto& v : meshes) {
			v.second.draw(core, psos, s, vp, tm, light, time);
		}
	}
	bool collides(const Box& b) {
		for (int i = 0;i < staticModels.size();i++) {
			// a hidden model has no collision
			if (!staticModels[i].ob.visible) continue;

			if (Box::Overlap(b, staticModels[i].ob.worldBox))
				return true;
		}
		return false;
	}
};

class Text {
public:
	std::string path;
	Mesh mesh;
	int meshStart;
	InstanceBuffer instances;
	std::vector<TextInstance> pending; //characters collected in this frame

	int first = 32, cols = 15, rows = 8;
	float sw, sh, StartX;

	void load(Core* core, TextureManager* tm, Table& table) {
		path = std::get<std::string>(table["Font"][0]);
		tm->load(core, path);
		std::vector<STATIC_VERTEX> vertices;
		Vec3 topleft = Vec3(0.0f, 0.0f, 0.0f);
		Vec3 topright = Vec3(1.0f, 0.0f, 0.0f);
		Vec3 bottomleft = Vec3(0.0f, 1.0f, 0.0f);
		Vec3 bottomright = Vec3(1.0f, 1.0f, 0.0f);

		vertices.push_back(addVertex(topleft, Vec3(0.0f, 0.0f, -1.0f), 0.0f, 0.0f));
		vertices.push_back(addVertex(topright, Vec3(0.0f, 0.0f, -1.0f), 1.0f, 0.0f));
		vertices.push_back(addVertex(bottomleft, Vec3(0.0f, 0.0f, -1.0f), 0.0f, 1.0f));
		vertices.push_back(addVertex(bottomright, Vec3(0.0f, 0.0f, -1.0f), 1.0f, 1.0f));

		std::vector<unsigned int> indices;
		indices.push_back(0); indices.push_back(1); indices.push_back(2);
		indices.push_back(1); indices.push_back(3); indices.push_back(2);

		D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = core->srvHeap.getNextCPUHandle();
		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
		srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = 1;
		core->device->CreateShaderResourceView(tm->get(path)->tex, &srvDesc, srvHandle);
		meshStart = core->srvHeap.used - 1;

		mesh.init(core, vertices, indices);

		sw = (float)tm->get(path)->width / cols;
		sh = (float)tm->get(path)->height / rows;
		instances.init(core, sizeof(TextInstance), 1024);
	}
	void add(Window& win, const std::string& str, float x, float y) {
		StartX = x;
		for (char c : str) {
			int idx = c - first;
			if (idx >= 0 && idx < cols * rows) {
				int col = idx % cols, row = idx / cols;
				TextInstance inst;
				inst.uvRect = Vec4((float)col / cols, (float)row / rows, (float)1 / cols, (float)1 / rows);
				float ndcX = x / win.width * 2 - 1;
				float ndcY = 1 - y / win.height * 2;
				inst.screenRect = Vec4(ndcX, ndcY, (float)sw / win.width * 2, (float)sh / win.height * 2);
				pending.push_back(inst);
			}
			if (x + sw + 20 > win.width) {
				x = StartX;
				y += sh;
			}
			else x += sw;
		}
	}
	void draw(Core* core, PSOManager& psos, Shaders* s) {
		if (pending.empty()) return;
		unsigned int count = (unsigned int)std::min<size_t>(pending.size(), instances.maxInstances);
		D3D12_VERTEX_BUFFER_VIEW view = instances.update(core, pending.data(), count);
		psos.bind(core, "Text");
		s->updateTexturePS(core, "tex", meshStart);
		mesh.drawInstanced(core, view, count);
		pending.clear();
	}

	STATIC_VERTEX addVertex(Vec3 p, Vec3 n, float tu, float tv) {
		STATIC_VERTEX v;
		v.pos = p;
		v.normal = n;
		v.tangent = Vec4(0, 0, 0, 1.0f); // For now
		v.tu = tu;
		v.tv = tv;
		return v;
	}
};

class Plane {
public:
	Mesh mesh;
	void init(Core* core){
		std::vector<STATIC_VERTEX> vertices;
		vertices.push_back(addVertex(Vec3(-15, 0, -15), Vec3(0, 1, 0), 0, 0));
		vertices.push_back(addVertex(Vec3(15, 0, -15), Vec3(0, 1, 0), 1, 0));
		vertices.push_back(addVertex(Vec3(-15, 0, 15), Vec3(0, 1, 0), 0, 1));
		vertices.push_back(addVertex(Vec3(15, 0, 15), Vec3(0, 1, 0), 1, 1));
		std::vector<unsigned int> indices;
		indices.push_back(2); indices.push_back(1); indices.push_back(0);
		indices.push_back(1); indices.push_back(2); indices.push_back(3);
		mesh.init(core, vertices, indices);
	}
	// hepler function for plane
	STATIC_VERTEX addVertex(Vec3 p, Vec3 n, float tu, float tv) {
		STATIC_VERTEX v;
		v.pos = p;
		v.normal = n;
		v.tangent = Vec4(0, 0, 0, 1.0f); // For now
		v.tu = tu;
		v.tv = tv;
		return v;
	}
};
class Cube {
public:
	Mesh mesh;
	void init(Core* core) {
		std::vector<STATIC_VERTEX> vertices;
		Vec3 p0 = Vec3(-1.0f, -1.0f, -1.0f);
		Vec3 p1 = Vec3(1.0f, -1.0f, -1.0f);
		Vec3 p2 = Vec3(1.0f, 1.0f, -1.0f);
		Vec3 p3 = Vec3(-1.0f, 1.0f, -1.0f);
		Vec3 p4 = Vec3(-1.0f, -1.0f, 1.0f);
		Vec3 p5 = Vec3(1.0f, -1.0f, 1.0f);
		Vec3 p6 = Vec3(1.0f, 1.0f, 1.0f);
		Vec3 p7 = Vec3(-1.0f, 1.0f, 1.0f);

		vertices.push_back(addVertex(p0, Vec3(0.0f, 0.0f, -1.0f), 0.0f, 1.0f));
		vertices.push_back(addVertex(p1, Vec3(0.0f, 0.0f, -1.0f), 1.0f, 1.0f));
		vertices.push_back(addVertex(p2, Vec3(0.0f, 0.0f, -1.0f), 1.0f, 0.0f));
		vertices.push_back(addVertex(p3, Vec3(0.0f, 0.0f, -1.0f), 0.0f, 0.0f));

		vertices.push_back(addVertex(p5, Vec3(0.0f, 0.0f, 1.0f), 0.0f, 1.0f));
		vertices.push_back(addVertex(p4, Vec3(0.0f, 0.0f, 1.0f), 1.0f, 1.0f));
		vertices.push_back(addVertex(p7, Vec3(0.0f, 0.0f, 1.0f), 1.0f, 0.0f));
		vertices.push_back(addVertex(p6, Vec3(0.0f, 0.0f, 1.0f), 0.0f, 0.0f));

		vertices.push_back(addVertex(p4, Vec3(-1.0f, 0.0f, 0.0f), 0.0f, 1.0f));
		vertices.push_back(addVertex(p0, Vec3(-1.0f, 0.0f, 0.0f), 1.0f, 1.0f));
		vertices.push_back(addVertex(p3, Vec3(-1.0f, 0.0f, 0.0f), 1.0f, 0.0f));
		vertices.push_back(addVertex(p7, Vec3(-1.0f, 0.0f, 0.0f), 0.0f, 0.0f));

		vertices.push_back(addVertex(p1, Vec3(1.0f, 0.0f, 0.0f), 0.0f, 1.0f));
		vertices.push_back(addVertex(p5, Vec3(1.0f, 0.0f, 0.0f), 1.0f, 1.0f));
		vertices.push_back(addVertex(p6, Vec3(1.0f, 0.0f, 0.0f), 1.0f, 0.0f));
		vertices.push_back(addVertex(p2, Vec3(1.0f, 0.0f, 0.0f), 0.0f, 0.0f));

		vertices.push_back(addVertex(p3, Vec3(0.0f, 1.0f, 0.0f), 0.0f, 1.0f));
		vertices.push_back(addVertex(p2, Vec3(0.0f, 1.0f, 0.0f), 1.0f, 1.0f));
		vertices.push_back(addVertex(p6, Vec3(0.0f, 1.0f, 0.0f), 1.0f, 0.0f));
		vertices.push_back(addVertex(p7, Vec3(0.0f, 1.0f, 0.0f), 0.0f, 0.0f));

		vertices.push_back(addVertex(p4, Vec3(0.0f, -1.0f, 0.0f), 0.0f, 1.0f));
		vertices.push_back(addVertex(p5, Vec3(0.0f, -1.0f, 0.0f), 1.0f, 1.0f));
		vertices.push_back(addVertex(p1, Vec3(0.0f, -1.0f, 0.0f), 1.0f, 0.0f));
		vertices.push_back(addVertex(p0, Vec3(0.0f, -1.0f, 0.0f), 0.0f, 0.0f));

		std::vector<unsigned int> indices;
		indices.push_back(0); indices.push_back(1); indices.push_back(2);
		indices.push_back(0); indices.push_back(2); indices.push_back(3);
		indices.push_back(4); indices.push_back(5); indices.push_back(6);
		indices.push_back(4); indices.push_back(6); indices.push_back(7);
		indices.push_back(8); indices.push_back(9); indices.push_back(10);
		indices.push_back(8); indices.push_back(10); indices.push_back(11);
		indices.push_back(12); indices.push_back(13); indices.push_back(14);
		indices.push_back(12); indices.push_back(14); indices.push_back(15);
		indices.push_back(16); indices.push_back(17); indices.push_back(18);
		indices.push_back(16); indices.push_back(18); indices.push_back(19);
		indices.push_back(20); indices.push_back(21); indices.push_back(22);
		indices.push_back(20); indices.push_back(22); indices.push_back(23);
		mesh.init(core, vertices, indices);
	}
	STATIC_VERTEX addVertex(Vec3 p, Vec3 n, float tu, float tv) {
		STATIC_VERTEX v;
		v.pos = p;
		v.normal = n;
		v.tangent = Vec4(0, 0, 0, 1.0f); // For now
		v.tu = tu;
		v.tv = tv;
		return v;
	}
};
class CubeWorld {
public:
	std::vector<Cube*> cubes;
	Cube cube;

	void init(Core* core) {
		cube.init(core);
		//for (int i = 0;i < nums;i++) {
		//	Cube* cube = new Cube();
		//	cube->init(core);
		//	cubes.push_back(cube);
		//}
	}
	void draw(Core* core, PSOManager& psos, Shaders* s, void* planeWorld, void* vp) {
		Matrix cubeWorld;
		cubeWorld = cubeWorld.identity();
		s->updateConstantBuffers("W", &cubeWorld);
		s->updateConstantBuffers("VP", vp);
		s->apply(core);
		psos.bind(core, "StaticModel");
		cube.mesh.draw(core);
		cubeWorld = cubeWorld.Translation(5, 0, 0);
		s->updateConstantBuffers("W", &cubeWorld);
		s->updateConstantBuffers("VP", vp);
		s->apply(core);
		psos.bind(core, "StaticModel");
		cube.mesh.draw(core);
	}
};
class Sphere {
public:
	Mesh mesh;
	int rings=1000, segments=1000;
	float radius=1;
	void init(Core* core, Shaders* shader, PSOManager& psos) {
		std::vector<STATIC_VERTEX> vertices;
		std::vector<unsigned int> indices;
		Vec3 normal;
		for (int lat = 0; lat <= rings; lat++) {
			float theta = lat * M_PI / rings;
			float sinTheta = sinf(theta);
			float cosTheta = cosf(theta);
			for (int lon = 0; lon <= segments; lon++) {
				float phi = lon * 2.0f * M_PI / segments;
				float sinPhi = sinf(phi);
				float cosPhi = cosf(phi);
				Vec3 position(radius * sinTheta * cosPhi, radius * cosTheta,
					radius * sinTheta * sinPhi);

				float tu = 1.0f - (float)lon / segments;
				float tv = 1.0f - (float)lat / rings;
				vertices.push_back(addVertex(position, normal, tu, tv));

				normal = position.normalize();
			}
		}
		for (int lat = 0; lat < rings; lat++) {
			for (int lon = 0; lon < segments; lon++) {
				int current = lat * (segments + 1) + lon;
				int next = current + segments + 1;
				indices.push_back(current);
				indices.push_back(next);
				indices.push_back(current + 1);
				indices.push_back(current + 1);
				indices.push_back(next);
				indices.push_back(next + 1);
			}
		}
		mesh.init(core, vertices, indices);
	}
	STATIC_VERTEX addVertex(Vec3 p, Vec3 n, float tu, float tv) {
		STATIC_VERTEX v;
		v.pos = p;
		v.normal = n;
		v.tangent = Vec4(0, 0, 0, 1.0f); // For now
		v.tu = tu;
		v.tv = tv;
		return v;
	}
};