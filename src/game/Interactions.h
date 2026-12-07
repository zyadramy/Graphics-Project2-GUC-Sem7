#pragma once
// [IN1] The interaction system: one shared code path, with data per object (the table in interactables()
// below): each interactive object has its own E distance, viewing angle, close-up camera and animation.
// [IN2] E works only inside the object's distance AND viewing angle, tested on the floor plane from the
// player's position and yaw to the centre of the object's bounding box; the nearest such object wins.
// It uses the player, never the view camera, so E works the same in every view (team decision T11).
// [IN3] On E the movement keys lock and the camera moves to the object's close-up (CameraMove, CM3).
// From Top, Front or Side it first switches to the player's perspective view, then moves (T11).
// [IN4] After the animation, or on a second E press (T4), the object resets and the camera moves back
// to the view it came from. T, F, G, P or a view button ends a running interaction first (T11).
// While it runs, the object's horror motion is paused (Horror::pause, T10).
// [IN5] The "Press E" hint while an object can be inspected. [IN6] The objects-inspected counter.
// [OB1] Scene 1's four animations, each a different transformation, written only to the object's
// interaction layer: the TV changes colour, the rocking chair rotates, the picture frame slides aside
// (translation) and the mantel clock grows (scaling). [OB3] Their distances, angles and close-ups.
// [OB2] Scene 2's four, from its layout (ART2): the music box spins, the football rolls, the jack-in-the-box
// springs up and the desk lamp changes colour, with the alarm clock and the rubber duck as stand-ins.

#include <algorithm>
#include <cmath>
#include <functional>
#include <set>
#include <string>
#include <vector>

#ifndef GLAD_GL_H_
#include <glad/gl.h>
#endif
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "../engine/Scene.h"
#include "../ui/Hud.h"
#include "Cameras.h"
#include "Horror.h"
#include "Player.h"
#include "Views.h"

// [OB1] Writes one frame of an object's animation into its interaction layer (and a light's interaction
// layer, for Scene 2's desk lamp), `t` seconds after it started, out of `seconds`. It should end back at
// rest; the reset clears the layers anyway (IN4).
using Animation = std::function<void(SceneObject& object, Scene& scene, float t, float seconds)>;

// [IN1] One interactive object.
struct Interactable {
    std::string id;           // the object's id in its scene: "S1-02" (Scene 2's are S2- ids)
    std::string name;         // [IN5] for the hint, in capitals (the HUD font has no small letters)
    float distance = 2.0f;    // [IN2] metres, on the floor, from the player's feet to the object's centre
    float angle = 30.0f;      // [IN2] degrees either side of where the player faces
    glm::vec3 eye{0.0f};      // [IN3] the close-up camera's position, from the object's centre at rest (world axes)
    glm::vec3 look{0.0f};     // [IN3] the point it looks at, from the same centre
    bool follow = false;      // [IN3] true: it looks at the object's current centre plus `look`, so it turns to
                              // follow an object that moves away (the football, OB4); false: it holds still
    float seconds = 4.0f;     // [IN4] how long the animation plays
    Animation animate;        // [OB1]
    std::string standInFor;   // [OB2] a stand-in (ART2): it's interactive only while the scene has no object with
                              // this id (the alarm clock for the music box), and the counter doesn't count it twice
};

