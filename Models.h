#pragma once
#include "Mesh.h"

struct Bone {
	std::string name;
	Matrix offset;
	int parentIndex;
};
struct Skeleton {
	std::vector<Bone> bones;
	Matrix globalInverse;
};
struct AnimationFrame {
	std::vector<Vec3> positions;
	std::vector<Quaternion> rotations;
	std::vector<Vec3> scales;
};
class AnimationSequence {
public:
	std::vector<AnimationFrame> frames;
	float ticksPerSecond;

	Vec3 interpolate(Vec3 p1, Vec3 p2, float t) {
		return ((p1 * (1.0f - t)) + (p2 * t));
	}
	Quaternion interpolate(Quaternion q1, Quaternion q2, float t) {
		return Quaternion::Slerp(q1, q2, t);
	}
	float duration() {
		return ((float)frames.size() / ticksPerSecond);
	}
	void calcFrame(float t, int& frame, float& interpolationFact) {
		interpolationFact = t * ticksPerSecond;
		frame = (int)floorf(interpolationFact);
		interpolationFact = interpolationFact - (float)frame;
		frame = min(frame, frames.size() - 1);
	}
	int nextFrame(int frame) {
		return min(frame + 1, frames.size() - 1);
	}
	Matrix interpolateBoneToGlobal(Matrix* matrices, int baseFrame, float interpolationFact,
		Skeleton* skeleton, int boneIndex) {
		Matrix scale = Matrix::scaling(interpolate(frames[baseFrame].scales[boneIndex],
			frames[nextFrame(baseFrame)].scales[boneIndex], interpolationFact));
		Matrix rotation = interpolate(frames[baseFrame].rotations[boneIndex],
			frames[nextFrame(baseFrame)].rotations[boneIndex], interpolationFact).toMatrix();
		Matrix translation = Matrix::Translation(interpolate(frames[baseFrame].positions[boneIndex],
			frames[nextFrame(baseFrame)].positions[boneIndex], interpolationFact));
		Matrix local = translation * rotation * scale;
		if (skeleton->bones[boneIndex].parentIndex > -1) {
			Matrix global = matrices[skeleton->bones[boneIndex].parentIndex] * local;
			return global;
		}
		return local;
	}
};
class Animation {
public:
	std::map<std::string, AnimationSequence> animations;
	Skeleton skeleton;
	void calcFrame(std::string name, float t, int& frame, float& interpolationFact) {
		animations[name].calcFrame(t, frame, interpolationFact);
	}
	Matrix interpolateBoneToGlobal(std::string name, Matrix* matrices, int baseFrame, float
		interpolationFact, int boneIndex) {
		return animations[name].interpolateBoneToGlobal(matrices, baseFrame,
			interpolationFact, &skeleton, boneIndex);
	}
	void calcFinalTransforms(Matrix* matrices) {
		for (int i = 0; i < skeleton.bones.size(); i++) {
			matrices[i] = matrices[i] * skeleton.bones[i].offset * skeleton.globalInverse;
		}
	}
};
class AnimationInstance {
public:
	Animation* animation;
	std::string currentAnimation;
	float t;
	bool looping = 1, finished = 0;
	Matrix matrices[256];

	void play(std::string name, bool loop) {
		if (name == currentAnimation) return;
		currentAnimation = name;
		t = 0;
		looping = loop;
		finished = false;
	}
	void resetAnimationTime() { t -= animation->animations[currentAnimation].duration(); }
	bool animationFinished(){
		if (t > animation->animations[currentAnimation].duration()) {
			return true;
		}
		return false;
	}
	void update(float dt) {
		float duration = animation->animations[currentAnimation].duration();
		t += dt;
		if (t>=duration) { 
			if (looping) t = fmodf(t, duration);
			else {
				t = duration;
				finished = true;
			}
		}
		int frame = 0;
		float interpolationFact = 0;
		animation->calcFrame(currentAnimation, t, frame, interpolationFact);
		for (int i = 0; i < animation->skeleton.bones.size(); i++) {
			matrices[i] = animation->interpolateBoneToGlobal(currentAnimation, matrices, frame, interpolationFact, i);
		}
		animation->calcFinalTransforms(matrices);
	}
};
class AnimatedMesh {
public:
	std::vector<Mesh*> meshes;
	std::vector<int> meshStart;
	Animation animation;
	Box localBox;

