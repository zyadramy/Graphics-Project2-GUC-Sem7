#pragma once
// Interactions (IN1-IN6, OB1-OB4)
// E inspects the nearest object that's in range and in front of the player. The check uses the player,
// not the view camera, so it works the same in every view.
// While it runs the keys are locked, the camera flies to a close-up and the object animates on its
// interaction layer. Then it resets and the camera goes back. A 2nd E, T/F/G/P or a room switch ends it early.
// per-object numbers are in interactables()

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

// bt-write frame wa7ed men el animation fel interaction layer ba3d t seconds.
// el mafrood te5las w el object fe makano, bas el reset bey-clear el layer kda kda
using Animation = std::function<void(SceneObject& object, Scene& scene, float t, float seconds)>;

struct Interactable {
    std::string id;           // "S1-02" etc
    std::string name;         // shown in the hint, caps only (font has no lowercase)
    float distance = 2.0f;    // max distance on the floor, feet to object centre
    float angle = 30.0f;      // degrees each side of where the player faces
    glm::vec3 eye{0.0f};      // close-up camera pos, relative to the centre at rest
    glm::vec3 look{0.0f};     // what it looks at, same origin
    bool follow = false;      // el camera tefdal bossa 3al object w howa bey-move (el football)
    float seconds = 4.0f;
    Animation animate;
    std::string standInFor;   // only used if the scene doesn't have this id (alarm clock -> music box)
};

