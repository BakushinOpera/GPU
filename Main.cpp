#define _USE_MATH_DEFINES
#include <windows.h>
#include "Window.h"
#include "Core.h"
#include <time.h>
#include <cmath>
#include "Camera.h"
#include "Shader.h"
#include <fstream>
#include <sstream>
#include <string>
#include "Debug.h"
#include <algorithm>
#include "Models.h"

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
	int level = 1;
	while (std::getline(file, line)) {
		if (line.empty() || line[0] == '#')continue;
		std::istringstream ss(line);
		std::string type;
		ss >> type;
		if (type == "model") {
			object ob;
			ob.level = level;
			std::string type2, collide;
			bool hidden = 0;
			ss >>type2 >> ob.name >> ob.meshPath >> ob.pos.x >> ob.pos.y >> ob.pos.z >> ob.scale >> ob.wave >> hidden >> collide;
			if (ss.fail()) continue;
			
			std::string token;
			while (ss >> token) {
				size_t eq = token.find('=');
				if (eq == std::string::npos) continue;
				std::string key = token.substr(0, eq);
				std::string val = token.substr(eq + 1);
				if (key == "ctrl") ob.ctrl = val;
				else if (key == "dia") ob.diaID = val;
				else if (key == "path") {
					// bezier curve 4 points
					// the first point is position
					ob.path.push_back(ob.pos);
					std::replace(val.begin(), val.end(), ',', ' ');
					std::istringstream ps(val);
					// the remaining 3 points
					Vec3 p;
					p.y = 0;
					while (ps >> p.x >> p.z) ob.path.push_back(p+ob.pos);
				}
				else if (key == "next") {
					ob.nextLv = std::stoi(val);
				}
			}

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
				table["AnimatedModels"].push_back(ob);
			}
			else continue;
		}
		else if (type == "skybox") {
			std::string path;
			ss >> path;
			table["Skybox"].push_back(path);
		}
		else if (type == "water") {
			object ob;
			ob.level = level;
			ss >> ob.meshPath >> ob.pos.x >> ob.pos.y >> ob.pos.z >> ob.scale;
			table["Water"].push_back(ob);
		}
		else if (type == "font") {
			std::string path;
			ss >> path;
			table["Font"].push_back(path);
		}
		else if (type == "trigger") {
			trigger t;
			t.level = level;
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
		else if (type == "level"){
			ss >> level;
		}
		else if (type == "spawn") {
			object ob;
			ob.level = level;
			ss >> ob.pos.x >> ob.pos.y >> ob.pos.z;
			table["Spawn"].push_back(ob);
		}
		else if (type == "ground") {
			object ob;
			ob.level = level;
			ss >> ob.pos.x >> ob.pos.y >> ob.pos.z >> ob.scale;
			table["Ground"].push_back(ob);
		}
		else if (type == "wall") {
			object ob;
			ob.level = level;
			ss >> ob.pos.x >> ob.pos.y >> ob.pos.z >> ob.sizeWHL.x >> ob.sizeWHL.y >> ob.sizeWHL.z;
			ob.worldBox = Box::buildWorldBox(ob.pos, ob.sizeWHL);
			table["Wall"].push_back(ob);
		}
	}
	return table;
}

class AnimationController {
public:
	AnimatedModel* model;
	enum State { Idle, Turn, Talk, Move, Wait };
	int currentState = Idle;
	float walkSpeed = 3, turnSpeed=2, curve_u=0, stopDist=9, resumeDist=7, talkDist=4;
	bool done = 0;

	std::string idleAnim = "Idle", talkAnim = "Idle", walkAnim = "Walk";

	void update(Vec3 camPos, Dialogue& dia, float dt) {
		if (!model->ob.visible) return;
		updateState(camPos, dia, dt);
	}
	void switchState(State n, std::string anim, bool loop) {
		currentState = n;
		model->inst.play(anim, loop);
	}
	void updateState(Vec3 camPos, Dialogue& dia, float dt) {
		switch (currentState) {
		case Idle:
			if (inRange(camPos, talkDist) && !dia.isPlaying) switchState(Turn, idleAnim, 1);
			break;
		case Turn:
			if (turnTowards(camPos, dt)) {
				dia.showDialogue(model->ob.diaID);
				switchState(Talk, talkAnim, 1);
			}
			break;
		case Talk:
			if (!dia.isPlaying) switchState(Move, walkAnim, 1);
			break;
		case Move:
			// arrive target position then disappear
			if (moveScripted(dt)) { model->ob.visible = false; done = true; }
			else if (!inRange(camPos, stopDist)) switchState(Wait, idleAnim, 1);
			break;
		case Wait:
			turnTowards(camPos, dt);
			if (inRange(camPos, resumeDist)) switchState(Move, walkAnim, 1);
			break;
		}
	}
	bool moveScripted(float dt) {
		auto& P = model->ob.path;

		float metersPerU = bezierTangent(P, curve_u).GetLength();

		if (metersPerU > 1e-4f) curve_u += walkSpeed * dt / metersPerU;
		else curve_u += 0.01f;
		if (curve_u > 1.0f) curve_u = 1.0f;

		model->ob.pos = bezier(P, curve_u);

		Vec3 dir = bezierTangent(P, curve_u);
		if (dir.x * dir.x + dir.z * dir.z > 1e-6f) turnTowards(model->ob.pos + dir, dt);

		model->ob.worldBox = Box::buildWorldBox(model->ob.pos, model->ob.sizeWHL);

		return curve_u >= 1.0f;
	}
	bool turnTowards(Vec3 pos, float dt) {
		Vec3 dPos = pos - model->ob.pos;
		float target_yaw = atan2(dPos.x, dPos.z);
		float dy = target_yaw - model->ob.yaw;
		while (dy > M_PI) dy -= 2.0f * M_PI;
		while (dy < -M_PI) dy += 2.0f * M_PI;
		if (std::abs(dy) <= turnSpeed * dt) {
			model->ob.yaw = target_yaw;
			return true;
		}
		if (dy > 0)model->ob.yaw += turnSpeed * dt;
		else model->ob.yaw -= turnSpeed * dt;
		return false;
	}
	bool inRange(Vec3 target, float r) {
		Vec3 d = target - model->ob.pos;
		float distSq = d.x * d.x + 0 + d.z * d.z;
		return distSq <= r * r;
	}
	void showDialogue(std::string id, Dialogue& dia) {
		dia.showDialogue(id);
	}