	// load meshes into vector
	void load(Core* core, std::string filename, TextureManager* tm) {
		GEMLoader::GEMModelLoader loader;
		std::vector<GEMLoader::GEMMesh> gemmeshes;
		GEMLoader::GEMAnimation gemanimation;
		loader.load(filename, gemmeshes, gemanimation);
		Vec3 vmin = { FLT_MAX,FLT_MAX,FLT_MAX }, vmax = { -FLT_MAX,-FLT_MAX,-FLT_MAX };
		for (int i = 0; i < gemmeshes.size(); i++) {
			Mesh* mesh = new Mesh();
			std::vector<ANIMATED_VERTEX> vertices;
			for (int j = 0; j < gemmeshes[i].verticesAnimated.size(); j++) {
				ANIMATED_VERTEX v;
				memcpy(&v, &gemmeshes[i].verticesAnimated[j], sizeof(ANIMATED_VERTEX));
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
			srvDesc.Texture2D.MipLevels = -1;
			core->device->CreateShaderResourceView(tm->get(gemmeshes[i].material.find("albedo").getValue())->tex, &srvDesc, srvHandle);
			meshStart.push_back(core->srvHeap.used - 1);

			srvHandle = core->srvHeap.getNextCPUHandle();
			srvDesc = {};
			srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
			srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
			srvDesc.Texture2D.MipLevels = -1;
			core->device->CreateShaderResourceView(tm->get(gemmeshes[i].material.find("nh").getValue())->tex, &srvDesc, srvHandle);

			mesh->init(core, vertices, gemmeshes[i].indices);
			meshes.push_back(mesh);
		}
		localBox.min = vmin;
		localBox.max = vmax;

		for (int i = 0; i < gemanimation.bones.size(); i++) {
			Bone bone;
			bone.name = gemanimation.bones[i].name;
			memcpy(&bone.offset, &gemanimation.bones[i].offset, 16 * sizeof(float));
			bone.parentIndex = gemanimation.bones[i].parentIndex;
			animation.skeleton.bones.push_back(bone);
		}
		memcpy(&animation.skeleton.globalInverse, &gemanimation.globalInverse, 16 * sizeof(float));

		for (int i = 0; i < gemanimation.animations.size(); i++) {
			std::string name = gemanimation.animations[i].name;
			
			std::string msg = "Anim: " + name + "\n";
			OutputDebugStringA(msg.c_str());

			AnimationSequence aseq;
			aseq.ticksPerSecond = gemanimation.animations[i].ticksPerSecond;
			for (int n = 0; n < gemanimation.animations[i].frames.size(); n++) {
				AnimationFrame frame;
				for (int index = 0; index < gemanimation.animations[i].frames[n].positions.size(); index++) {
					Vec3 p;
					//Quaternion q;
					Vec3 s;
					memcpy(&p, &gemanimation.animations[i].frames[n].positions[index], sizeof(Vec3));
					frame.positions.push_back(p);

					auto& g = gemanimation.animations[i].frames[n].rotations[index];
					Quaternion q(g.q[3], g.q[0], g.q[1], g.q[2]); // (w, x, y, z)
					//memcpy(&q, &gemanimation.animations[i].frames[n].rotations[index], sizeof(Quaternion));
					frame.rotations.push_back(q);

					memcpy(&s, &gemanimation.animations[i].frames[n].scales[index], sizeof(Vec3));
					frame.scales.push_back(s);
				}
				aseq.frames.push_back(frame);
			}
			animation.animations.insert({ name, aseq });
		}
	}
	void draw(Core* core, PSOManager& psos, Shaders* s, void* vp, Light* light, float* time, Matrix* w, AnimationInstance* inst) {
		s->updateConstantBuffers("lightDir", &light->lightDir);
		s->updateConstantBuffers("lightColour", &light->lightColour);
		s->updateConstantBuffers("plightPos", &light->plightPos);
		s->updateConstantBuffers("plightCol", &light->plightCol);
		s->updateConstantBuffers("time", time);
		s->updateConstantBuffers("VP", vp);
		s->updateConstantBuffers("W", w);
		s->updateConstantBuffers("bones", inst->matrices);
		s->apply(core);
		psos.bind(core, "AnimatedModel");
		for (int i = 0;i < meshes.size();i++) {
			s->updateTexturePS(core, "tex", meshStart[i]);
			meshes[i]->draw(core);
		}
	}
};
struct AnimatedModel {
	AnimatedMesh* mesh;
	object ob;
	AnimationInstance inst;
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
			srvDesc.Texture2D.MipLevels = -1;
			core->device->CreateShaderResourceView(tm->get(gemmeshes[i].material.find("albedo").getValue())->tex, &srvDesc, srvHandle);
			meshStart.push_back(core->srvHeap.used - 1);

			srvHandle = core->srvHeap.getNextCPUHandle();
			srvDesc = {};
			srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
			srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
			srvDesc.Texture2D.MipLevels = -1;
			core->device->CreateShaderResourceView(tm->get(gemmeshes[i].material.find("nh").getValue())->tex, &srvDesc, srvHandle);

			mesh->init(core, vertices, gemmeshes[i].indices);
			meshes.push_back(mesh);
		}
		localBox.min = vmin;
		localBox.max = vmax;

