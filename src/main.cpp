// [G1] The window, an OpenGL 3.3 core context and the render loop, with depth testing.
// [G7] Draws Scene 1's models through src/model/model.h, using G5's Scene (src/engine/Scene.h).
// [PL1] Draws the player model (src/game/PlayerModel.h). [PL2] It follows the player and faces the yaw.
// [AU1] [AU2] The audio (src/audio/Audio.h): the background music, the horror layer and the sound
// effects, picked each frame by src/game/GameSounds.h.
// [NV1-NV3] [SC4] [CM1-CM3] Moves the player with the keys (src/game/Player.h) and places the first- or
// third-person camera (src/game/Cameras.h). P (through Views) switches first and third person.
// [HR1] H toggles horror mode (src/game/Horror.h): [HR4] objects move, [HR2] the camera shakes, [HR3] the lights change,
// [HR5] fog and a vignette close in.
// [LT6] L cycles the light looks (src/game/LightEffects.h).
// [G10] [VW1-VW4] Draws the HUD over the scene (src/ui/Hud.h) with the four view buttons, and switches
// to the Top, Front and Side cameras (src/game/Views.h).
// [LT1-LT5] Lights the models with the room's lights and the phone flashlight (src/engine/Lighting.h).
// [SC3] Adds the room shell (floor, walls, ceiling, window) to the room (src/game/RoomShell.h).
// [IN1-IN6] [OB1] E inspects the object in reach (src/game/Interactions.h): the camera moves in, the object
// animates and resets, and the camera moves back. The HUD shows the "Press E" hint and the counter.
// [NV4] Keys 1 and 2 switch between Scene 1 and Scene 2 (src/game/SceneSwitch.h); [SC2] Scene 2 is the
// bedroom (src/game/Scene2.h).
#define GLAD_GL_IMPLEMENTATION
#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <filesystem>
#include <iostream>

#include "model/shader.h"
#include "audio/Audio.h" // [AU1]
#include "game/GameSounds.h" // [AU2]
#include "engine/Scene.h"
#include "engine/Lighting.h" // [LT1]
#include "game/Scene1.h"
#include "game/PlayerModel.h"
#include "game/Horror.h"
#include "game/LightEffects.h" // [LT6]
#include "ui/Hud.h"       // [G10]
#include "game/Views.h"   // [VW1-VW4]
#include "game/Player.h"  // [NV1]
#include "game/Cameras.h" // [CM1]
#include "game/RoomShell.h" // [SC3]
#include "game/Interactions.h" // [IN1-IN6]
#include "game/Scene2.h"      // [SC2]
#include "game/SceneSwitch.h" // [NV4]

static int framebufferWidth = 1280;
static int framebufferHeight = 720;

// Keeps the picture the size of the window when it's resized.
static void onFramebufferResize(GLFWwindow*, int width, int height)
{
    framebufferWidth = width;
    framebufferHeight = height;
    glViewport(0, 0, width, height);
}

static void onGlfwError(int code, const char* description)
{
    std::cerr << "GLFW error " << code << ": " << description << std::endl;
}

// The model and shader paths are relative to the repo root. If the game was started from the build
// folder (for example by VS Code's Run button), move up to the repo root.
static void moveToRepoRoot()
{
    namespace fs = std::filesystem;
    if (!fs::exists("assets") && fs::exists("../assets"))
        fs::current_path("..");
}

