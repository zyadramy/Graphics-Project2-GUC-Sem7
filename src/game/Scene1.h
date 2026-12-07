#pragma once
// [SC1] Scene 1, the living room, from its layout (docs/layouts/scene1_living_room_layout.md, ART1).
// Each position is where the model's origin goes; ry is its turn about y in degrees (0 faces +z);
// the pivots are in the model's own coordinates (the Assets sheet's Pivot column).
// The room shell is added by RoomShell.h (SC3) and the interactions are in Interactions.h (IN1, OB1).

#include <string>

#include "../engine/Scene.h"

inline void loadScene1(Scene& s)
{
    const std::string dir = "assets/models/";
    s.name = "Living room";
    s.roomMin = glm::vec3(-3.0f, 0.0f, -2.5f); // 6 m wide, 5 m deep, 2.8 m high
    s.roomMax = glm::vec3(3.0f, 2.8f, 2.5f);
    s.walkMin = glm::vec2(-2.7f, -2.2f);       // (x, z)
    s.walkMax = glm::vec2(2.7f, 2.2f);
    s.spawn = glm::vec3(1.8f, 0.0f, 1.7f);     // facing the sofa and the picture frame
    s.spawnYaw = -127.0f;

    //     ID       model file                                                          position (x, y, z)            ry     pivot
    s.add("S1-01", dir + "Television_01/Television_01_1k.gltf",                         {-2.70f,  0.55f,  1.85f}, 90.0f);
    s.add("S1-02", dir + "Rockingchair_01/Rockingchair_01_1k.gltf",                     { 1.47f, -0.10f, -0.26f}, 25.0f, {0.00f, 1.12f, 0.18f}); // pivot: the centre of the runners' curve
    s.add("S1-03", dir + "fancy_picture_frame_01/fancy_picture_frame_01_1k.gltf",       {-0.30f,  1.63f, -2.49f},  0.0f, {0.00f, 0.23f, 0.01f});
    s.add("S1-04", dir + "mantel_clock_01/mantel_clock_01_1k.gltf",                     { 0.05f,  0.52f, -1.00f},  0.0f, {0.00f, 0.00f, 0.00f});
    s.add("S1-05", dir + "Sofa_01/Sofa_01_1k.gltf",                                     {-0.31f,  0.00f, -2.11f},  0.0f);
    s.add("S1-06", dir + "CoffeeTable_01/CoffeeTable_01_1k.gltf",                       {-0.30f,  0.00f, -1.00f},  0.0f);
    s.add("S1-07", dir + "vintage_grandfather_clock_01/vintage_grandfather_clock_01_1k.gltf", { 2.30f, 0.00f, -2.28f}, 0.0f);
    s.add("S1-08", dir + "wooden_bookshelf_worn/wooden_bookshelf_worn_1k.gltf",         {-2.68f,  0.00f, -0.60f}, 90.0f);
    s.add("S1-09", dir + "ornate_mirror_01/ornate_mirror_01_1k.gltf",                   { 1.20f,  1.46f, -2.49f},  0.0f);
    s.add("S1-10", dir + "Chandelier_01/Chandelier_01_1k.gltf",                         {-0.30f,  2.80f, -0.61f},  0.0f, {0.00f, 0.00f, 0.01f});
    s.add("S1-11", dir + "vintage_oil_lamp/vintage_oil_lamp_1k.gltf",                   {-0.75f,  0.52f, -1.00f},  0.0f);
    s.add("S1-12", dir + "ArmChair_01/ArmChair_01_1k.gltf",                             {-1.72f,  0.00f, -0.74f}, 70.0f); // spare
    s.add("S1-13", dir + "GothicCabinet_01/GothicCabinet_01_1k.gltf",                   {-2.10f,  0.00f, -2.01f},  0.0f); // spare
    // [SC1] The TV stand: a plain box (not one of the 8 models), so the TV doesn't float. Its origin is its bottom centre.
    s.add("TV-stand", dir + "tv_stand/tv_stand.obj",                                    {-2.72f,  0.00f,  1.85f},  0.0f);
    // [OB1] R-05, the hidden message: a 0.50 x 0.36 m picture on the back wall, 5 mm in front of it, behind the
    // picture frame (S1-03), which hides it until E slides the frame aside. Made by tools/make_hidden_message.py.
    s.add("R-05", dir + "HiddenMessage/hidden_message.obj",                             {-0.30f,  1.63f, -2.495f}, 0.0f)
        .glow = glm::vec3(0.15f); // a faint glow, so the message reads in the dark room

    // [NV5] The large furniture the player can't walk through: the rocking chair, the sofa, the coffee table,
    // the grandfather clock, the bookshelf, the armchair, the cabinet and the TV stand. Not the small things
    // on the table, the frame, the mirror or the chandelier. Each gets a box on the floor around its model.
    for (const char* id : {"S1-02", "S1-05", "S1-06", "S1-07", "S1-08", "S1-12", "S1-13", "TV-stand"})
        s.find(id)->solid = true;
    s.findFloorBoxes();

    // The layout's lights, lit by src/shaders/model.frag (LT1). The flashlight is the player's (LT4).
    // [LT2] The moonlight lights every surface that faces the window, all over the room.
    Light moon;
    moon.type = Light::Directional;
    moon.name = "Moonlight";
    moon.direction = glm::normalize(glm::vec3(0.83f, -0.51f, -0.18f)); // in through the window on the left wall
    moon.color = glm::vec3(0.5f, 0.6f, 1.0f);
    moon.intensity = 0.55f; // dim: with no shadows it lights the whole room
    moon.glowObject = "R-04"; // [LT5] the window pane (SC3) glows with it; in Scene 2 it's R-09
    s.lights.push_back(moon);

    // [LT3] The oil lamp: a warm pool of light that fades within about 2 m.
    Light lamp;
    lamp.type = Light::Point;
    lamp.name = "Oil lamp";
    lamp.position = glm::vec3(-0.75f, 1.00f, -1.00f); // the flame of S1-11
    lamp.color = glm::vec3(1.0f, 0.75f, 0.45f);
    lamp.intensity = 2.2f;
    lamp.linear = 0.7f;
    lamp.quadratic = 1.8f;
    lamp.glowObject = "S1-11"; // [LT5] its flame goes out and flickers with it
    s.lights.push_back(lamp);

    // [LT3] The chandelier: the second point light, dimmer, from high up, so it reaches further.
    Light chandelier;
    chandelier.type = Light::Point;
    chandelier.name = "Chandelier";
    chandelier.position = glm::vec3(-0.30f, 2.35f, -0.61f); // the middle of S1-10's ring of bulbs
    chandelier.color = glm::vec3(1.0f, 0.85f, 0.6f);
    chandelier.intensity = 0.9f;
    chandelier.linear = 0.35f;
    chandelier.quadratic = 0.44f;
    s.lights.push_back(chandelier);
}