	static Vec3 bezier(const std::vector<Vec3>& P, float u) {
		float v = 1 - u;
		return P[0] * (v * v * v) + P[1] * (3 * v * v * u) + P[2] * (3 * v * u * u) + P[3] * (u * u * u);
	}
	static Vec3 bezierTangent(const std::vector<Vec3>& P, float u) {
		float v = 1 - u;
		return (P[1] - P[0]) * (3 * v * v) + (P[2] - P[1]) * (6 * v * u) + (P[3] - P[2]) * (3 * u * u);
	}
	std::string debugText(Vec3 camPos) {
		static const char* names[] = { "Idle", "Turn", "Talk", "Move", "Wait" };
		Vec3 d = camPos - model->ob.pos;
		float dist = sqrtf(d.x * d.x + d.z * d.z);
		return std::string(names[currentState]) + " u=" + std::to_string(curve_u) + " dist=" + std::to_string(dist);
	}
};
std::string debugText(Vec3 camPos) {
	return " X=" + std::to_string(camPos.x) + " Z=" + std::to_string(camPos.z);
}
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
				}
				for (int i = 0;i < mm->animatedModels.size();i++) {
					if (mm->animatedModels[i].ob.name == action.param) {
						mm->animatedModels[i].ob.visible = true;
					}
				}
			}
		}
	}
};

