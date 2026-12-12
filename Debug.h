#pragma once
#include "Mesh.h"
#include "Shader.h"
#include "Core.h"
#include "PSOManager.h"

class DebugDraw {
public:
	Cube cube;
	// instancing
	InstanceBuffer instances;
	std::vector<ModelInstance> pending;
	DebugDraw(Core* core) { 
		cube.init(core); 
		instances.init(core, sizeof(ModelInstance), 128);
	};
	void add(const Box& box) {
		Vec3 center = (box.min + box.max) / 2;
		Vec3 half = (box.max - box.min) / 2;
		Matrix w = w.identity().scaling(half);
		Matrix t = t.Translation(center);
		w = t.mul(w);
		pending.push_back({ w, 0 });
	}
	void draw(Core* core, PSOManager& psos, Shaders* s, void* vp) {
		if (pending.empty()) return;

		s->updateConstantBuffers("VP", vp);
		s->apply(core);
		psos.bind(core, "Debug");

		unsigned int count = (unsigned int)std::min<size_t>(pending.size(), instances.maxInstances);
		D3D12_VERTEX_BUFFER_VIEW view = instances.update(core, pending.data(), count);
		cube.mesh.drawInstanced(core, view, count);
		pending.clear();
	}
};