#pragma once
#include "Math.h"
#include "Window.h"
#include <iostream>
class Camera {
public:
	Matrix View;
	float time = 0, yaw=0, pitch=0, sens = 0.008, speed = 1;
	Vec3 pos = Vec3(0,2,0);
	Camera() {}
	void Move(Window& win, float dt) {
		Vec3 forward = Vec3(std::cos(pitch) * std::cos(yaw), 0, std::cos(pitch) * std::sin(yaw));
		forward = forward.normalize();
		if (win.keys['W']) pos += forward * speed * dt;
		if(win.keys['S']) pos -= forward * speed * dt;
		Vec3 right = forward.Cross(Vec3(0,1,0));
		if(win.keys['D']) pos -= right * speed * dt;
		if(win.keys['A']) pos += right * speed * dt;
		
	}
	void Direction(float dt, float dx, float dy) {
		time += dt;
		yaw -= dx * sens;
		if (pitch - dy * sens < 1.55 && pitch - dy * sens > -1.55) pitch -= dy * sens;
		Vec3 forward = Vec3(std::cos(pitch)* std::cos(yaw), std::sin(pitch), std::cos(pitch)* std::sin(yaw));
		View = Matrix::LookAt(pos, pos+forward, Vec3(0, 1, 0));
	}
};