// 0 before a, 1 after b, easing in and out between them.
inline float easeBetween(float a, float b, float t)
{
    const float x = glm::clamp((t - a) / (b - a), 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

// [OB1] S1-01 TV, colour change: the screen flickers on, its glow shifts from cold blue through sickly
// green to blood red, then it fades out. The TV is one mesh (AS1), so the whole TV is tinted and glows.
inline void animateTv(SceneObject& tv, Scene&, float t, float seconds)
{
    static const char flicker[] = "0110100110111011"; // 0.05 s steps for the first 0.8 s: off (0) or on (1)
    float on = t < 0.8f ? (flicker[std::min((int)(t / 0.05f), 15)] == '1' ? 1.0f : 0.0f) : 1.0f;
    on *= 1.0f - easeBetween(seconds - 0.7f, seconds, t); // fades out, back to rest at the end

    const glm::vec3 blue(0.45f, 0.65f, 1.0f), green(0.45f, 1.0f, 0.5f), red(1.0f, 0.2f, 0.15f);
    glm::vec3 colour = glm::mix(blue, green, easeBetween(1.0f, 1.8f, t));
    colour = glm::mix(colour, red, easeBetween(2.2f, 3.0f, t));
    tv.interaction.tint = glm::mix(glm::vec3(1.0f), colour, on);
    tv.interaction.glow = colour * (1.2f * on); // [LT1] added on top of the lighting
}

// [OB1] S1-02 rocking chair, rotation: pushed by no one, it rocks hard about its runners' curve (the
// pivot, G8), on the model's own x axis like horror mode's rocking (HR4), and settles back to rest.
inline void animateRockingChair(SceneObject& chair, Scene&, float t, float seconds)
{
    const float swing = 16.0f, period = 1.4f; // degrees at the start, seconds per rock
    const float strength = easeBetween(0.0f, 0.3f, t) * std::max(0.0f, 1.0f - t / seconds);
    chair.interaction.rotation = glm::vec3(swing * strength * std::sin(6.2831853f * t / period), 0.0f, 0.0f);
}

// [OB1] S1-03 picture frame, translation: it lifts 3 cm off the wall, slides 0.65 m aside along it to show
// the message behind it (R-05), holds there, then slides back. Layer::offset is in world metres, and the
// frame hangs on the back wall, so x is along the wall and z away from it.
inline void animatePictureFrame(SceneObject& frame, Scene&, float t, float seconds)
{
    const float lift = easeBetween(0.0f, 0.25f, t) - easeBetween(seconds - 0.25f, seconds, t);
    const float aside = easeBetween(0.25f, 1.25f, t) - easeBetween(seconds - 1.25f, seconds - 0.25f, t);
    frame.interaction.offset = glm::vec3(0.65f * aside, 0.0f, 0.03f * lift);
}

// [OB1] S1-04 mantel clock, scaling: it grows a step with each of three chimes, springing a little past
// each size, then shrinks back. It grows from its base (the pivot, G8), so it stays on the table.
inline void animateMantelClock(SceneObject& clock, Scene&, float t, float seconds)
{
    float grow = 0.0f;
    for (int chime = 0; chime < 3; ++chime)
    {
        const float u = t - (0.4f + 1.0f * chime); // the chimes at 0.4, 1.4 and 2.4 s
        if (u > 0.0f)
            grow += 0.25f * (1.0f - std::exp(-7.0f * u) * std::cos(14.0f * u)); // a springy step up
    }
    grow *= 1.0f - easeBetween(seconds - 0.8f, seconds, t); // then back to its own size
    clock.interaction.scale = glm::vec3(1.0f + grow);
}

// [OB2] Scene 2's light, by its name in Scene2.h, or nullptr.
inline Light* lightNamed(Scene& scene, const std::string& name)
{
    for (Light& light : scene.lights)
        if (light.name == name)
            return &light;
    return nullptr;
}

// [OB2] S2-01 music box (or its stand-in, the alarm clock S2-10), rotation: it starts slowly, spins two full
// turns about its own vertical axis through its base centre (the pivot) and slows to a stop facing the way it
// started, so the end matches the reset.
inline void animateSpin(SceneObject& object, Scene&, float t, float seconds)
{
    object.interaction.rotation = glm::vec3(0.0f, 720.0f * easeBetween(0.0f, seconds, t), 0.0f);
}

// [OB2] S2-02 football, translation: it rolls 1 m toward +x along the floor and back, turning about the axis
// across its path (z) as a ball of 0.11 m radius would. The camera turns to follow it (Interactable::follow, OB4).
inline void animateFootball(SceneObject& ball, Scene&, float t, float seconds)
{
    const float radius = 0.11f;
    const float x = easeBetween(0.0f, 1.6f, t) - easeBetween(seconds - 1.8f, seconds - 0.2f, t); // metres
    ball.interaction.offset = glm::vec3(x, 0.0f, 0.0f);
    ball.interaction.rotation = glm::vec3(0.0f, 0.0f, -glm::degrees(x / radius)); // rolling toward +x turns it about -z
}

// [OB2] S2-03 jack-in-the-box (or its stand-in, the rubber duck S2-11), scaling: it springs up to 1.6 times its
// height, overshooting and wobbling like a spring, holds, then shrinks back. It grows from its base centre (the
// pivot), so it stays on the floor.
inline void animateSpringUp(SceneObject& object, Scene&, float t, float seconds)
{
    const float u = t - 0.3f;
    float grow = u > 0.0f ? 0.6f * (1.0f - std::exp(-6.0f * u) * std::cos(12.0f * u)) : 0.0f;
    grow *= 1.0f - easeBetween(seconds - 0.8f, seconds, t);
    object.interaction.scale = glm::vec3(1.0f + 0.4f * grow, 1.0f + grow, 1.0f + 0.4f * grow);
}

// [OB2] S2-04 desk lamp, colour change: the lamp and its light (the room's point light) stutter, then shift from
// warm white through sickly green to deep red, and fade back to normal. The light changes only through its
// interaction layer, so a lamp switched off with 8 stays dark and only the lamp's tint plays (LT5).
inline void animateDeskLamp(SceneObject& lamp, Scene& scene, float t, float seconds)
{
    static const char flicker[] = "1010011011101101"; // 0.05 s steps for the first 0.8 s: dim (0) or on (1)
    const float on = t < 0.8f ? (flicker[std::min((int)(t / 0.05f), 15)] == '1' ? 1.0f : 0.15f) : 1.0f;
    const float settle = easeBetween(seconds - 0.7f, seconds, t); // 0 while it plays, 1 back to normal

    const glm::vec3 green(0.5f, 1.0f, 0.45f), red(1.0f, 0.15f, 0.1f);
    glm::vec3 colour = glm::mix(glm::vec3(1.0f), green, easeBetween(0.9f, 1.7f, t));
    colour = glm::mix(colour, red, easeBetween(2.1f, 2.9f, t));
    colour = glm::mix(colour, glm::vec3(1.0f), settle);
    const float brightness = glm::mix(1.3f * on, 1.0f, settle);

    lamp.interaction.tint = colour;
    lamp.interaction.glow = colour * (0.5f * on * (1.0f - settle)); // [LT1] the whole lamp glows (one mesh or not);
                                                                     // matchGlowsToLights takes it off while 8 has it off
    if (Light* light = lightNamed(scene, "Desk lamp"))
    {
        light->interaction.color = colour;
        light->interaction.intensity = brightness;
    }
}

// [IN1] [OB3] Every interactive object, in both rooms. E only looks for the ones in the active scene, and
// the counter (IN6) counts them all, 4 per room. The eye and look points are from the object's bounding-box
// centre at rest, in world metres; the suggested distances and angles are in each room's layout in
// docs/layouts/. Scene 2's close-ups follow ART2's "Stand around" column. [OB4] The football's, the desk lamp's, the
// alarm clock's and the rubber duck's were set from renders of the placed models; the 2 toys' stay as suggested.
inline std::vector<Interactable> interactables()
{
    std::vector<Interactable> list;
    auto add = [&list](const char* id, const char* name, float distance, float angle, glm::vec3 eye, glm::vec3 look,
                       float seconds, Animation animate) {
        Interactable item;
        item.id = id;
        item.name = name;
        item.distance = distance;
        item.angle = angle;
        item.eye = eye;
        item.look = look;
        item.seconds = seconds;
        item.animate = animate;
        list.push_back(item);
    };
    //   id       name              distance angle   eye (from the centre)      look at (from the centre)  seconds  animation
    add("S1-01", "TV",              2.5f,   30.0f, { 0.95f, 0.20f,  0.00f}, { 0.00f, 0.00f, 0.00f},   4.0f,  animateTv);
    add("S1-02", "ROCKING CHAIR",   2.0f,   35.0f, {-0.65f, 0.45f,  1.75f}, { 0.00f, 0.00f, 0.00f},   4.0f,  animateRockingChair);
    add("S1-03", "PICTURE FRAME",   3.0f,   25.0f, { 0.33f, -0.05f, 1.15f}, { 0.33f, 0.00f, 0.00f},   4.5f,  animatePictureFrame);
    add("S1-04", "MANTEL CLOCK",    1.0f,   30.0f, { 0.00f, 0.25f,  0.60f}, { 0.00f, 0.07f, 0.00f},   4.0f,  animateMantelClock);
    // [OB2] Scene 2 (ART2): the camera stands in front of the drawer, 0.5 m from the music box (AS2: it's 28 cm
    // long, so it fills the close-up), about 0.9 m from the
    // football's path (and turns with it), in front of the jack-in-the-box, and between the bed and the drawer
    // for the lamp.
    add("S2-01", "MUSIC BOX",       1.5f,   30.0f, {-0.48f, 0.18f,  0.05f}, { 0.00f, 0.00f, 0.00f},   4.0f,  animateSpin);
    add("S2-02", "FOOTBALL",        2.0f,   35.0f, { 0.45f, 0.45f, -0.60f}, { 0.00f, 0.00f, 0.00f},   4.5f,  animateFootball);
    list.back().follow = true;
    add("S2-03", "JACK-IN-THE-BOX", 1.5f,   30.0f, { 0.00f, 0.35f,  0.85f}, { 0.00f, 0.10f, 0.00f},   4.0f,  animateSpringUp);
    add("S2-04", "DESK LAMP",       2.0f,   30.0f, { 0.35f, 0.20f,  1.35f}, { 0.00f, -0.05f, 0.00f},   4.0f,  animateDeskLamp);
    // [OB2] The Poly Haven stand-ins, if the Sketchfab toy isn't in (ART2, AS2): the alarm clock on the desk spins
    // instead of the music box, and the rubber duck grows instead of the jack-in-the-box. [AS2] The duck's camera
    // stands at its front right: straight in front of it, it was inside the school chair.
    add("S2-10", "ALARM CLOCK",     1.5f,   30.0f, { 0.45f, 0.18f,  0.10f}, { 0.00f, 0.00f, 0.00f},   4.0f,  animateSpin);
    list.back().standInFor = "S2-01";
    add("S2-11", "RUBBER DUCK",     1.5f,   30.0f, { 0.55f, 0.35f,  0.55f}, { 0.00f, 0.08f, 0.00f},   4.0f,  animateSpringUp);
    list.back().standInFor = "S2-03";
    return list;
}

// [IN2] The distance from p to the segment a-b, all on the floor plane.
inline float distanceToSegment(glm::vec2 p, glm::vec2 a, glm::vec2 b)
{
    const glm::vec2 ab = b - a;
    const float lengthSquared = glm::dot(ab, ab);
    const float t = lengthSquared > 1e-8f ? glm::clamp(glm::dot(p - a, ab) / lengthSquared, 0.0f, 1.0f) : 0.0f;
    return glm::length(p - (a + ab * t));
}

class Interactions {
public:
    std::vector<Interactable> list = interactables();
    float moveSeconds = 0.8f; // [IN3] [IN4] how long the camera takes to move in, and back

    // Call once per frame, before matchGlowsToLights (so a light an animation changes shows on its glow
    // at once) and before the player moves (so E locks the keys at once), with glfwGetTime().
    void update(GLFWwindow* window, double now, Scene& scene, Player& player, const PlayerCameras& cameras,
                Views& views, Horror& horror)
    {
        step(glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS, now, scene, player, cameras, views, horror);
    }

    // The same as update(), with E's state given: for a test.
    void step(bool eDown, double now, Scene& scene, Player& player, const PlayerCameras& cameras, Views& views,
              Horror& horror)
    {
        const float dt = lastTime < 0.0 ? 0.0f : (float)std::min(now - lastTime, 0.1); // a long stall doesn't jump
        lastTime = now;
        const bool ePressed = eDown && !eWasDown; // once per press, not every frame while it's held
        eWasDown = eDown;

        if (phase != Phase::Idle)
        {
            // [T11] T, F or G (a key or a button) during the interaction: the object resets and that view
            // shows at once (it has its own camera, so there's nothing to move back).
            if (views.mode != View::Normal)
            {
                resetObject(scene, horror);
                end(player);
                return;
            }
            // [T11] P: the object resets and the camera moves back to the other perspective.
            if (cameras.mode != perspective)
            {
                perspective = cameras.mode;
                returnView = View::Normal;
                if (phase != Phase::MovingOut)
                    moveBack(scene, horror);
            }
        }

        hint = -1;
        if (phase == Phase::Idle)
        {
            hint = candidate(scene, player); // [IN5]
            if (!ePressed || hint < 0)
                return;
            start(hint, scene, player, cameras, views, horror);
        }
        else if (ePressed && phase != Phase::MovingOut)
            moveBack(scene, horror); // [T4] a second E ends it early

        const Interactable& item = list[active];
        SceneObject* object = scene.find(item.id);
        if (!object) // the scene changed under it: a scene switch should call stop() first (NV4)
        {
            resetObject(scene, horror);
            end(player);
            return;
        }

        if (phase == Phase::Playing)
        {
            elapsed += dt;
            if (elapsed >= item.seconds)
                moveBack(scene, horror);
            else
                item.animate(*object, scene, elapsed, item.seconds); // [OB1]
        }

        if (phase == Phase::MovingIn) // [IN3]
        {
            pose = move.update(dt, closeUp(item, *object));
            if (!move.running)
            {
                phase = Phase::Playing;
                elapsed = 0.0f;
            }
        }
        else if (phase == Phase::Playing)
            pose = closeUp(item, *object);
        else if (phase == Phase::MovingOut) // [IN4] back to the player's camera, then the view it came from
        {
            pose = move.update(dt, cameras.playerView(player, scene));
            if (!move.running)
            {
                views.mode = returnView;
                end(player);
            }
        }
    }

    // Ends a running interaction at once: the object resets, the player's camera is back and so is the view
    // E was pressed in (Top, Front or Side stay as they were, T7). Call it before switching scenes (NV4, T11).
    void stop(Scene& scene, Player& player, Horror& horror, Views& views)
    {
        if (phase == Phase::Idle)
            return;
        resetObject(scene, horror);
        views.mode = returnView;
        end(player);
    }

    bool running() const { return phase != Phase::Idle; }

    // [IN3] [IN4] The camera to draw this frame: the interaction's while it runs, otherwise the player's.
    CameraPose camera(const CameraPose& playerCamera) const { return running() ? pose : playerCamera; }

    // [PL2] Hide the player model during this interaction? Decided once, when E is pressed: yes if the
    // camera's way in passes through the player, the player stands between the close-up and the object, or
    // the close-up would see them (TS2). Never switched halfway, so the model doesn't pop in or out while the camera moves.
    bool hidesPlayer() const { return running() && hidePlayer; }

    // [IN2] The object E would inspect now, as an index into `list`, or -1: of the objects in this scene
    // whose distance and viewing angle both hold, the nearest. All on the floor plane (y ignored), from
    // the player's feet and yaw to the centre of the object's bounding box.
    int candidate(Scene& scene, const Player& player) const
    {
        const glm::vec2 feet(player.position.x, player.position.z);
        const glm::vec2 forward(player.front().x, player.front().z); // already flat and 1 long
        int best = -1;
        float bestDistance = 0.0f;
        for (int i = 0; i < (int)list.size(); ++i)
        {
            const SceneObject* object = scene.find(list[i].id);
            if (!object || !object->visible)
                continue;
            if (!list[i].standInFor.empty() && scene.find(list[i].standInFor)) // [OB2] the real one is in
                continue;
            const glm::vec3 centre = object->centre();
            const glm::vec2 toObject = glm::vec2(centre.x, centre.z) - feet;
            const float distance = glm::length(toObject);
            if (distance > list[i].distance)
                continue;
            // Within the angle: the cosine of the angle between where the player faces and the object.
            // Standing on the object's centre there's no direction to test, so that counts as facing it.
            if (distance > 1e-4f && glm::dot(forward, toObject / distance) < std::cos(glm::radians(list[i].angle)))
                continue;
            if (best < 0 || distance < bestDistance)
            {
                best = i;
                bestDistance = distance;
            }
        }
        return best;
    }

    // [IN6] How many different objects have been inspected, of all of them in both rooms. A stand-in counts
    // in place of the object it stands in for, which isn't in its scene then (OB2), so it isn't counted twice.
    int inspectedCount() const { return (int)inspected.size(); }
    int total() const
    {
        return (int)std::count_if(list.begin(), list.end(), [](const Interactable& item) { return item.standInFor.empty(); });
    }

    // [IN5] [IN6] The hint and the counter. Call it between Hud::begin() and Hud::end().
    void drawHud(Hud& hud, int width, int height) const
    {
        const float dot = width < 760 ? 2.0f : 3.0f, margin = 16.0f;
        const glm::vec4 panel(0.0f, 0.0f, 0.0f, 0.6f);

        // [IN6] Top right; gold once every object has been inspected.
        const std::string count = "INSPECTED " + std::to_string(inspectedCount()) + "/" + std::to_string(total());
        const float countW = Hud::textWidth(count, dot);
        const float x = width - margin - countW;
        hud.rect(x - 3 * dot, margin - 2 * dot, countW + 6 * dot, 11 * dot, panel);
        hud.text(count, x, margin, dot,
                 inspectedCount() == total() ? glm::vec4(1.0f, 0.8f, 0.3f, 1.0f) : glm::vec4(0.9f, 0.9f, 0.85f, 0.9f));

        // [IN5] What E does now: below the middle of the window, or at the top during a close-up, so the
        // object stays in view.
        std::string text;
        float ty = std::round(height * 0.62f);
        if (phase == Phase::Idle && hint >= 0)
            text = "PRESS E TO INSPECT THE " + list[hint].name;
        else if (phase == Phase::MovingIn || phase == Phase::Playing)
        {
            text = "PRESS E TO GO BACK";
            ty = margin;
        }
        if (text.empty())
            return;
        const float textW = Hud::textWidth(text, dot);
        const float tx = std::round((width - textW) * 0.5f);
        hud.rect(tx - 3 * dot, ty - 2 * dot, textW + 6 * dot, 11 * dot, panel);
        hud.text(text, tx, ty, dot, glm::vec4(1.0f, 0.95f, 0.8f, 1.0f));
    }

private:
    enum class Phase { Idle, MovingIn, Playing, MovingOut };
    Phase phase = Phase::Idle;
    int active = -1;          // the running interaction, as an index into list
    int hint = -1;            // [IN5] the object E would inspect now, or -1
    float elapsed = 0.0f;     // seconds since the animation started
    double lastTime = -1.0;
    bool eWasDown = false;
    bool objectReset = true;  // the running object's layers are already back to rest
    bool hidePlayer = false;
    glm::vec3 restCentre{0.0f};             // the object's centre at rest, for its close-up
    CameraMove move;                        // [CM3]
    CameraPose pose;                        // the camera drawn this frame while it runs
    View returnView = View::Normal;         // [IN4] the view to go back to
    PlayerCameras::Mode perspective = PlayerCameras::ThirdPerson; // to notice P (T11)
    std::set<std::string> inspected;        // [IN6] by id, so each object counts once

    // [IN3] The close-up: from the object's eye point, looking at its look point.
    CameraPose closeUp(const Interactable& item, const SceneObject& object) const
    {
        const glm::vec3 centre = item.follow ? object.centre() : restCentre;
        return lookAtPose(restCentre + item.eye, centre + item.look);
    }

    void start(int index, Scene& scene, Player& player, const PlayerCameras& cameras, Views& views, Horror& horror)
    {
        active = index;
        const Interactable& item = list[index];
        SceneObject& object = *scene.find(item.id);
        SceneObject atRest = object;
        atRest.interaction.clear();
        atRest.horror.clear();
        restCentre = atRest.centre();

        horror.pause(item.id, true); // [T10] its horror motion eases back to rest before the close-up
        objectReset = false;
        inspected.insert(item.id);   // [IN6]
        player.locked = true;        // [IN3] the movement keys do nothing until it's over
        elapsed = 0.0f;

        returnView = views.mode;     // [IN4] the view to go back to
        views.mode = View::Normal;   // [T11] from Top, Front or Side: the player's perspective view first
        perspective = cameras.mode;
        pose = cameras.current;      // the player's camera: the move starts where the picture is
        move.start(pose, moveSeconds);
        phase = Phase::MovingIn;

        // [PL2] Hide the player model if the camera's way in passes through them, or they stand between
        // the close-up and the object.
        const CameraPose target = closeUp(item, object);
        const glm::vec3 lookPoint = restCentre + item.look;
        auto flat = [](glm::vec3 v) { return glm::vec2(v.x, v.z); };
        const glm::vec2 feet = flat(player.position);
        const float bodyRadius = 0.45f;
        hidePlayer = distanceToSegment(feet, flat(pose.position), flat(target.position)) < bodyRadius ||
                     distanceToSegment(feet, flat(target.position), flat(lookPoint)) < bodyRadius;
        // [TS2] Or the close-up would see them, standing beside or past the object: its pose, and for one that turns
        // to follow its object (the football, OB4) the poses along the animation too (a follow animation must
        // change only its object, as animateFootball does).
        hidePlayer = hidePlayer || seesPlayer(target, player);
        for (int i = 1; i < 10 && !hidePlayer && item.follow; ++i)
        {
            SceneObject moved = atRest;
            item.animate(moved, scene, item.seconds * i / 10.0f, item.seconds);
            hidePlayer = seesPlayer(lookAtPose(restCentre + item.eye, moved.centre() + item.look), player);
        }
    }

    // [TS2] Is any part of the player's body (feet to head, both sides) within 42 degrees of where the camera looks?
    // That cone holds the whole picture at 16:9 (the 45-degree view is 22.5 degrees up and down and 37.6 to the sides).
    static bool seesPlayer(const CameraPose& camera, const Player& player)
    {
        const glm::vec3 front = camera.front();
        for (float height : {0.1f, 0.9f, 1.7f})
            for (float side : {-0.25f, 0.0f, 0.25f})
            {
                const glm::vec3 to = player.position + glm::vec3(0.0f, height, 0.0f) + player.right() * side - camera.position;
                const float length = glm::length(to);
                if (length > 1e-4f && glm::dot(front, to / length) > std::cos(glm::radians(42.0f)))
                    return true;
            }
        return false;
    }

    // [IN4] The animation is over (or E, P or a view key ended it): the object resets now and the camera
    // moves back from where it is.
    void moveBack(Scene& scene, Horror& horror)
    {
        resetObject(scene, horror);
        move.start(pose, moveSeconds);
        phase = Phase::MovingOut;
    }

    // [IN4] Clears the object's interaction layer, so it's exactly as it was, and every light's
    // interaction layer (only interactions write them, one at a time). Then its horror motion eases back
    // in (T10). Only once per interaction.
    void resetObject(Scene& scene, Horror& horror)
    {
        if (objectReset)
            return;
        if (SceneObject* object = scene.find(list[active].id))
            object->interaction.clear();
        for (Light& light : scene.lights)
            light.interaction.clear();
        horror.pause(list[active].id, false);
        objectReset = true;
    }

    void end(Player& player)
    {
        phase = Phase::Idle;
        player.locked = false;
    }
};
