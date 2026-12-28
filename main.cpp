#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "shader.hpp"
#include "model.hpp"
#include "Util.h"
#include "stb_image.h"
#include "ClawMachine.h"


const glm::vec3 machinePos = glm::vec3(0.0f, -0.5f, 0.0f); // sredina poda masine, oko nje kamera kruzi
const float machineScale = 0.25f;  // masina je u modelu visoka 20 jedinica
const float animalScale = 1.6f;    // u prostoru masine, zivotinja mora da stane u otvor (2.4 x 2.4)
const double targetFrameTime = 1.0 / 75; // najvise 75 frejmova u sekundi
const float orbitSpeed = 60.0f;  // stepeni po sekundi
const float walkSpeed = 1.2f;    // jedinice po sekundi
const float crosshairSize = 0.03f; // polovina stranice nisana u NDC koordinatama

const std::string signature = "Djordje Vujanovic SV8/2023";
const glm::vec4 signatureColor = glm::vec4(1.0f, 1.0f, 1.0f, 0.5f);
const float signatureHeight = 0.02f;

glm::vec3 at = glm::vec3(0, 0, -1); // jedinicni vektor pravca gledanja
float lastX, lastY;
bool firstMouse = true;
float sensitivity = 0.1f;
float yaw = -90, pitch = -9;

void updateAt()
{
    at.y = sin(glm::radians(pitch));
    at.x = cos(glm::radians(pitch)) * cos(glm::radians(yaw));
    at.z = cos(glm::radians(pitch)) * sin(glm::radians(yaw));
}

void cursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse)
    {
        firstMouse = false;
        lastX = xpos;
        lastY = ypos;
    }

    float xoffset = sensitivity * (xpos - lastX);
    float yoffset = sensitivity * (lastY - ypos); // obrnut znak jer se y-osa po pikselima cita nadole

    lastX = xpos;
    lastY = ypos;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89) pitch = 89;
    if (pitch < -89) pitch = -89;

    updateAt();
}

void orbit(glm::vec3& cameraPos, float angle)
{
    glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));
    cameraPos = machinePos + glm::vec3(rotation * glm::vec4(cameraPos - machinePos, 1.0f));
    yaw -= angle;
    updateAt();
}

// za kandzu za collision detection
std::vector<glm::vec3> getTriangles(const Model& model)
{
    std::vector<glm::vec3> triangles;
    for (const Mesh& mesh : model.meshes)
        for (unsigned int i : mesh.indices) triangles.push_back(mesh.vertices[i].Position);
    return triangles;
}


std::vector<float> makeText(const std::string& text, float height, float aspect)
{
    const float h = 2.0f * height, w = 0.5f * h / aspect; // slovo je duplo vise nego sto je siroko
    const float margin = 0.02f;
    float x = 1.0f - margin / aspect - w * text.size(), y = -1.0f + margin;

    std::vector<float> v;
    for (char c : text)
    {
        int i = c >= 32 && c < 127 ? c - 32 : '?' - 32;
        float u0 = (i % 16) / 16.0f, u1 = u0 + 1 / 16.0f;
        float v1 = 1.0f - (i / 16) / 6.0f, v0 = v1 - 1 / 6.0f;
        v.insert(v.end(), { x, y, u0, v0,   x + w, y, u1, v0,       x + w, y + h, u1, v1,
                            x, y, u0, v0,   x + w, y + h, u1, v1,   x, y + h, u0, v1 });
        x += w;
    }
    return v;
}

