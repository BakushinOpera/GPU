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
struct ANIMATED_VERTEX {
	Vec3 pos;
	Vec3 normal;
	Vec4 tangent;
	float tu;
	float tv;
	unsigned int bonesIDs[4];
	float boneWeights[4];
};
struct Light {
	Vec3 lightDir, lightColour;
	Vec4 plightPos[4], plightCol[4];
	Light() :lightDir(Vec3(1, 2, 0.5)), lightColour(Vec3(0.6, 0.6, 0.6)) {
		lightDir = lightDir.normalize();
		plightPos[0] = Vec4{ 0,4,4,0 };
		plightPos[1] = Vec4{ 0,4,21,0 };
		plightPos[2] = Vec4{ 15,4,37,0 };
		plightPos[3] = Vec4{ 30,4,23,0 };

		plightCol[0] = Vec4{ 20,20,20,0 };
		plightCol[1] = Vec4{ 4,30,10,0 };
		plightCol[2] = Vec4{ 20,4,30,0 };
		plightCol[3] = Vec4{ 3,10,30,0 };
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
	
	float yaw = 0;
	std::string ctrl;
	std::string diaID;
	std::vector<Vec3> path;

	int level = 1;
	int nextLv = 0;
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
	int level = 1;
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
	static const D3D12_INPUT_LAYOUT_DESC& getAnimatedLayout() {
		static const D3D12_INPUT_ELEMENT_DESC inputLayoutAnimated[] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
		D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
		D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
		D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
		D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "BONEIDS", 0, DXGI_FORMAT_R32G32B32A32_UINT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
		D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "BONEWEIGHTS", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
		D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		};

		static const D3D12_INPUT_LAYOUT_DESC desc = { inputLayoutAnimated, 6 };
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
	void init(Core* core, std::vector<ANIMATED_VERTEX> vertices, std::vector<unsigned int> indices) {
		init(core, &vertices[0], sizeof(ANIMATED_VERTEX), vertices.size(), &indices[0], indices.size());
		inputLayoutDesc = VertexLayoutCache::getAnimatedLayout();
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
struct dialogue {
	std::string speaker;
	std::string text;
};
class Dialogue {
public:
	std::unordered_map<std::string, std::vector<dialogue>> diaDatabase;
	std::vector<dialogue> currentLines;
	size_t currentLineIndex = 0;
	bool isPlaying = false;

	Dialogue() {};
	void readDialogues(std::string filename) {
		std::ifstream file(filename);
		std::string line, current;
		while (std::getline(file, line)) {
			if (line.empty()) continue;
			if (line.front() == '[' && line.back() == ']') {
				current = line.substr(1, line.length() - 2);
				diaDatabase[current] = std::vector<dialogue>();
			}
			else {
				size_t pos = line.find('>');
				if (pos != std::string::npos) {
					std::string speaker = line.substr(0, pos);
					std::string text = line.substr(pos + 1);
					diaDatabase[current].push_back({ speaker, text });
				}
			}
		}
	}
	void showDialogue(std::string& id) {
		auto it = diaDatabase.find(id);
		if (it != diaDatabase.end()) {
			currentLines = it->second;
			currentLineIndex = 0;
			isPlaying = true;
		}
	}
	void drawCurrentLine(Window& win, Text* t) {
		if (isPlaying) {
			auto& line = currentLines[currentLineIndex];
			t->add(win, line.speaker, 0, 500);
			t->add(win, line.text, 0, 550);
		}
	}
	void nextLine() {
		if (!isPlaying) return;
		currentLineIndex++;
		if (currentLineIndex >= currentLines.size()) {
			isPlaying = false;
			currentLines.clear();
			currentLineIndex = 0;
		}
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
		v.tangent = Vec4(1, 0, 0, 1.0f);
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