		instances.init(core, sizeof(ModelInstance), 64);
	}
	void draw(Core* core, PSOManager& psos, Shaders* s, void* vp, Light* light, float* time) {
		if (pending.empty()) return;
		s->updateConstantBuffers("lightDir", &light->lightDir);
		s->updateConstantBuffers("lightColour", &light->lightColour);
		s->updateConstantBuffers("plightPos", &light->plightPos);
		s->updateConstantBuffers("plightCol", &light->plightCol);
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

class ModelManager {
public:
	std::map<std::string, StaticMesh> meshes;
	std::map<std::string, AnimatedMesh> ameshes;
	std::vector<StaticModel> staticModels;
	std::vector<AnimatedModel> animatedModels;
	std::vector<object>walls;
	int currentLevel = 1;

	void update(float dt) {
		for (auto& am : animatedModels) {
			if (am.ob.level != currentLevel) continue;
			if (am.ob.visible) am.inst.update(dt);
		}
	}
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
	void load(Core* core, TextureManager* tm, std::string meshName, AnimatedModel& am) {
		if (ameshes.find(meshName) != ameshes.end()) {
			auto it = ameshes.find(meshName);
			am.mesh = &it->second;
		}
		else {
			AnimatedMesh m;
			m.load(core, meshName, tm);
			auto it = ameshes.insert({ meshName, m });
			am.mesh = &it.first->second;
		}
		if (am.ob.autoCollide == true) {
			am.ob.worldBox.min = am.mesh->localBox.min * am.ob.scale + am.ob.pos;
			am.ob.worldBox.max = am.mesh->localBox.max * am.ob.scale + am.ob.pos;
		}
		else {
			// min = (x-w/2, y, z-l/2), max = (x+w/2, y+h, z+l/2)
			am.ob.worldBox.min = Box::buildWorldBox(am.ob.pos, am.ob.sizeWHL).min;
			am.ob.worldBox.max = Box::buildWorldBox(am.ob.pos, am.ob.sizeWHL).max;
		}
		am.inst.animation = &am.mesh->animation;
		am.inst.t = 0;
		am.inst.currentAnimation = {};
		am.inst.play("Idle", true);
		animatedModels.push_back(am);
	}
	void build(Core* core, TextureManager* tm, Table& table) {
		for (auto& v : table["StaticModels"]) {
			object& ob = std::get<object>(v);
			StaticModel sm;
			sm.ob = ob;
			load(core, tm, ob.meshPath, sm);
		}
		for (auto& v : table["AnimatedModels"]) {
			object& ob = std::get<object>(v);
			AnimatedModel am;
			am.ob = ob;
			load(core, tm, ob.meshPath, am);
		}
		for (auto& v : table["Wall"]) {
			walls.push_back(std::get<object>(v));
		}
	}
	void add() {
		for (int i = 0;i < staticModels.size();i++) {
			if (!staticModels[i].ob.visible) continue;
			if (staticModels[i].ob.level != currentLevel) continue;
			Matrix w = w.identity().scaling(staticModels[i].ob.scale);
			Matrix t = t.Translation(staticModels[i].ob.pos);
			w = t.mul(w);
			staticModels[i].mesh->pending.push_back({ w, staticModels[i].ob.wave });
		}
	}
	void draw(Core* core, PSOManager& psos, Shaders* s, void* vp, Light* light, float* time) {
		add();
		for (auto& v : meshes) {
			v.second.draw(core, psos, s, vp, light, time);
		}
	}
	void drawA(Core* core, PSOManager& psos, Shaders* s, void* vp, Light* light, float* time) {
		for (auto& am : animatedModels) {
			if (!am.ob.visible) continue;
			if (am.ob.level != currentLevel) continue;
			Matrix w = Matrix::Translation(am.ob.pos) * Matrix::Rotation_Y(am.ob.yaw) * Matrix::scaling(am.ob.scale);
			am.mesh->draw(core, psos, s, vp, light, time, &w, &am.inst);
		}
	}
	bool collides(const Box& b) {
		for (int i = 0;i < staticModels.size();i++) {
			// a hidden model has no collision
			if (!staticModels[i].ob.visible) continue;
			if (staticModels[i].ob.level != currentLevel) continue;
			if (Box::Overlap(b, staticModels[i].ob.worldBox))
				return true;
		}
		for (int i = 0;i < animatedModels.size();i++) {
			// a hidden model has no collision
			if (!animatedModels[i].ob.visible) continue;
			if (animatedModels[i].ob.level != currentLevel) continue;
			if (Box::Overlap(b, animatedModels[i].ob.worldBox))
				return true;
		}
		for (int i = 0;i < walls.size();i++) {
			if (walls[i].level != currentLevel) continue;
			if (Box::Overlap(b, walls[i].worldBox))
				return true;
		}
		return false;
	}
};