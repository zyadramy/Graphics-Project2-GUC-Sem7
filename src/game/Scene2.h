#pragma once
// Scene 2 - the kid's bedroom (SC2). Layout is in docs/layouts/scene2_bedroom_layout.md
// position = where the model's origin goes, ry = turn around y in degrees (0 faces +z), pivot is in model space.
// Most Poly Haven models have their origin at the bottom centre, football and desk lamp don't (see below).
// Missing model folders are skipped so the room still loads.

#include <filesystem>
#include <iostream>
#include <string>

#include "../engine/Scene.h"
#include "RoomShell.h"

inline void loadScene2(Scene& s)
{
    s.name = "Bedroom";
    s.roomMin = glm::vec3(-2.5f, 0.0f, -2.0f); // 5 x 4 x 2.8
    s.roomMax = glm::vec3(2.5f, 2.8f, 2.0f);
    s.walkMin = glm::vec2(-2.2f, -1.7f);       // x, z
    s.walkMax = glm::vec2(2.2f, 1.7f);
    s.spawn = glm::vec3(0.90f, 0.0f, 1.60f);   // by the front wall looking at the bed
    s.spawnYaw = -132.0f;

    // bey-add bas law el folder mawgood. law el esm 8alat fe folder mawgood Scene::add hay-warn
    const std::string dir = "assets/models/";
    int listed = 0, found = 0;
    auto place = [&](const char* id, const std::string& folder, const std::string& file, glm::vec3 position,
                     float ry, glm::vec3 pivot = glm::vec3(0.0f), float scale = 1.0f) {
        ++listed;
        if (!std::filesystem::is_directory(dir + folder))
            return;
        ++found;
        s.add(id, dir + folder + "/" + file, position, ry, pivot).scale = glm::vec3(scale);
    };

    //    id       folder                       file                              position                   ry      pivot
    // the 5 sketchfab toys use their own units/orientation, so they need a scale and an adjusted position (measured Dec 7)
    place("S2-01", "music_box",                 "scene.gltf",                     { 1.665f, 1.080f, -1.264f}, -50.9f, {0.116f, 0.0f, -0.4126f}, 0.8f); // on the drawer. file has it rotated 39deg and 0.43m off origin
    place("S2-02", "football",                  "football_1k.gltf",               { 0.05f, 0.00f,  1.00f},   0.0f, {0.15f, 0.111f, 0.0f}); // pivot = ball centre, ends up at (0.20, 0.11, 1.00)
    place("S2-03", "jack_in_the_box",           "scene.gltf",                     { 0.595f, 0.000f, -0.300f}, -90.0f, {0.0f, 0.0f, -0.0339f}, 9.0f); // 0.35m tall (3.9cm in the file), faces +x so -90
    place("S2-04", "desk_lamp_arm_01",          "desk_lamp_arm_01_1k.gltf",       {-0.25f, 0.70f, -1.77f},  90.0f); // origin is the clamp, on the nightstand edge
    place("S2-05", "old_bed_frame",             "old_bed_frame_1k.gltf",          {-1.40f, 0.00f, -0.98f},   0.0f);
    place("S2-06", "ClassicNightstand_01",      "ClassicNightstand_01_1k.gltf",   {-0.55f, 0.00f, -1.77f},   0.0f);
    place("S2-07", "vintage_wooden_drawer_01",  "vintage_wooden_drawer_01_1k.gltf", { 2.05f, 0.00f, -1.00f}, -90.0f); // against the right wall
    place("S2-08", "SchoolDesk_01",             "SchoolDesk_01_1k.gltf",          {-2.21f, 0.00f,  1.00f}, -90.0f); // under the window
    place("S2-09", "SchoolChair_01",            "SchoolChair_01_1k.gltf",         {-1.58f, 0.00f,  1.00f}, -90.0f, {0.0f, 0.0f, -0.327f}); // pivot under the back legs (tips back in horror mode)
    place("S2-10", "alarm_clock_01",            "alarm_clock_01_1k.gltf",         {-2.25f, 0.883f, 1.20f},  90.0f); // on the desk
    place("S2-11", "rubber_duck_toy",           "rubber_duck_toy_1k.gltf",        {-1.40f, 0.00f,  0.35f},   0.0f);
    place("S2-12", "rocking_horse",             "scene.gltf",                     { 1.911f, 0.169f,  1.289f}, 135.0f, {37.0f, 1003.0f, -195.8f}, 0.0008f); // file is in mm. pivot = centre of the runner arc
    place("S2-13", "creepy_doll",               "scene.gltf",                     {-1.400f, 0.504f, -1.467f},   0.0f, {0.0f, 0.0f, -1.0035f}, 0.0824f); // standing on the bed, turns around its feet
    place("S2-14", "teddy_bear",                "scene.gltf",                     { 1.967f, 1.083f, -0.548f}, -90.0f, {0.0f, 0.0f, 0.0f}, 0.0174f); // lying on the drawer
    if (found < listed)
        std::cout << s.name << ": " << found << " of its " << listed
                  << " models are in assets/models/ so far (AS2); the others are skipped" << std::endl;

    // can't walk through these (not the small toys / lamp / clock)
    for (const char* id : {"S2-05", "S2-06", "S2-07", "S2-08", "S2-09", "S2-12"})
        if (SceneObject* object = s.find(id))
            object->solid = true;
    s.findFloorBoxes();

    addBedroomShell(s);

    // lights. second point light slot is unused here
    Light moon;
    moon.type = Light::Directional;
    moon.name = "Moonlight";
    moon.direction = glm::normalize(glm::vec3(0.83f, -0.51f, -0.18f));
    moon.color = glm::vec3(0.5f, 0.6f, 1.0f);
    moon.intensity = 0.55f; // keep it low, no shadows so it hits everything
    moon.glowObject = "R-09"; // window pane
    s.lights.push_back(moon);

    // el desk lamp - Interactions btedawwar 3aleiha bel esm da fa mat8ayaroosh
    Light lamp;
    lamp.type = Light::Point;
    lamp.name = "Desk lamp";
    lamp.position = glm::vec3(-0.43f, 1.40f, -1.77f); // bulb
    lamp.color = glm::vec3(1.0f, 0.85f, 0.6f);
    lamp.intensity = 1.3f;   // weaker than the oil lamp up close
    lamp.linear = 0.22f;     // but slower falloff so it reaches the front of the room
    lamp.quadratic = 0.20f;
    lamp.glowObject = "S2-04";
    s.lights.push_back(lamp);
}
