#pragma once
#include "Math.h"
#include "Window.h"
#include <iostream>
#include "Box.h"

class Camera {
public:
	Matrix View;
	float time = 0, yaw=1.5, pitch=0, sens = 0.008, speed = 5;
	Vec3 pos = Vec3(0,2,0);
	Box box = { Vec3(-0.5,-2,-0.5),Vec3(0.5,0,0.5) };
	Camera() {}
	Vec3 Move(Window& win, float dt) {
		Vec3 forward = Vec3(std::cos(pitch) * std::cos(yaw), 0, std::cos(pitch) * std::sin(yaw));
		forward = forward.normalize();
		Vec3 value;
		if (win.keys['W']) value += forward * speed * dt;
		if (win.keys['S']) value -= forward * speed * dt;
		Vec3 right = forward.Cross(Vec3(0,1,0));
		if (win.keys['D']) value -= right * speed * dt;
		if (win.keys['A']) value += right * speed * dt;
		return value;
	}
	void Direction(float dt, float dx, float dy) {
		time += dt;
		yaw -= dx * sens;
		if (pitch - dy * sens < 1.55 && pitch - dy * sens > -1.55) pitch -= dy * sens;
		Vec3 forward = Vec3(std::cos(pitch)* std::cos(yaw), std::sin(pitch), std::cos(pitch)* std::sin(yaw));
		View = Matrix::LookAt(pos, pos+forward, Vec3(0, 1, 0));
	}
};