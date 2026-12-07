#pragma once
// [SC2] Scene 2, the child's bedroom, from its layout (docs/layouts/scene2_bedroom_layout.md, ART2): the room
// box, the walkable area, the spawn point, the room shell (SC3), the lights and the 14 models.
// The models are D's (AS2). Until a model's folder is in assets/models/, its line is skipped quietly (one
// console line says how many are in), so the room already opens with its shell and its lights.
// Each position is where the model's origin goes. The Poly Haven models' origins were measured when they came
// in (AS2): each is at the model's bottom centre, except the football's and the desk lamp's (see their lines).
// ry is the turn about y in degrees (0 faces +z); the pivots are in the model's own coordinates.
// The 4 interactive objects are in Interactions.h (OB2) and the horror motions in Horror.h (HR4).

#include <filesystem>
#include <iostream>
#include <string>

#include "../engine/Scene.h"
#include "RoomShell.h"

inline void loadScene2(Scene& s)
{
    s.name = "Bedroom";
    s.roomMin = glm::vec3(-2.5f, 0.0f, -2.0f); // 5 m wide, 4 m deep, 2.8 m high
    s.roomMax = glm::vec3(2.5f, 2.8f, 2.0f);
    s.walkMin = glm::vec2(-2.2f, -1.7f);       // (x, z)
    s.walkMax = glm::vec2(2.2f, 1.7f);
    s.spawn = glm::vec3(0.90f, 0.0f, 1.60f);   // near the front wall, facing the bed
    s.spawnYaw = -132.0f;

    // Adds a model only if its folder is there, so the room opens before D's models are in (AS2). A folder
    // that's there with a differently named file still gets Scene::add's warning, so a wrong name shows.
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

    //    ID       folder in assets/models/     file in it                        position (x, y, z)         ry      pivot
    // [AS2] The 5 Sketchfab toys (CC BY 4.0, credited in assets/README.md) come in their own units and turned
    // their own way, so each has a scale (the last number), and its position is where its file's origin goes so
    // that the toy stands at the layout's spot (measured on Dec 7).
    place("S2-01", "music_box",                 "scene.gltf",                     { 1.665f, 1.080f, -1.264f}, -50.9f, {0.116f, 0.0f, -0.4126f}, 0.8f); // on the drawer, long side to the room: the file has it turned 39 degrees and 0.43 m from its origin; 0.28 m long; spins about its centre
    place("S2-02", "football",                  "football_1k.gltf",               { 0.05f, 0.00f,  1.00f},   0.0f, {0.15f, 0.111f, 0.0f}); // [AS2] the ball's centre is its pivot, 0.15 m along x and 0.11 m up from the file's origin: it lands at (0.20, 0.11, 1.00)
    place("S2-03", "jack_in_the_box",           "scene.gltf",                     { 0.595f, 0.000f, -0.300f}, -90.0f, {0.0f, 0.0f, -0.0339f}, 9.0f); // 0.35 m tall (3.9 cm in the file); it faces +x there, so -90 turns it to the front; grows from its base centre
    place("S2-04", "desk_lamp_arm_01",          "desk_lamp_arm_01_1k.gltf",       {-0.25f, 0.70f, -1.77f},  90.0f); // [AS2] the origin is its clamp: clamped to the nightstand's right edge, its head over the nightstand toward the bed; the point light
    place("S2-05", "old_bed_frame",             "old_bed_frame_1k.gltf",          {-1.40f, 0.00f, -0.98f},   0.0f); // headboard against the back wall
    place("S2-06", "ClassicNightstand_01",      "ClassicNightstand_01_1k.gltf",   {-0.55f, 0.00f, -1.77f},   0.0f);
    place("S2-07", "vintage_wooden_drawer_01",  "vintage_wooden_drawer_01_1k.gltf", { 2.05f, 0.00f, -1.00f}, -90.0f); // against the right wall (its back 1 cm from it)
    place("S2-08", "SchoolDesk_01",             "SchoolDesk_01_1k.gltf",          {-2.21f, 0.00f,  1.00f}, -90.0f); // under the window; its book box opens at its back (-z), so -90 turns that toward the chair
    place("S2-09", "SchoolChair_01",            "SchoolChair_01_1k.gltf",         {-1.58f, 0.00f,  1.00f}, -90.0f, {0.0f, 0.0f, -0.327f}); // facing the desk; pivot: under its rear legs, which it tips back on in horror mode (HR4)
    place("S2-10", "alarm_clock_01",            "alarm_clock_01_1k.gltf",         {-2.25f, 0.883f, 1.20f},  90.0f); // on the desk top, 0.88 m up
    place("S2-11", "rubber_duck_toy",           "rubber_duck_toy_1k.gltf",        {-1.40f, 0.00f,  0.35f},   0.0f); // at the foot of the bed
    place("S2-12", "rocking_horse",             "scene.gltf",                     { 1.911f, 0.169f,  1.289f}, 135.0f, {37.0f, 1003.0f, -195.8f}, 0.0008f); // the file is in mm: 0.97 m long here; it faces +x there, so 135 faces it to the back-left; pivot: the centre of its runners' arc (radius 1.22 m in the file), so it rocks on them
    place("S2-13", "creepy_doll",               "scene.gltf",                     {-1.400f, 0.504f, -1.467f},   0.0f, {0.0f, 0.0f, -1.0035f}, 0.0824f); // 0.50 m tall, standing on the bed's springs at its head end; turns about its feet
    place("S2-14", "teddy_bear",                "scene.gltf",                     { 1.967f, 1.083f, -0.548f}, -90.0f, {0.0f, 0.0f, 0.0f}, 0.0174f); // lying on its back on the drawer, 0.35 m long, its head toward the back wall
    if (found < listed)
        std::cout << s.name << ": " << found << " of its " << listed
                  << " models are in assets/models/ so far (AS2); the others are skipped" << std::endl;

    // [NV5] The large furniture the player can't walk through: the bed, the nightstand, the drawer, the desk,
    // the chair and the rocking horse. Not the toys, the lamp or the clock. One that isn't in yet is skipped.
    for (const char* id : {"S2-05", "S2-06", "S2-07", "S2-08", "S2-09", "S2-12"})
        if (SceneObject* object = s.find(id))
            object->solid = true;
    s.findFloorBoxes();

    addBedroomShell(s); // [SC3] the floor, walls, ceiling and window, R-06 to R-09

    // The layout's lights, lit by src/shaders/model.frag (LT1). The flashlight is the player's (LT4), and
    // the second point light is free.
    // [LT2] The moonlight, in through the window on the left wall, as in the living room.
    Light moon;
    moon.type = Light::Directional;
    moon.name = "Moonlight";
    moon.direction = glm::normalize(glm::vec3(0.83f, -0.51f, -0.18f));
    moon.color = glm::vec3(0.5f, 0.6f, 1.0f);
    moon.intensity = 0.55f; // dim: with no shadows it lights the whole room
    moon.glowObject = "R-09"; // [LT5] the window pane (SC3) glows with it
    s.lights.push_back(moon);

    // [LT3] The desk lamp on the nightstand (S2-04): a warm light that starts on and reaches across the room.
    // Its interaction (OB2) changes it by this name.
    Light lamp;
    lamp.type = Light::Point;
    lamp.name = "Desk lamp";
    lamp.position = glm::vec3(-0.43f, 1.40f, -1.77f); // the bulb, as placed above (AS2)
    lamp.color = glm::vec3(1.0f, 0.85f, 0.6f);
    lamp.intensity = 1.3f;   // softer than the oil lamp up close (the wall is 30 cm behind it),
    lamp.linear = 0.22f;     //   but it fades more slowly, so it still reaches the front of the room
    lamp.quadratic = 0.20f;
    lamp.glowObject = "S2-04"; // [LT5] its bulb, if the file gives it a glow, goes out and flickers with it
    s.lights.push_back(lamp);
}
