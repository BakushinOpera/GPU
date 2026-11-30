#pragma once
#include "Math.h"
#include <iostream>
class Camera {
public:
	float radius = 0.5;
	Matrix View;
	float time = 0;
	Camera() {}
	void Spin(float dt, const Vec3& v) {
		time += dt;
		Vec3 from = Vec3(radius * std::cos(time), 0, radius * std::sinf(time));
		View = Matrix::LookAt(from, Vec3(v.x, 0, v.z), Vec3(0, 1, 0));
	}
};