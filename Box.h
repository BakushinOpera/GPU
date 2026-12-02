#pragma once
#include "Math.h"
class Box {
public:
	//float x, y, z, w, h, l;
	Vec3 min;// = Vec3(x, y, z);
	Vec3 max;// = Vec3(x + w, y + h, z + l);
	static bool Overlap(const Box& a, const Box& b) {
		return a.min.x < b.max.x && a.max.x > b.min.x &&
			   a.min.y < b.max.y && a.max.y > b.min.y;
	}
	static Box OffsetBox(const Box& local, float x_, float y_, float z_) {
		Vec3 min = Vec3(local.min.x + x_, local.min.y + y_, local.min.z + z_);
		Vec3 max = Vec3(local.max.x + x_, local.max.y + y_, local.max.z + z_);
		return Box(min, max);
	}
};