int main()
{
    if (!glfwInit())
    {
        std::cout << "GLFW Biblioteka se nije ucitala! :(\n";
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);

    int wWidth = mode->width;
    int wHeight = mode->height;

    GLFWwindow* window = glfwCreateWindow(wWidth, wHeight, "Kandza3D", monitor, NULL);

    if (window == NULL)
    {
        std::cout << "Prozor nije napravljen! :(\n";
        glfwTerminate();
        return 2;
    }
    glfwMakeContextCurrent(window);

    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (glewInit() != GLEW_OK)
    {
        std::cout << "GLEW nije mogao da se ucita! :'(\n";
        return 3;
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    Model jezek("res/jezek/scene.obj");
    Model sendvic("res/sendvic/scene.obj");

    Shader modelShader("model.vert", "model.frag");

    ClawMachine machine;
    machine.base = glm::scale(glm::translate(glm::mat4(1.0f), machinePos), glm::vec3(machineScale));
    machine.lightPos = glm::vec3(2.0f, 6.0f, 5.0f);
    machine.load("res/claw_machine");

    int jezekToy = machine.addToy(getTriangles(jezek), 2.0f, 1.2f, 0.0f, animalScale);
    int sendvicToy = machine.addToy(getTriangles(sendvic), -1.8f, -1.8f, 0.0f, animalScale);

    Shader crosshairShader("crosshair.vert", "crosshair.frag");

    float crosshairVertices[] =
    {
      // X               Y               U     V
        -crosshairSize, -crosshairSize * 16/9,  0.0f, 0.0f,
         crosshairSize, -crosshairSize * 16/9,  1.0f, 0.0f,
         crosshairSize,  crosshairSize * 16/9,  1.0f, 1.0f,
        -crosshairSize,  crosshairSize * 16/9,  0.0f, 1.0f,
    };
    unsigned int stride = 4 * sizeof(float);

    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(crosshairVertices), crosshairVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    unsigned int crosshairTexture;
    preprocessTexture(crosshairTexture, "res/crosshair.png");
    crosshairShader.use();
    crosshairShader.setInt("uTex", 0);

    Shader textShader("crosshair.vert", "text.frag");
    std::vector<float> textVertices = makeText(signature, signatureHeight, (float)wWidth / wHeight);

    unsigned int textVAO, textVBO;
    glGenVertexArrays(1, &textVAO);
    glBindVertexArray(textVAO);
    glGenBuffers(1, &textVBO);
    glBindBuffer(GL_ARRAY_BUFFER, textVBO);
    glBufferData(GL_ARRAY_BUFFER, textVertices.size() * sizeof(float), textVertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    unsigned int fontTexture = loadImageToTexture("res/font.png");
    glBindTexture(GL_TEXTURE_2D, fontTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    textShader.use();
    textShader.setInt("uTex", 0);
    textShader.setVec4("uColor", signatureColor);

    glm::vec3 cameraPos = glm::vec3(0.0f, 3.3f, 8.0f); // malo iznad zivotinja, ispred stakla

    modelShader.use();
    modelShader.setVec3("uLightPos", machine.lightPos);
    modelShader.setVec3("uLightColor", 1, 1, 1);
    updateAt();
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)wWidth / (float)wHeight, 0.1f, 100.0f);
    modelShader.setMat4("uP", projection);

    glClearColor(0.5, 0.5, 0.5, 1.0);
    glCullFace(GL_BACK);
    bool depthTest = true;
    bool mouseWasDown = false;
    double lastTime = glfwGetTime();

    // render loop
    while (!glfwWindowShouldClose(window))
    {
        double startTime = glfwGetTime();
        float dt = (float)(startTime - lastTime);
        lastTime = startTime;

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, GL_TRUE);

        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) depthTest = true;
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) depthTest = false;
        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) glEnable(GL_CULL_FACE);
        if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS) glDisable(GL_CULL_FACE);

        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
            cameraPos += walkSpeed * dt * glm::normalize(glm::vec3(at.x, 0, at.z));
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
            cameraPos -= walkSpeed * dt * glm::normalize(glm::vec3(at.x, 0, at.z));
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
            orbit(cameraPos, -orbitSpeed * dt);
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
            orbit(cameraPos, orbitSpeed * dt);

        machine.update(window, dt); // wsad i skibidi space

        // nisan je na sredini ekrana, pa se gadja pravcem pogleda
        bool mouseDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        if (mouseDown && !mouseWasDown) machine.click(cameraPos, at); // zeton ili osvojena igracka
        mouseWasDown = mouseDown;

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (depthTest) glEnable(GL_DEPTH_TEST);
        else glDisable(GL_DEPTH_TEST);

        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + at, glm::vec3(0.0f, 1.0f, 0.0f));

        glm::mat4 viewProj = projection * view;

        machine.draw(viewProj, cameraPos);

        // igracke
        modelShader.use();
        modelShader.setMat4("uV", view);
        modelShader.setVec3("uViewPos", cameraPos);
        modelShader.setVec3("uLampPos", machine.lampPosition());
        modelShader.setVec3("uLampColor", machine.lampColor());
        modelShader.setFloat("uLampRange", machine.lampRange());
        if (machine.toyVisible(jezekToy))
        {
            modelShader.setMat4("uM", machine.toyMatrix(jezekToy));
            jezek.Draw(modelShader);
        }
        if (machine.toyVisible(sendvicToy))
        {
            modelShader.setMat4("uM", machine.toyMatrix(sendvicToy));
            sendvic.Draw(modelShader);
        }

        // staklo je providno pa ide posle svega
        machine.drawGlass(viewProj, cameraPos);

        // nisan i potpis
        glDisable(GL_DEPTH_TEST);
        crosshairShader.use();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, crosshairTexture);
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

        textShader.use();
        glBindTexture(GL_TEXTURE_2D, fontTexture);
        glBindVertexArray(textVAO);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(textVertices.size() / 4));
        glBindVertexArray(0);

        glfwSwapBuffers(window);
        glfwPollEvents();

        double frameTime = glfwGetTime() - startTime;
        if (frameTime < targetFrameTime)
            std::this_thread::sleep_for(std::chrono::duration<double>(targetFrameTime - frameTime));
    }

    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
    glDeleteTextures(1, &crosshairTexture);
    glDeleteBuffers(1, &textVBO);
    glDeleteVertexArrays(1, &textVAO);
    glDeleteTextures(1, &fontTexture);
    glDeleteProgram(textShader.ID);
    glDeleteProgram(modelShader.ID);
    glDeleteProgram(crosshairShader.ID);

    glfwTerminate();
    return 0;
}
