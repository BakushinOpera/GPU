#pragma once
#include <iostream>
#include <variant>
#include <vector>
#include <unordered_map>
#include <map>
#include <fstream>
#include <sstream>
#include <algorithm>

#include "Math.h"
#include "Box.h"

struct object {
	std::string name;
	std::string meshPath;
	Vec3 pos;
	float scale;
	bool autoCollide, visible = true;
	Vec3 sizeWHL;
	float wave = 0;
	Box worldBox;
	
	float yaw = 0;
	std::string ctrl;
	std::string diaID;
	std::vector<Vec3> path;

	int level = 1;
	int nextLv = 0;
};
struct triggerAction {
	std::string type;
	std::string param;
};
struct trigger {
	std::string name;
	Box worldBox;
	bool isTrigger = false;
	std::vector<triggerAction> actions;
	int level = 1;
};

struct Light {
	Vec3 lightDir, lightColour;
	Vec4 plightPos[4], plightCol[4];
	Light() :lightDir(Vec3(1, 2, 0.5)), lightColour(Vec3(0.6, 0.6, 0.6)) {
		lightDir = lightDir.normalize();
		plightPos[0] = Vec4{ 0,4,4,0 };
		plightPos[1] = Vec4{ 0,4,21,0 };
		plightPos[2] = Vec4{ 15,4,37,0 };
		plightPos[3] = Vec4{ 30,4,23,0 };

		plightCol[0] = Vec4{ 20,20,20,0 };
		plightCol[1] = Vec4{ 4,30,10,0 };
		plightCol[2] = Vec4{ 20,4,30,0 };
		plightCol[3] = Vec4{ 3,10,30,0 };
	}
};

using Variance = std::variant<std::string, object, trigger>;
using Table = std::map<std::string, std::vector<Variance>>;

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
			ss >> type2 >> ob.name >> ob.meshPath >> ob.pos.x >> ob.pos.y >> ob.pos.z >> ob.scale >> ob.wave >> hidden >> collide;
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
					while (ps >> p.x >> p.z) ob.path.push_back(p + ob.pos);
				}
				else if (key == "next") {
					ob.nextLv = std::stoi(val);
				}
			}

			if (hidden) ob.visible = false;

			std::string value = collide.substr(collide.find('=') + 1);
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
		else if (type == "level") {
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
