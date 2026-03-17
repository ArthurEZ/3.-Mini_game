#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <learnopengl/filesystem.h>
#include <learnopengl/shader_m.h>
#include <learnopengl/camera.h>
#include <learnopengl/model.h>

#include <iostream>
#include <vector>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);

// settings
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// --- GAME STATE VARIABLES ---
// Player (Spaceship)
glm::vec3 startPos = glm::vec3(0.0f, 5.0f, 0.0f);
glm::vec3 playerPos = startPos;
float playerYaw = 0.0f;
float playerSpeed = 15.0f;
float turnSpeed = 2.0f;

// Items (Wine Bottles to collect)
struct Item {
    glm::vec3 position;
    bool active;
};
std::vector<Item> items;
int score = 0;

// Enemies (Drones to dodge)
struct Enemy {
    glm::vec3 position;
};
std::vector<Enemy> enemies;

int main()
{
    // glfw: initialize and configure
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // glfw window creation
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Urban Orbit - Wine & Drones", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // glad: load all OpenGL function pointers
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    stbi_set_flip_vertically_on_load(true);
    glEnable(GL_DEPTH_TEST);

    // build and compile shaders
    Shader ourShader("1.model_loading.vs", "1.model_loading.fs");

    // REQUIREMENT: Models loading from file
    // ------------------------------------------------
    Model cityModel(FileSystem::getPath("resources/objects/Castelia-City/Castelia City.obj"));
    Model shipModel(FileSystem::getPath("resources/objects/Prometheus NX 59650/prometheus.obj"));
    Model bottleModel(FileSystem::getPath("resources/objects/Soda_Can/14025_Soda_Can_v3_l3.obj"));
    Model droneModel(FileSystem::getPath("resources/objects/Drone-Design/Drone_obj.obj"));

    // Populate Items (Wine Bottles)
    items.push_back({ glm::vec3(0.0f, 4.0f, -20.0f), true });
    items.push_back({ glm::vec3(5.0f, 6.0f, -40.0f), true });
    items.push_back({ glm::vec3(-5.0f, 5.0f, -60.0f), true });

    // Populate Enemies (Drones)
    // Populate Enemies (Drones)
    enemies.push_back({ glm::vec3(0.0f, 5.0f, -25.0f) }); // Dead center, first obstacle
    enemies.push_back({ glm::vec3(-3.0f, 5.0f, -50.0f) }); // Slightly to the left side
    enemies.push_back({ glm::vec3(3.0f, 5.0f, -75.0f) }); // Slightly to the right side
    enemies.push_back({ glm::vec3(0.0f, 5.0f, -100.0f) }); // Dead center, far down the road
    enemies.push_back({ glm::vec3(3.0f, 5.0f, -125.0f) }); // Slightly to the right side

    // render loop
    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input handling
        processInput(window);

        // REQUIREMENT: Collision detection (Player vs Scene, Items, Enemies)
        // --------------------------------------------------------------------
        // 1. Player vs Scene (Floor boundary)
        if (playerPos.y < 0.0f) {
            playerPos.y = 0.0f; // Prevent falling through the floor
        }

        // 2. Player vs Items (Collect Wine Bottles)
        float itemRadius = 2.5f;
        for (int i = 0; i < items.size(); i++) {
            if (items[i].active) {
                float distance = glm::distance(playerPos, items[i].position);
                if (distance < itemRadius) {
                    items[i].active = false;
                    score++;
                    std::cout << "Wine Collected! Score: " << score << std::endl;
                }
            }
        }

        // 3. Player vs Enemies (Crash into Drone)
        float enemyRadius = 3.0f;
        for (int i = 0; i < enemies.size(); i++) {
            float distance = glm::distance(playerPos, enemies[i].position);
            if (distance < enemyRadius) {
                std::cout << "CRASHED INTO DRONE! Resetting position..." << std::endl;
                playerPos = startPos; // Reset player
                playerYaw = 0.0f;
            }
        }

        // render
        glClearColor(0.5f, 0.7f, 0.9f, 1.0f); // Sky blue
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        ourShader.use();

        // REQUIREMENT: Camera that follows the player's model
        // -------------------------------------------------------------
        float camDist = 15.0f;
        float camHeight = 5.0f;
        glm::vec3 cameraOffset = glm::vec3(
            sin(playerYaw) * camDist,
            camHeight,
            cos(playerYaw) * camDist
        );
        glm::vec3 cameraPos = playerPos + cameraOffset;

        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 1000.0f);
        glm::mat4 view = glm::lookAt(cameraPos, playerPos, glm::vec3(0.0f, 1.0f, 0.0f));

        ourShader.setMat4("projection", projection);
        ourShader.setMat4("view", view);

        // --- RENDER CITY SCENE ---
        glm::mat4 model = glm::mat4(1.0f);
        // Shrink the city drastically and push it slightly down
        model = glm::translate(model, glm::vec3(0.0f, -5.0f, 0.0f));
        model = glm::scale(model, glm::vec3(0.01f, 0.01f, 0.01f));
        // Rotate -90 degrees on X to fix SketchUp's Z-up axis orientation
        model = glm::rotate(model, glm::radians(0.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        ourShader.setMat4("model", model);
        cityModel.Draw(ourShader);

        // --- RENDER PLAYER (SPACESHIP) ---
        model = glm::mat4(1.0f);
        model = glm::translate(model, playerPos);
        model = glm::rotate(model, playerYaw, glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(0.5f, 0.5f, 0.5f)); // Adjust spaceship size
        ourShader.setMat4("model", model);
        shipModel.Draw(ourShader);

        // --- RENDER ITEMS (WINE BOTTLES) ---
        for (int i = 0; i < items.size(); i++) {
            if (items[i].active) {
                model = glm::mat4(1.0f);
                model = glm::translate(model, items[i].position);
                model = glm::rotate(model, (float)glfwGetTime() * 1.5f, glm::vec3(0.0f, 1.0f, 0.0f)); // Spin the bottle
                // Shrink the giant wine bottles down to fit the player
                model = glm::scale(model, glm::vec3(0.1f, 0.1f, 0.1f));
                ourShader.setMat4("model", model);
                bottleModel.Draw(ourShader);
            }
        }

        // --- RENDER ENEMIES (DRONES) ---
        for (int i = 0; i < enemies.size(); i++) {
            model = glm::mat4(1.0f);
            // Make drones hover up and down using sine wave
            glm::vec3 hoverPos = enemies[i].position;
            hoverPos.y += sin(glfwGetTime() * 2.0f + i) * 1.5f;

            model = glm::translate(model, hoverPos);
            model = glm::scale(model, glm::vec3(5.0f, 5.0f, 5.0f)); // Adjust drone size
            ourShader.setMat4("model", model);
            droneModel.Draw(ourShader);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

// Controls the Spaceship's movement
void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // Calculate forward direction based on current Yaw
    glm::vec3 front;
    front.x = -sin(playerYaw);
    front.y = 0.0f;
    front.z = -cos(playerYaw);
    front = glm::normalize(front);

    // Forward / Backward
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        playerPos += front * playerSpeed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        playerPos -= front * playerSpeed * deltaTime;

    // Up / Down (Hovering controls)
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        playerPos.y += playerSpeed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        playerPos.y -= playerSpeed * deltaTime;

    // Turn Left / Right
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        playerYaw += turnSpeed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        playerYaw -= turnSpeed * deltaTime;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}