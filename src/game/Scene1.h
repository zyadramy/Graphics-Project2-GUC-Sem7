#pragma once
// Scene 1 - living room (SC1), from docs/layouts/scene1_living_room_layout.md
// position = model origin, ry = degrees around y, pivot in model coords (from the Assets sheet)

#include <string>

#include "../engine/Scene.h"

inline void loadScene1(Scene& s)
{
    const std::string dir = "assets/models/";
    s.name = "Living room";
    s.roomMin = glm::vec3(-3.0f, 0.0f, -2.5f); // 6 x 5 x 2.8
    s.roomMax = glm::vec3(3.0f, 2.8f, 2.5f);
    s.walkMin = glm::vec2(-2.7f, -2.2f);
    s.walkMax = glm::vec2(2.7f, 2.2f);
    s.spawn = glm::vec3(1.8f, 0.0f, 1.7f);     // looking at the sofa / picture frame
    s.spawnYaw = -127.0f;

    //     id       file                                                                position                      ry     pivot
    s.add("S1-01", dir + "Television_01/Television_01_1k.gltf",                         {-2.70f,  0.55f,  1.85f}, 90.0f);
    s.add("S1-02", dir + "Rockingchair_01/Rockingchair_01_1k.gltf",                     { 1.47f, -0.10f, -0.26f}, 25.0f, {0.00f, 1.12f, 0.18f}); // centre of the runner curve
    s.add("S1-03", dir + "fancy_picture_frame_01/fancy_picture_frame_01_1k.gltf",       {-0.30f,  1.63f, -2.49f},  0.0f, {0.00f, 0.23f, 0.01f});
    s.add("S1-04", dir + "mantel_clock_01/mantel_clock_01_1k.gltf",                     { 0.05f,  0.52f, -1.00f},  0.0f, {0.00f, 0.00f, 0.00f});
    s.add("S1-05", dir + "Sofa_01/Sofa_01_1k.gltf",                                     {-0.31f,  0.00f, -2.11f},  0.0f);
    s.add("S1-06", dir + "CoffeeTable_01/CoffeeTable_01_1k.gltf",                       {-0.30f,  0.00f, -1.00f},  0.0f);
    s.add("S1-07", dir + "vintage_grandfather_clock_01/vintage_grandfather_clock_01_1k.gltf", { 2.30f, 0.00f, -2.28f}, 0.0f);
    s.add("S1-08", dir + "wooden_bookshelf_worn/wooden_bookshelf_worn_1k.gltf",         {-2.68f,  0.00f, -0.60f}, 90.0f);
    s.add("S1-09", dir + "ornate_mirror_01/ornate_mirror_01_1k.gltf",                   { 1.20f,  1.46f, -2.49f},  0.0f);
    s.add("S1-10", dir + "Chandelier_01/Chandelier_01_1k.gltf",                         {-0.30f,  2.80f, -0.61f},  0.0f, {0.00f, 0.00f, 0.01f});
    s.add("S1-11", dir + "vintage_oil_lamp/vintage_oil_lamp_1k.gltf",                   {-0.75f,  0.52f, -1.00f},  0.0f);
    s.add("S1-12", dir + "ArmChair_01/ArmChair_01_1k.gltf",                             {-1.72f,  0.00f, -0.74f}, 70.0f); // extra
    s.add("S1-13", dir + "GothicCabinet_01/GothicCabinet_01_1k.gltf",                   {-2.10f,  0.00f, -2.01f},  0.0f); // extra
    // box basit 3ashan el TV mayeb2ash 3ayem fel hawa
    s.add("TV-stand", dir + "tv_stand/tv_stand.obj",                                    {-2.72f,  0.00f,  1.85f},  0.0f);
    // hidden message behind the picture frame, 5mm off the wall (made with tools/make_hidden_message.py)
    s.add("R-05", dir + "HiddenMessage/hidden_message.obj",                             {-0.30f,  1.63f, -2.495f}, 0.0f)
        .glow = glm::vec3(0.15f); // glow 5afeef 3ashan te2ra el message fel dalma

    // big furniture = solid
    for (const char* id : {"S1-02", "S1-05", "S1-06", "S1-07", "S1-08", "S1-12", "S1-13", "TV-stand"})
        s.find(id)->solid = true;
    s.findFloorBoxes();

    Light moon;
    moon.type = Light::Directional;
    moon.name = "Moonlight";
    moon.direction = glm::normalize(glm::vec3(0.83f, -0.51f, -0.18f)); // through the left wall window
    moon.color = glm::vec3(0.5f, 0.6f, 1.0f);
    moon.intensity = 0.55f;
    moon.glowObject = "R-04"; // window pane
    s.lights.push_back(moon);

    // oil lamp, falls off within ~2m
    Light lamp;
    lamp.type = Light::Point;
    lamp.name = "Oil lamp";
    lamp.position = glm::vec3(-0.75f, 1.00f, -1.00f); // flame
    lamp.color = glm::vec3(1.0f, 0.75f, 0.45f);
    lamp.intensity = 2.2f;
    lamp.linear = 0.7f;
    lamp.quadratic = 1.8f;
    lamp.glowObject = "S1-11";
    s.lights.push_back(lamp);

    // chandelier - dimmer but higher up so it reaches further
    Light chandelier;
    chandelier.type = Light::Point;
    chandelier.name = "Chandelier";
    chandelier.position = glm::vec3(-0.30f, 2.35f, -0.61f);
    chandelier.color = glm::vec3(1.0f, 0.85f, 0.6f);
    chandelier.intensity = 0.9f;
    chandelier.linear = 0.35f;
    chandelier.quadratic = 0.44f;
    s.lights.push_back(chandelier);
}
