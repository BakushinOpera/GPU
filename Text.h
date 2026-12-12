#pragma once
#include "SceneTypes.h"
#include "Mesh.h"
#include "Window.h"
#include "PSOManager.h"

struct TextInstance {
	Vec4 screenRect;
	Vec4 uvRect;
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
