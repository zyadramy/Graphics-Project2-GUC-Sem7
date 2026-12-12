// Nobody Home - DMET502 Project 2
// main loop: window + GL 3.3 core, loads both rooms, then every frame handles input, updates the
// game systems (game/), and draws the scene + HUD.
// Controls: WASD/arrows move, P 1st/3rd person, T F G views, E inspect, H horror, L light look,
// 7 8 9 lights, 1 2 rooms, Esc quit
#define GLAD_GL_IMPLEMENTATION
#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <filesystem>
#include <iostream>

#include "model/shader.h"
#include "audio/Audio.h"
#include "game/GameSounds.h"
#include "engine/Scene.h"
#include "engine/Lighting.h"
#include "game/Scene1.h"
#include "game/PlayerModel.h"
#include "game/Horror.h"
#include "game/LightEffects.h"
#include "ui/Hud.h"
#include "game/Views.h"
#include "game/Player.h"
#include "game/Cameras.h"
#include "game/RoomShell.h"
#include "game/Interactions.h"
#include "game/Scene2.h"
#include "game/SceneSwitch.h"

static int fbWidth = 1280;
static int fbHeight = 720;

static void onFramebufferResize(GLFWwindow*, int width, int height)
{
    fbWidth = width;
    fbHeight = height;
    glViewport(0, 0, width, height);
}

static void onGlfwError(int code, const char* description)
{
    std::cerr << "GLFW error " << code << ": " << description << std::endl;
}

// el paths relative lel repo root, fa law el game etfata7 men build/ (zay VS Code run button) netla3 folder wa7ed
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

    // 3.3 core 3ashan el spec 3ayza keda w el shaders #version 330
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(fbWidth, fbHeight, "Nobody Home", nullptr, nullptr);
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

    // 3ala high DPI screens el framebuffer momken yeb2a akbar men el window
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    glViewport(0, 0, fbWidth, fbHeight);
    glfwSetFramebufferSizeCallback(window, onFramebufferResize);

    glEnable(GL_DEPTH_TEST);

    Shader modelShader("src/shaders/model.vert", "src/shaders/model.frag");

    // bn-load el 2 rooms mara wa7da fel awel 3ashan 1/2 yeshta8alo 3ala tool.
    // mamnoo3 yet7arako fel memory ba3d keda (LightEffects shayla pointers 3aleihom)
    double t0 = glfwGetTime();
    Scene livingRoom, bedroom;
    loadScene1(livingRoom);
    addLivingRoomShell(livingRoom);
    loadScene2(bedroom);            // adds its own shell
    std::cout << livingRoom.name << ": " << livingRoom.objects.size() << " models, " << bedroom.name << ": "
              << bedroom.objects.size() << " models, loaded in " << (int)((glfwGetTime() - t0) * 1000.0)
              << " ms" << std::endl;

    PlayerModel player;
    player.load("assets/models/middle_aged_man_looking_at_a_phone/scene.gltf");

    Player walker;
    walker.spawnAt(livingRoom);
    PlayerCameras cameras;
    FrameClock frameClock;

    Horror horror;

    Interactions interactions;

    // law mafeesh audio device el game yekammel men 8eir sot
    Audio audio;
    if (!audio.start())
        std::cout << "No audio device found: playing without sound" << std::endl;
    GameSounds sounds;

    Hud hud;
    hud.init();
    Views views;
    views.togglePerspective = [&cameras] { cameras.togglePerspective(); };
    hideShellInViews(views);

    // 7/8/9 barra el rooms 3ashan mayetmase7oosh lama net2ell men room le room. el flashlight beta3et el player
    bool lightsOn[3] = {true, true, true};
    Light flashlight = makeFlashlight();
    LightEffects lightEffects;
    SceneSwitch rooms(livingRoom, bedroom);

    while (!glfwWindowShouldClose(window))
    {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);
        views.update(window, fbWidth, fbHeight);
        handleLightKeys(window, lightsOn);
        lightEffects.handleKey(window, glfwGetTime());
        // el room switch el awel, kol 7aga ba3do btesta5dem el room el 7alya
        rooms.handleKeys(window, glfwGetTime(), walker, cameras, horror, interactions, views);
        Scene& scene = rooms.active();
        lightEffects.update(scene, glfwGetTime());

        horror.handleKey(window);
        horror.update(scene, glfwGetTime(), walker.position); // player pos for the doll
        horror.updateLights(scene, flashlight);
        // lazem abl ma el player yet7arak 3ashan E te2fel el keys fe nafs el frame
        interactions.update(window, glfwGetTime(), scene, walker, cameras, views, horror);
        matchGlowsToLights(scene, lightsOn);

        const float dt = frameClock.tick();
        walker.update(window, dt, scene);
        cameras.update(dt, walker, scene);
        for (Sfx s : sounds.update(PlayerInput::read(window), dt, glfwGetTime(), walker, scene, views, cameras, horror,
                                   interactions, lightsOn, int(lightEffects.look)))
            audio.play(s);
        audio.setHorror(horror.strength());
        const CameraPose camera = interactions.camera(cameras.current); // close-up while E is running
        const glm::mat4 view = camera.view();
        // mesh bayen fel first person, aw law camera el interaction hat3ady gowah
        player.visible = cameras.showPlayerModel(walker) && !interactions.hidesPlayer();
        const glm::vec3 playerPos = walker.position;
        const float playerYaw = walker.yaw;

        glClearColor(0.02f, 0.02f, 0.03f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (fbWidth > 0 && fbHeight > 0) // 0 when minimized
        {
            float aspect = (float)fbWidth / (float)fbHeight;
            modelShader.use();
            modelShader.setMat4("projection", glm::perspective(glm::radians(45.0f), aspect, 0.05f, 50.0f));
            modelShader.setMat4("view", horror.shake() * view); // shake() is identity when horror is off
            uploadAtmosphere(modelShader, horror.strength(), !views.ortho(), fbWidth, fbHeight);
            if (views.ortho())
            {
                modelShader.setMat4("projection", views.projection(scene, fbWidth, fbHeight));
                modelShader.setMat4("view", horror.shake() * views.view(scene));
            }
            // el flashlight tal3a men el phone w bt-follow el yaw/pitch mesh el camera
            aimFlashlight(flashlight, player.phonePosition(walker.position, walker.yaw), walker.lookDirection());
            uploadLights(modelShader, scene, flashlight, lightsOn,
                         views.ortho() ? cameraPosition(views.view(scene)) : camera.position);
            views.beginDraw(scene, player);
            player.draw(modelShader, playerPos, playerYaw); // abl el room 3ashan el room btersem el glass fel a5er
            scene.draw(modelShader);
            views.endDraw();

            hud.begin(fbWidth, fbHeight);
            views.drawHud(hud, fbWidth);
            lightEffects.drawHud(hud, glfwGetTime());
            rooms.drawHud(hud, glfwGetTime());
            interactions.drawHud(hud, fbWidth, fbHeight);
            hud.end();
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