int main()
{
    moveToRepoRoot();

    glfwSetErrorCallback(onGlfwError);
    if (!glfwInit())
    {
        std::cerr << "Failed to init GLFW" << std::endl;
        return -1;
    }

    // OpenGL 3.3 core, as the spec asks and as our #version 330 core shaders need.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(framebufferWidth, framebufferHeight, "Nobody Home", nullptr, nullptr);
    if (!window)
    {
        std::cerr << "Failed to create the window (OpenGL 3.3 core)" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // vsync

    if (gladLoadGL(glfwGetProcAddress) == 0)
    {
        std::cerr << "Failed to initialize the OpenGL context" << std::endl;
        glfwTerminate();
        return -1;
    }
    std::cout << "OpenGL " << glGetString(GL_VERSION) << " on " << glGetString(GL_RENDERER) << std::endl;

    // On high-DPI screens the framebuffer can be bigger than the window, so ask for its real size.
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glfwSetFramebufferSizeCallback(window, onFramebufferResize);

    glEnable(GL_DEPTH_TEST);

    Shader modelShader("src/shaders/model.vert", "src/shaders/model.frag");

    // [NV4] Both rooms load at startup (G5), so 1 and 2 switch at once. They stay two fixed objects for the
    // whole run: LightEffects keeps each room's light values by its address.
    double loadStart = glfwGetTime();
    Scene livingRoom, bedroom;
    loadScene1(livingRoom);
    addLivingRoomShell(livingRoom); // [SC3] the floor, walls, ceiling and window
    loadScene2(bedroom);            // [SC2] with its shell; D's models are skipped until they're in (AS2)
    std::cout << livingRoom.name << ": " << livingRoom.objects.size() << " models, " << bedroom.name << ": "
              << bedroom.objects.size() << " models, loaded in " << (int)((glfwGetTime() - loadStart) * 1000.0)
              << " ms" << std::endl;

    // [PL1] The player model.
    PlayerModel player;
    player.load("assets/models/middle_aged_man_looking_at_a_phone/scene.gltf");

    // [NV1] The player, starting at the room's spawn point. [CM1-CM3] Their cameras, in third person.
    Player walker;
    walker.spawnAt(livingRoom);
    PlayerCameras cameras;
    FrameClock frameClock; // [G9]

    // [HR1] Horror mode, off at the start.
    Horror horror;

    // [IN1-IN6] E and the interactive objects (OB1): Scene 1's four, and Scene 2's once they're in the list.
    Interactions interactions;

    // [AU1] The sound engine and its looping background music. With no audio device the game runs silently.
    Audio audio;
    if (!audio.start())
        std::cout << "No audio device found: playing without sound" << std::endl;
    GameSounds sounds; // [AU2] the sounds of what changes each frame

    // [G10] [VW1-VW4] The HUD layer, and the four views with their buttons.
    Hud hud;
    hud.init();
    Views views;
    views.togglePerspective = [&cameras] { cameras.togglePerspective(); }; // [VW5] P and the Perspective button
    hideShellInViews(views); // [SC3] Top hides the ceiling, Front the front wall, Side the right wall

    // [LT1-LT5] The lights' on/off keys 7, 8 and 9 (by Light::Type), kept outside the rooms so they
    // stay as they are after a room switch, and the phone flashlight, which belongs to the player.
    bool lightsOn[3] = {true, true, true};
    Light flashlight = makeFlashlight();
    LightEffects lightEffects; // [LT6] the L key's look, shared by both rooms
    SceneSwitch rooms(livingRoom, bedroom); // [NV4] 1 and 2; the game starts in the living room

    while (!glfwWindowShouldClose(window))
    {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);
        views.update(window, framebufferWidth, framebufferHeight); // [VW1] T, F, G, P and clicks on the buttons
        handleLightKeys(window, lightsOn);                         // [LT5] 7, 8 and 9
        lightEffects.handleKey(window, glfwGetTime());             // [LT6] L
        // [NV4] 1 and 2 switch rooms; everything below uses the room shown now.
        rooms.handleKeys(window, glfwGetTime(), walker, cameras, horror, interactions, views);
        Scene& scene = rooms.active();
        lightEffects.update(scene, glfwGetTime());                 // [LT6] sets the lights' base colours

        // [HR1, HR4] H toggles horror mode; it moves the active scene's objects on their own.
        horror.handleKey(window);
        horror.update(scene, glfwGetTime(), walker.position); // [HR4] the bedroom's doll turns to the player
        horror.updateLights(scene, flashlight); // [HR3] red lights, flickering lamps, failing flashlight
        // [IN1-IN4] E inspects the object in reach: it locks the keys, pauses the object's horror motion (T10),
        // moves the camera in, plays the animation, resets the object and moves the camera back.
        interactions.update(window, glfwGetTime(), scene, walker, cameras, views, horror);
        matchGlowsToLights(scene, lightsOn); // [LT5] the lamp's flame and the window follow their lights

        // [G9] [NV1-NV3] [SC4] Move and turn the player by this frame's time, then place the camera.
        const float dt = frameClock.tick();
        walker.update(window, dt, scene);
        cameras.update(dt, walker, scene);
        // [AU2] The sounds of what just happened (steps, bumps, views, rooms, horror, lights, E), and the
        // horror layer under the music, which swells with horror mode.
        for (Sfx s : sounds.update(PlayerInput::read(window), dt, glfwGetTime(), walker, scene, views, cameras, horror,
                                   interactions, lightsOn, int(lightEffects.look)))
            audio.play(s);
        audio.setHorror(horror.strength());
        const CameraPose camera = interactions.camera(cameras.current); // [IN3] [IN4] the close-up while E runs
        const glm::mat4 view = camera.view();
        // [PL2] Hidden only in first person, and while an interaction's camera would pass through it.
        player.visible = cameras.showPlayerModel(walker) && !interactions.hidesPlayer();
        const glm::vec3 playerPosition = walker.position; // this frame's position and yaw, for the model
        const float playerYaw = walker.yaw;

        glClearColor(0.02f, 0.02f, 0.03f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (framebufferWidth > 0 && framebufferHeight > 0) // 0 while the window is minimized
        {
            float aspect = (float)framebufferWidth / (float)framebufferHeight;
            modelShader.use();
            modelShader.setMat4("projection", glm::perspective(glm::radians(45.0f), aspect, 0.05f, 50.0f));
            modelShader.setMat4("view", horror.shake() * view); // [HR2] the shake is the identity when horror mode is off
            uploadAtmosphere(modelShader, horror.strength(), !views.ortho(), framebufferWidth, framebufferHeight); // [HR5] fog (not in Top, Front, Side) and vignette
            if (views.ortho()) // [VW2-VW4] Top, Front and Side: the view's own camera, framing the whole room
            {
                modelShader.setMat4("projection", views.projection(scene, framebufferWidth, framebufferHeight));
                modelShader.setMat4("view", horror.shake() * views.view(scene)); // [HR2]
            }
            // [LT4] The flashlight: from the phone, where the player looks (yaw and pitch), never the camera.
            aimFlashlight(flashlight, player.phonePosition(walker.position, walker.yaw), walker.lookDirection());
            // [LT1] The lights, and the camera position for the highlights (in Top, Front and Side, the view's own).
            uploadLights(modelShader, scene, flashlight, lightsOn,
                         views.ortho() ? cameraPosition(views.view(scene)) : camera.position);
            views.beginDraw(scene, player); // [VW2-VW4] hides the view's walls; keeps the player shown
            player.draw(modelShader, playerPosition, playerYaw); // before the room, which draws its glass last
            scene.draw(modelShader);
            views.endDraw();

            // [G10] The HUD, after the 3D scene: the view buttons (VW1).
            hud.begin(framebufferWidth, framebufferHeight);
            views.drawHud(hud, framebufferWidth);
            lightEffects.drawHud(hud, glfwGetTime()); // [LT6] the look's name, for 2 s after L
            rooms.drawHud(hud, glfwGetTime());        // [NV4] the room's name, for 2 s after 1 or 2
            interactions.drawHud(hud, framebufferWidth, framebufferHeight); // [IN5] the hint, [IN6] the counter
            hud.end();
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
