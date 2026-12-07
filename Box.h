#pragma once
#include "Math.h"
class Box {
public:
	Vec3 min;// = Vec3(x, y, z);
	Vec3 max;// = Vec3(x + w, y + h, z + l);
	static bool Overlap(const Box& a, const Box& b) {
		return a.min.x < b.max.x && a.max.x > b.min.x &&
			   a.min.y < b.max.y && a.max.y > b.min.y &&
			   a.min.z < b.max.z && a.max.z > b.min.z;
	}
	static Box OffsetBox(const Box& local, float x_, float y_, float z_) {
		Vec3 min = Vec3(local.min.x + x_, local.min.y + y_, local.min.z + z_);
		Vec3 max = Vec3(local.max.x + x_, local.max.y + y_, local.max.z + z_);
		return Box{ min, max };
	}
	static Box OffsetBox(const Box& local, Vec3 pos) {
		Vec3 min = Vec3(local.min.x + pos.x, local.min.y + pos.y, local.min.z + pos.z);
		Vec3 max = Vec3(local.max.x + pos.x, local.max.y + pos.y, local.max.z + pos.z);
		return Box{ min, max };
	}
	static Box buildWorldBox(const Vec3& pos, const Vec3& sizeWHL) {
		// min = (x-w/2, y, z-l/2), max = (x+w/2, y+h, z+l/2)
		Vec3 min = Vec3(pos.x - sizeWHL.x / 2, pos.y, pos.z - sizeWHL.z / 2);
		Vec3 max = Vec3(pos.x + sizeWHL.x / 2, pos.y + sizeWHL.y, pos.z + sizeWHL.z / 2);
		return Box{ min,max };
	}
};