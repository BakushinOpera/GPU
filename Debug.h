#pragma once
#include "Mesh.h"
#include "Shader.h"
#include "Core.h"

class DebugDraw {
public:
	Cube cube;
	DebugDraw(Core* core) { cube.init(core); };
	void draw(Core* core, PSOManager& psos, Shaders* s, void* vp, Box& box) {
		Vec3 center = (box.min + box.max) / 2;
		Vec3 half = (box.max - box.min) / 2;
		Matrix w = w.identity().scaling(half);
		Matrix t = t.Translation(center);
		w = t.mul(w);

		s->updateConstantBuffers("W", &w);
		s->updateConstantBuffers("VP", vp);
		s->apply(core);
		psos.bind(core, "Debug");

		cube.mesh.draw(core);
	}
};