void switchLevel(int lv, ModelManager& models, Camera& cam, int& currentSky, Table& table) {
	models.currentLevel = lv;
	currentSky = lv - 1;
	for (auto& v : table["Spawn"]) {
		object& sp = std::get<object>(v);
		if (sp.level == lv) cam.pos = sp.pos;
	}
}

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
	win.create(1024, 768, "One Day We Will Fall Into the Sky", 0, 0);

	Core core;
	core.init(win.hwnd, win.width, win.height);

	PSOManager psos;
	ShadersManager shadersManager;
	shadersManager.load(&core, "VertexShader", "PixelShader", "StaticModel");
	shadersManager.load(&core, "AnimatedVertexShader", "PixelShader", "AnimatedModel");
	shadersManager.load(&core, "DialogueVertexShader", "DialoguePixelShader", "Text");
	shadersManager.load(&core, "VertexShader", "DebugPixelShader", "Debug");
	shadersManager.load(&core, "SkyboxVertexShader", "SkyboxPixelShader", "Skybox");
	shadersManager.load(&core, "WaterVertexShader", "WaterPixelShader", "Water");
	shadersManager.load(&core, "WaterVertexShader", "GroundPixelShader", "Ground");
	Shaders& s = shadersManager.get("StaticModel");
	Shaders& sAnima = shadersManager.get("AnimatedModel");
	Shaders& sDebug = shadersManager.get("Debug");
	Shaders& sText = shadersManager.get("Text");
	Shaders& sSky = shadersManager.get("Skybox");
	Shaders& sWater = shadersManager.get("Water");
	Shaders& sGround = shadersManager.get("Ground");

	psos.createPSO(&core, "StaticModel", s.vertexShader, s.pixelShader, VertexLayoutCache::getStaticLayout());
	psos.createPSO(&core, "AnimatedModel", sAnima.vertexShader, sAnima.pixelShader, VertexLayoutCache::getAnimatedLayout());
	psos.createTextPSO(&core, "Text", sText.vertexShader, sText.pixelShader, VertexLayoutCache::getTextLayout());
	psos.createDebugBox(&core, "Debug", sDebug.vertexShader, sDebug.pixelShader, VertexLayoutCache::getStaticLayout());
	psos.createSkyboxPSO(&core, "Skybox", sSky.vertexShader, sSky.pixelShader, VertexLayoutCache::getLayout());
	psos.createWaterPSO(&core, "Water", sWater.vertexShader, sWater.pixelShader, VertexLayoutCache::getLayout());
	psos.createWaterPSO(&core, "Ground", sGround.vertexShader, sGround.pixelShader, VertexLayoutCache::getLayout());

	// parse scene details to a custom table
	Table table = read("scene.txt");

	TextureManager tm;
	ModelManager models;
	models.build(&core, &tm, table); // load static and animated models to lists

	// load models that will use animation controller (to talk)
	std::vector<AnimationController> acontroller;
	for (auto& model : models.animatedModels) {
		if (model.ob.ctrl != "talker") continue;
		AnimationController c;
		c.model = &model;
		acontroller.push_back(c);
	}

	Timer timer;
	float time = 0, dt = 0;

	Camera cam;

	// camera move
	float x = win.width / 2, y = win.height / 2;
	POINT pt;
	pt.x = x;pt.y = y;
	float dx = win.mousex - pt.x, dy = win.mousey - pt.y;
	ClientToScreen(win.hwnd, &pt);
	ShowCursor(false);

	Matrix planeWorld, p;
	planeWorld = planeWorld.identity();
	p = p.Perspective_Proj(100, 0.1, 45.0f, 1024.0f / 768.0f);

	DebugDraw debugDraw(&core);

	// directional light, light colour
	// point to the sun
	Light light;
	Vec4 lights[4];

	// skybox
	Skybox sky;
	sky.load(&core, &tm, table);
	int currentSky = 0;

	// water
	Water water;
	water.load(&core, &tm, table);

	// ground
	Ground ground;
	ground.load(&core, table);
	switchLevel(1, models, cam, currentSky, table);

	// dialogues
	Dialogue dia;
	dia.readDialogues("Dialogues.txt");
	Text text;
	text.load(&core, &tm, table);
	bool mousePressedLastFrame = false;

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
		
		for (auto& c : acontroller) {
			if (c.done && c.model->ob.nextLv > 0) {
				c.done = false;
				switchLevel(c.model->ob.nextLv, models, cam, currentSky, table);
			}
		}

		// move and collision response
		if (!dia.isPlaying) {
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
		}

		// mouse moving
		dx = win.mousex - x, dy = win.mousey - y;
		SetCursorPos(pt.x, pt.y);
		if (!dia.isPlaying) {
			cam.Direction(dt, dx, dy);
		}

		// debug show coordinates
		text.add(win, debugText(cam.pos), 0, 50);

		for (auto& it : table["Trigger"]) {
			trigger& tri= std::get<trigger>(it);
			if (tri.level != models.currentLevel) continue;
			if (!tri.isTrigger && Box::Overlap(Box::OffsetBox(cam.box, cam.pos), tri.worldBox)) {
				tri.isTrigger = true;
				EventTrigger::ExextueTrigger(tri, &dia, &models);
			}
			debugDraw.add(tri.worldBox);
		}

		// avoid repeated clicking response during one frame
		bool mouseState = win.mouseButtons[0];
		if (mouseState && !mousePressedLastFrame) {
			if (dia.isPlaying) dia.nextLine();
		}
		mousePressedLastFrame = mouseState;

		Matrix v = cam.View;
		Matrix vp = p.mul(v); // v*p

		// draw models
		//	--static model
		models.draw(&core, psos, &s, &vp, &light, &time);

		//	--animated model
		for (auto& c : acontroller)
			if (c.model->ob.level == models.currentLevel) c.update(cam.pos, dia, dt);
		models.update(dt);
		models.drawA(&core, psos, &sAnima, &vp, &light, &time);

		// draw bezier curve path
		for (auto& c : acontroller) {
			auto& P = c.model->ob.path;
			if (P.size() != 4) continue;
			for (int i = 0; i <= 20; i++)
				debugDraw.add(Box::buildWorldBox(AnimationController::bezier(P, i / 20.0f), Vec3(0.1f, 0.1f, 0.1f)));
			for (auto& cp : P)
				debugDraw.add(Box::buildWorldBox(cp, Vec3(0.3f, 0.3f, 0.3f)));
		}

		// draw collision boxes
		for (auto& it : models.staticModels) {
			debugDraw.add(it.ob.worldBox);
		}
		for (auto& it : models.animatedModels) {
			debugDraw.add(it.ob.worldBox);
		}
		for (auto& w : models.walls) {
			if (w.level == models.currentLevel) debugDraw.add(w.worldBox);
		}
			
		debugDraw.draw(&core, psos, &sDebug, &vp);

		// draw water
		if(water.level == models.currentLevel)
			water.draw(&core, psos, &sWater, &vp, &time, &cam.pos, currentSky);
		ground.draw(&core, psos, &sGround, &vp, &light, models.currentLevel);
		
		// draw skybox
		Matrix sv = cam.View;
		sv[3] = sv[7] = sv[11] = 0.0f; // remove translation
		sv = p.mul(sv);
		sky.draw(&core, psos, &sSky, &sv, currentSky);

		// draw dialogues
		dia.drawCurrentLine(win, &text);
		//debug 
		for (auto& c : acontroller) text.add(win, c.debugText(cam.pos), 0, 20);
		text.draw(&core, psos, &sText);
		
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