// smoothstep: 0 abl a, 1 ba3d b, w smooth fel nos
inline float easeBetween(float a, float b, float t)
{
    const float x = glm::clamp((t - a) / (b - a), 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

// TV (S1-01): flickers on, blue -> green -> red, fades out.
// el TV mesh wa7da bas fa kollaha bt-et-tint mesh el screen bas
inline void animateTv(SceneObject& tv, Scene&, float t, float seconds)
{
    static const char flicker[] = "0110100110111011"; // 0.05s steps over the first 0.8s
    float on = t < 0.8f ? (flicker[std::min((int)(t / 0.05f), 15)] == '1' ? 1.0f : 0.0f) : 1.0f;
    on *= 1.0f - easeBetween(seconds - 0.7f, seconds, t);

    const glm::vec3 blue(0.45f, 0.65f, 1.0f), green(0.45f, 1.0f, 0.5f), red(1.0f, 0.2f, 0.15f);
    glm::vec3 col = glm::mix(blue, green, easeBetween(1.0f, 1.8f, t));
    col = glm::mix(col, red, easeBetween(2.2f, 3.0f, t));
    tv.interaction.tint = glm::mix(glm::vec3(1.0f), col, on);
    tv.interaction.glow = col * (1.2f * on);
}

// rocking chair (S1-02) - bt-rock lewa7daha 3ala el runners w ba3den te-hda
inline void animateRockingChair(SceneObject& chair, Scene&, float t, float seconds)
{
    const float swing = 16.0f, period = 1.4f; // deg, sec
    const float k = easeBetween(0.0f, 0.3f, t) * std::max(0.0f, 1.0f - t / seconds);
    chair.interaction.rotation = glm::vec3(swing * k * std::sin(6.2831853f * t / period), 0.0f, 0.0f);
}

// picture frame (S1-03): lifts off the wall, slides 0.65m to show the message behind it, slides back.
// el frame 3al back wall fa x = m3 el 7eta, z = b3eed 3anha
inline void animatePictureFrame(SceneObject& frame, Scene&, float t, float seconds)
{
    const float lift = easeBetween(0.0f, 0.25f, t) - easeBetween(seconds - 0.25f, seconds, t);
    const float aside = easeBetween(0.25f, 1.25f, t) - easeBetween(seconds - 1.25f, seconds - 0.25f, t);
    frame.interaction.offset = glm::vec3(0.65f * aside, 0.0f, 0.03f * lift);
}

// mantel clock (S1-04): grows a bit on each of 3 chimes (with overshoot), then shrinks back.
// el pivot ta7t 3ashan tefdal 3al table w matetla3sh fel hawa
inline void animateMantelClock(SceneObject& clock, Scene&, float t, float seconds)
{
    float grow = 0.0f;
    for (int chime = 0; chime < 3; ++chime)
    {
        const float u = t - (0.4f + 1.0f * chime); // chimes at 0.4, 1.4, 2.4
        if (u > 0.0f)
            grow += 0.25f * (1.0f - std::exp(-7.0f * u) * std::cos(14.0f * u));
    }
    grow *= 1.0f - easeBetween(seconds - 0.8f, seconds, t);
    clock.interaction.scale = glm::vec3(1.0f + grow);
}

inline Light* lightNamed(Scene& scene, const std::string& name)
{
    for (Light& light : scene.lights)
        if (light.name == name)
            return &light;
    return nullptr;
}

// music box (S2-01) or the alarm clock: 2 full turns, ends facing the same way
inline void animateSpin(SceneObject& object, Scene&, float t, float seconds)
{
    object.interaction.rotation = glm::vec3(0.0f, 720.0f * easeBetween(0.0f, seconds, t), 0.0f);
}

// football (S2-02): bey-roll 1m 3ala +x w yerga3. el rotation 3ala 2ad ball 0.11m 3ashan mayeb2ash bey-slide
inline void animateFootball(SceneObject& ball, Scene&, float t, float seconds)
{
    const float radius = 0.11f;
    const float x = easeBetween(0.0f, 1.6f, t) - easeBetween(seconds - 1.8f, seconds - 0.2f, t);
    ball.interaction.offset = glm::vec3(x, 0.0f, 0.0f);
    ball.interaction.rotation = glm::vec3(0.0f, 0.0f, -glm::degrees(x / radius)); // +x roll = turn about -z
}

// jack-in-the-box (S2-03) or the duck: springs up to 1.6x height, wobbles, shrinks back
inline void animateSpringUp(SceneObject& object, Scene&, float t, float seconds)
{
    const float u = t - 0.3f;
    float grow = u > 0.0f ? 0.6f * (1.0f - std::exp(-6.0f * u) * std::cos(12.0f * u)) : 0.0f;
    grow *= 1.0f - easeBetween(seconds - 0.8f, seconds, t);
    object.interaction.scale = glm::vec3(1.0f + 0.4f * grow, 1.0f + grow, 1.0f + 0.4f * grow);
}

// desk lamp (S2-04): lamp + its point light stutter, go white -> green -> red, back to normal.
// el light bt-et8ayar men el interaction layer bas, fa law 8 2afletha hatefdal ma2foola
inline void animateDeskLamp(SceneObject& lamp, Scene& scene, float t, float seconds)
{
    static const char flicker[] = "1010011011101101"; // 0 = dim, 1 = on
    const float on = t < 0.8f ? (flicker[std::min((int)(t / 0.05f), 15)] == '1' ? 1.0f : 0.15f) : 1.0f;
    const float settle = easeBetween(seconds - 0.7f, seconds, t);

    const glm::vec3 green(0.5f, 1.0f, 0.45f), red(1.0f, 0.15f, 0.1f);
    glm::vec3 col = glm::mix(glm::vec3(1.0f), green, easeBetween(0.9f, 1.7f, t));
    col = glm::mix(col, red, easeBetween(2.1f, 2.9f, t));
    col = glm::mix(col, glm::vec3(1.0f), settle);
    const float bright = glm::mix(1.3f * on, 1.0f, settle);

    lamp.interaction.tint = col;
    lamp.interaction.glow = col * (0.5f * on * (1.0f - settle)); // matchGlowsToLights kills this if the light is off
    if (Light* light = lightNamed(scene, "Desk lamp"))
    {
        light->interaction.color = col;
        light->interaction.intensity = bright;
    }
}

// All 8 objects (4 per room) + the 2 stand-ins. eye/look are offsets from the bbox centre at rest.
// Distances/angles come from the layouts in docs/layouts/, the bedroom close-ups were tuned from renders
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
    //   id       name              dist    angle  eye                        look                       sec    anim
    add("S1-01", "TV",              2.5f,   30.0f, { 0.95f, 0.20f,  0.00f}, { 0.00f, 0.00f, 0.00f},   4.0f,  animateTv);
    add("S1-02", "ROCKING CHAIR",   2.0f,   35.0f, {-0.65f, 0.45f,  1.75f}, { 0.00f, 0.00f, 0.00f},   4.0f,  animateRockingChair);
    add("S1-03", "PICTURE FRAME",   3.0f,   25.0f, { 0.33f, -0.05f, 1.15f}, { 0.33f, 0.00f, 0.00f},   4.5f,  animatePictureFrame);
    add("S1-04", "MANTEL CLOCK",    1.0f,   30.0f, { 0.00f, 0.25f,  0.60f}, { 0.00f, 0.07f, 0.00f},   4.0f,  animateMantelClock);
    // bedroom. music box is only 28cm so the camera gets close (0.5m)
    add("S2-01", "MUSIC BOX",       1.5f,   30.0f, {-0.48f, 0.18f,  0.05f}, { 0.00f, 0.00f, 0.00f},   4.0f,  animateSpin);
    add("S2-02", "FOOTBALL",        2.0f,   35.0f, { 0.45f, 0.45f, -0.60f}, { 0.00f, 0.00f, 0.00f},   4.5f,  animateFootball);
    list.back().follow = true;
    add("S2-03", "JACK-IN-THE-BOX", 1.5f,   30.0f, { 0.00f, 0.35f,  0.85f}, { 0.00f, 0.10f, 0.00f},   4.0f,  animateSpringUp);
    add("S2-04", "DESK LAMP",       2.0f,   30.0f, { 0.35f, 0.20f,  1.35f}, { 0.00f, -0.05f, 0.00f},   4.0f,  animateDeskLamp);
    // stand-ins in case the sketchfab toys are missing.
    // duck camera is at its front-right, straight in front was inside the chair
    add("S2-10", "ALARM CLOCK",     1.5f,   30.0f, { 0.45f, 0.18f,  0.10f}, { 0.00f, 0.00f, 0.00f},   4.0f,  animateSpin);
    list.back().standInFor = "S2-01";
    add("S2-11", "RUBBER DUCK",     1.5f,   30.0f, { 0.55f, 0.35f,  0.55f}, { 0.00f, 0.08f, 0.00f},   4.0f,  animateSpringUp);
    list.back().standInFor = "S2-03";
    return list;
}

// point to segment distance (2D)
inline float distanceToSegment(glm::vec2 p, glm::vec2 a, glm::vec2 b)
{
    const glm::vec2 ab = b - a;
    const float len2 = glm::dot(ab, ab);
    const float t = len2 > 1e-8f ? glm::clamp(glm::dot(p - a, ab) / len2, 0.0f, 1.0f) : 0.0f;
    return glm::length(p - (a + ab * t));
}

class Interactions {
public:
    std::vector<Interactable> list = interactables();
    float moveSeconds = 0.8f; // camera fly in/out time

    // once per frame. Has to run before matchGlowsToLights (lamp glow) and before the player moves (key lock)
    void update(GLFWwindow* window, double now, Scene& scene, Player& player, const PlayerCameras& cameras,
                Views& views, Horror& horror)
    {
        step(glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS, now, scene, player, cameras, views, horror);
    }

    // lewa7do men update() 3ashan ne3raf ne-test men 8eir window
    void step(bool eDown, double now, Scene& scene, Player& player, const PlayerCameras& cameras, Views& views,
              Horror& horror)
    {
        const float dt = lastTime < 0.0 ? 0.0f : (float)std::min(now - lastTime, 0.1); // cap 3ashan law 7asal lag mayen2ezsh
        lastTime = now;
        const bool ePressed = eDown && !eWasDown;
        eWasDown = eDown;

        if (phase != Phase::Idle)
        {
            // law T/F/G et-dason w el interaction sha8ala -> reset w ne-roo7 lel view 3ala tool
            if (views.mode != View::Normal)
            {
                resetObject(scene, horror);
                end(player);
                return;
            }
            // P -> reset w el camera terga3 lel perspective el tany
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
            hint = candidate(scene, player);
            if (!ePressed || hint < 0)
                return;
            start(hint, scene, player, cameras, views, horror);
        }
        else if (ePressed && phase != Phase::MovingOut)
            moveBack(scene, horror); // tany E = stop badry

        const Interactable& item = list[active];
        SceneObject* object = scene.find(item.id);
        if (!object) // shouldn't happen, scene switch calls stop() first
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
                item.animate(*object, scene, elapsed, item.seconds);
        }

        if (phase == Phase::MovingIn)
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
        else if (phase == Phase::MovingOut)
        {
            pose = move.update(dt, cameras.playerView(player, scene));
            if (!move.running)
            {
                views.mode = returnView;
                end(player);
            }
        }
    }

    // ends it immediately (object reset, view restored). call before switching scenes
    void stop(Scene& scene, Player& player, Horror& horror, Views& views)
    {
        if (phase == Phase::Idle)
            return;
        resetObject(scene, horror);
        views.mode = returnView;
        end(player);
    }

    bool running() const { return phase != Phase::Idle; }

    CameraPose camera(const CameraPose& playerCamera) const { return running() ? pose : playerCamera; }

    // decided once when E is pressed so the model doesn't pop in/out halfway through the camera move
    bool hidesPlayer() const { return running() && hidePlayer; }

    // index el object elly E hate5taro dlwa2ty aw -1. el a2rab wa7ed elly gowa el distance w el angle
    int candidate(Scene& scene, const Player& player) const
    {
        const glm::vec2 feet(player.position.x, player.position.z);
        const glm::vec2 fwd(player.front().x, player.front().z); // already flat + normalized
        int best = -1;
        float bestDist = 0.0f;
        for (int i = 0; i < (int)list.size(); ++i)
        {
            const SceneObject* object = scene.find(list[i].id);
            if (!object || !object->visible)
                continue;
            if (!list[i].standInFor.empty() && scene.find(list[i].standInFor)) // real one exists, skip stand-in
                continue;
            const glm::vec3 c = object->centre();
            const glm::vec2 toObj = glm::vec2(c.x, c.z) - feet;
            const float d = glm::length(toObj);
            if (d > list[i].distance)
                continue;
            // angle test. law wa2feen fo2 el centre bezabt n3tbro facing
            if (d > 1e-4f && glm::dot(fwd, toObj / d) < std::cos(glm::radians(list[i].angle)))
                continue;
            if (best < 0 || d < bestDist)
            {
                best = i;
                bestDist = d;
            }
        }
        return best;
    }

    // stand-ins replace their object so they don't count twice
    int inspectedCount() const { return (int)inspected.size(); }
    int total() const
    {
        return (int)std::count_if(list.begin(), list.end(), [](const Interactable& item) { return item.standInFor.empty(); });
    }

    // call between Hud::begin() and Hud::end()
    void drawHud(Hud& hud, int width, int height) const
    {
        const float dot = width < 760 ? 2.0f : 3.0f, margin = 16.0f;
        const glm::vec4 panel(0.0f, 0.0f, 0.0f, 0.6f);

        // counter, top right. turns gold when everything's done
        const std::string count = "INSPECTED " + std::to_string(inspectedCount()) + "/" + std::to_string(total());
        const float countW = Hud::textWidth(count, dot);
        const float x = width - margin - countW;
        hud.rect(x - 3 * dot, margin - 2 * dot, countW + 6 * dot, 11 * dot, panel);
        hud.text(count, x, margin, dot,
                 inspectedCount() == total() ? glm::vec4(1.0f, 0.8f, 0.3f, 1.0f) : glm::vec4(0.9f, 0.9f, 0.85f, 0.9f));

        // el hint, btetla3 foo2 fel close-up 3ashan mat8atteesh 3al object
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
    int active = -1;          // index into list
    int hint = -1;
    float elapsed = 0.0f;
    double lastTime = -1.0;
    bool eWasDown = false;
    bool objectReset = true;
    bool hidePlayer = false;
    glm::vec3 restCentre{0.0f};
    CameraMove move;
    CameraPose pose;
    View returnView = View::Normal;
    PlayerCameras::Mode perspective = PlayerCameras::ThirdPerson; // to detect P
    std::set<std::string> inspected; // ids, so each one counts once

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

        horror.pause(item.id, true); // horror motion eases out before the close-up
        objectReset = false;
        inspected.insert(item.id);
        player.locked = true;
        elapsed = 0.0f;

        returnView = views.mode;
        views.mode = View::Normal;   // from top/front/side go to the normal view first
        perspective = cameras.mode;
        pose = cameras.current;      // start the move from the current camera
        move.start(pose, moveSeconds);
        phase = Phase::MovingIn;

        // ne5abby el player law el camera hat3ady gowah aw howa wa2ef ben el close-up w el object
        const CameraPose target = closeUp(item, object);
        const glm::vec3 lookPt = restCentre + item.look;
        auto flat = [](glm::vec3 v) { return glm::vec2(v.x, v.z); };
        const glm::vec2 feet = flat(player.position);
        const float r = 0.45f;
        hidePlayer = distanceToSegment(feet, flat(pose.position), flat(target.position)) < r ||
                     distanceToSegment(feet, flat(target.position), flat(lookPt)) < r;
        // ...or if the close-up can see them. for the football (follow) check along the whole roll too.
        // this only works because animateFootball only touches its own object
        hidePlayer = hidePlayer || seesPlayer(target, player);
        for (int i = 1; i < 10 && !hidePlayer && item.follow; ++i)
        {
            SceneObject moved = atRest;
            item.animate(moved, scene, item.seconds * i / 10.0f, item.seconds);
            hidePlayer = seesPlayer(lookAtPose(restCentre + item.eye, moved.centre() + item.look), player);
        }
    }

    // fe ay no2ta fel body gowa 42 deg men el forward beta3 el camera?
    // 42 covers the whole 16:9 frame at fov 45 (22.5 up/down, ~37.6 sideways)
    static bool seesPlayer(const CameraPose& camera, const Player& player)
    {
        const glm::vec3 front = camera.front();
        for (float height : {0.1f, 0.9f, 1.7f})
            for (float side : {-0.25f, 0.0f, 0.25f})
            {
                const glm::vec3 to = player.position + glm::vec3(0.0f, height, 0.0f) + player.right() * side - camera.position;
                const float len = glm::length(to);
                if (len > 1e-4f && glm::dot(front, to / len) > std::cos(glm::radians(42.0f)))
                    return true;
            }
        return false;
    }

    void moveBack(Scene& scene, Horror& horror)
    {
        resetObject(scene, horror);
        move.start(pose, moveSeconds);
        phase = Phase::MovingOut;
    }

    // clears the object's layer and all light layers (only one interaction writes them at a time),
    // then lets horror motion back in. runs once per interaction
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
