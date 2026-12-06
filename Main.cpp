#define _USE_MATH_DEFINES
#include <windows.h>
#include "Window.h"
#include "Core.h"
#include "Math.h"
#include <time.h>
#include <cmath>
#include "Mesh.h"
#include "Camera.h"
#include "Shader.h"
#include <fstream>
#include <sstream>
#include <string>
#include "Debug.h"
#include <algorithm>

struct PRIM_VERTEX {
	Vec3 position;
	Colour colour;
};

class ScreenSpaceTriangle {
public:
	PRIM_VERTEX vertices[3];
	ID3D12Resource* vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vbView;
	// define layout
	D3D12_INPUT_ELEMENT_DESC inputLayout[2];
	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc;

	void init(Core* core, void* vertices, int vertexSizeInBytes, int numVertices) {
		//specify vertex buffer will be in GPU memory heap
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
	}
	void init(Core* core) {
		vertices[0].position = Vec3(0, 1.0f, 0);
		vertices[0].colour = Colour(0.0f, 1.0f, 0.0f, 1.0f);
		vertices[1].position = Vec3(-1.0f, -1.0f, 0);
		vertices[1].colour = Colour(1.0f, 0.0f, 0.0f, 1.0f);
		vertices[2].position = Vec3(1.0f, -1.0f, 0);
		vertices[2].colour = Colour(0.0f, 0.0f, 1.0f, 1.0f);
		init(core, &vertices[0], sizeof(PRIM_VERTEX), 3);
		// fill in layout (has to match PRIM_VERTEX order)
		inputLayout[0] = { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
		inputLayout[1] = { "COLOUR", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
		inputLayoutDesc.NumElements = 2;
		inputLayoutDesc.pInputElementDescs = inputLayout;
	}
	void draw(Core* core) {
		// specify type of geometry
		core->getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// where the geometry is (the view)
		core->getCommandList()->IASetVertexBuffers(0, 1, &vbView);
		// issue command to draw
		core->getCommandList()->DrawInstanced(3, 1, 0, 0);
	}
};
class ScreenPrimitiveToDraw {
public:
	ScreenSpaceTriangle prim;
	Shaders* shaders;
	std::string name;

	void init(Core* core, PSOManager& psos, Shaders* shader, std::string _name) {
		shaders = shader;
		name = _name;
		prim.init(core);
		psos.createPSO(core, name, shaders->vertexShader, shaders->pixelShader, prim.inputLayoutDesc);
	}

	// every draw must update all its variable before apply
	void draw(Core* core, PSOManager& psos, void* data, void* time) {
		core->beginRenderPass();
		// update() writes a variable into the current slot
		shaders->updateConstantBuffers("lights", data);
		shaders->updateConstantBuffers("time", time);
		// binds the current slot's GPU address, then next() advances to a fresh slot
		shaders->apply(core);
		psos.bind(core, name);
		prim.draw(core);
	}
};

// convert scene.txt file to a table that every data in propriate format
Table read(std::string filename) {
	Table table;
	std::ifstream file(filename);
	std::string line;
	while (std::getline(file, line)) {
		if (line.empty() || line[0] == '#')continue;
		std::istringstream ss(line);
		std::string type;
		ss >> type;
		if (type == "model") {
			object ob;
			std::string type2, collide;
			bool hidden = 0;
			ss >>type2 >> ob.name >> ob.meshPath >> ob.pos.x >> ob.pos.y >> ob.pos.z >> ob.scale >> ob.wave >> hidden >> collide;
			if (ss.fail()) continue;

			if (hidden) ob.visible = false;

			std::string value = collide.substr(collide.find('=')+1);
			// if the collision box is automatically calculated or given of this model
			if (value == "auto") {
				ob.autoCollide = true;
			}
			else {
				ob.autoCollide = false;
				std::replace(value.begin(), value.end(), ',', ' ');
				std::istringstream ss(value);
				ss >> ob.sizeWHL.x >> ob.sizeWHL.y >> ob.sizeWHL.z;
			}
			if (type2 == "static") {
				table["StaticModels"].push_back(ob);
			}
			else if (type2 == "animated") {
				//...todo...I think
				table["AnimatedModels"].push_back(ob);
			}
			else continue;
		}
		else if (type == "skybox") {
			std::string path;
			ss >> path;
			//table["Skybox"].push_back(path); todo
		}
		else if (type == "font") {
			std::string path;
			ss >> path;
			table["Font"].push_back(path);
		}
		else if (type == "trigger") {
			trigger t;
			Vec3 pos, sizeWHL;
			ss >> t.name >> pos.x >> pos.y >> pos.z >> sizeWHL.x >> sizeWHL.y >> sizeWHL.z;

			t.worldBox = Box::buildWorldBox(pos, sizeWHL);

			std::string value;
			while (ss >> value) {
				size_t eqPos = value.find('=');
				if (eqPos != std::string::npos) {
					std::string action = value.substr(0, eqPos);
					std::string param = value.substr(eqPos + 1);
					t.actions.push_back({ action, param });
				}
			}
			table["Trigger"].push_back(t);
		}
	}
	return table;
}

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
	void drawCurrentLine(Window& win, Core* core, PSOManager& psos, Shaders* s, Text* t, TextureManager* tm) {
		if (isPlaying) {
			auto& line = currentLines[currentLineIndex];
			t->draw(win, core, psos, s, line.speaker, 0, 500, tm);
			t->draw(win, core, psos, s, line.text, 0, 550, tm);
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
class EventTrigger {
public:
	static void ExextueTrigger(trigger& t, Dialogue* dia, ModelManager* mm) {
		for (auto& action : t.actions) {
			if (action.type == "dialogue") {
				dia->showDialogue(action.param);
			}
			else if (action.type == "show") {
				for (int i = 0;i < mm->staticModels.size();i++) {
					if (mm->staticModels[i].ob.name == action.param) {
						mm->staticModels[i].ob.visible = true;
					}
					else continue;
				}
			}
		}
	}
};
class Timer{
private:
	LARGE_INTEGER freq;   // Frequency of the performance counter
	LARGE_INTEGER start;  // Starting time

public:
	// Constructor that initializes the frequency
	Timer()
	{
		QueryPerformanceFrequency(&freq);
		reset();
	}

	// Resets the timer
	void reset()
	{
		QueryPerformanceCounter(&start);
	}

	// Returns the elapsed time since the last reset in seconds. Note this should only be called once per frame as it resets the timer.
	float dt()
	{
		LARGE_INTEGER cur;
		QueryPerformanceCounter(&cur);
		float value = static_cast<float>(cur.QuadPart - start.QuadPart) / freq.QuadPart;
		reset();
		return value;
	}
};
int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdline, int nCmdShow) {
	Window win;
	win.create(1024, 768, "Window", 0, 0);

	Core core;
	core.init(win.hwnd, win.width, win.height);

	PSOManager psos;
	ShadersManager shadersManager;
	shadersManager.load(&core, "VertexShader", "PixelShader", "StaticModel");
	shadersManager.load(&core, "VertexShader", "DebugPixelShader", "Debug");
	shadersManager.load(&core, "DialogueVertexShader", "DialoguePixelShader", "Text");
	Shaders& s = shadersManager.get("StaticModel");
	Shaders& sDebug = shadersManager.get("Debug");
	Shaders& sText = shadersManager.get("Text");

	psos.createPSO(&core, "StaticModel", s.vertexShader, s.pixelShader, VertexLayoutCache::getStaticLayout());
	psos.createTextPSO(&core, "Text", sText.vertexShader, sText.pixelShader, VertexLayoutCache::getStaticLayout());
	psos.createDebugBox(&core, "Debug", sDebug.vertexShader, sDebug.pixelShader, VertexLayoutCache::getStaticLayout());

	Table table = read("scene.txt");

	TextureManager tm;
	ModelManager models;
	models.build(&core, &tm, table);

	// dialogues
	Dialogue dia;
	dia.readDialogues("Dialogues.txt");
	Text text;
	text.load(&core, &tm, table);

	bool mousePressedLastFrame = false;

	Timer timer;
	float time = 0, dt = 0;
	Vec4 lights[4];

	Camera cam;

	float x = win.width / 2, y = win.height / 2;
	POINT pt;
	pt.x = x;pt.y = y;
	float dx = win.mousex - pt.x, dy = win.mousey - pt.y;
	ClientToScreen(win.hwnd, &pt);
	ShowCursor(false);

	Matrix planeWorld, p, w;
	planeWorld = planeWorld.identity();
	w = w.scaling(Vec3(0.01f, 0.01f, 0.01f));
	p = p.Perspective_Proj(100, 0.1, 45.0f, 1024.0f / 768.0f);

	DebugDraw debugDraw(&core);

	// directional light
	// point to the sun
	Light light;

	while (1) {
		// CPU (recording): update() writes CB data immediately ->
			// -> beginRenderPass records viewport/root signature -> 
			// -> apply() records root slot = current CB slot address, then next() ->
			// -> bind PSO -> record draw
		core.beginFrame();
		win.processMessages();
		core.beginRenderPass();

		dt = timer.dt();
		time += dt;
		
		// move and collision response
		Vec3 dest = cam.pos, offset = cam.Move(win, dt);
		dest.x += offset.x;
		if (!models.collides(Box::OffsetBox(cam.box, dest))) {
			cam.pos.x = dest.x;
		}
		else dest.x -= offset.x;
		dest.z += offset.z;
		if (!models.collides(Box::OffsetBox(cam.box, dest))) {
			cam.pos.z = dest.z;
		}
		else dest.z -= offset.z;

		// mouse moving
		dx = win.mousex - x, dy = win.mousey - y;
		SetCursorPos(pt.x, pt.y);
		cam.Direction(dt, dx, dy);

		for (auto& it : table["Trigger"]) {
			trigger& tri= std::get<trigger>(it);
			if (!tri.isTrigger && Box::Overlap(Box::OffsetBox(cam.box, cam.pos), tri.worldBox)) {
				tri.isTrigger = true;
				EventTrigger::ExextueTrigger(tri, &dia, &models);
			}
		}
		bool mouseState = win.mouseButtons[0];
		if (mouseState && !mousePressedLastFrame) {
			if (dia.isPlaying) dia.nextLine();
		}
		mousePressedLastFrame = mouseState;

		// draw models
		Matrix v = cam.View;
		Matrix vp = p.mul(v); // v*p
		models.draw(&core, psos, &s, &vp, &tm, &light, &time);

		// draw collision boxes
		for (auto& it : models.staticModels) {
			debugDraw.draw(&core, psos, &sDebug, &vp, it.ob.worldBox);
		}

		// draw dialogues
		dia.drawCurrentLine(win, &core, psos, &sText, &text, &tm);
		
		if (win.keys[VK_ESCAPE] == 1) break;
		// ExecuteCommandLists submits everything, and GPU starts work
		// IA reads vertices -> VS -> viewport transform + rasterize/interpolate ->
		// -> PS reads cbuffer via b0 -> root slot -> CB slot address -> writes colour to back buffer ->
		// -> present
		core.finishFrame();
	}
	core.flushGraphicsQueue();
	return 0;
}