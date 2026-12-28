// Minimal program that shows how to use ClawMachine.h
#include <GL/glew.h>            // if your project uses glad: #include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#define STB_IMAGE_IMPLEMENTATION // delete this line if another .cpp already has it
#include <stb/stb_image.h>       // or "stb_image.h", as in your project
#include "ClawMachine.h"

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(1000, 900, "Claw machine", NULL, NULL);
    glfwMakeContextCurrent(window);
    glewExperimental = GL_TRUE;
    glewInit();                  // if your project uses glad: gladLoadGL();

    glEnable(GL_DEPTH_TEST);

    ClawMachine machine;
    machine.load("claw_machine");        // folder with the .obj files

    bool mouseWasDown = false;
    double last = glfwGetTime();

    while (!glfwWindowShouldClose(window))
    {
        double now = glfwGetTime();
        float dt = (float)(now - last);
        last = now;

        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glm::vec3 eye(3.0f, 15.0f, 29.0f);
        glm::mat4 view = glm::lookAt(eye, glm::vec3(0, 9.5f, 0), glm::vec3(0, 1, 0));
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), h ? (float)w / h : 1.0f, 0.1f, 200.0f);
        glm::mat4 viewProj = proj * view;

        // click the token slot to start
        bool mouseDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        if (mouseDown && !mouseWasDown && machine.mouseOnSlot(window, viewProj)) machine.insertToken();
        mouseWasDown = mouseDown;

        machine.update(window, dt);

        glClearColor(0.12f, 0.14f, 0.18f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        machine.draw(viewProj, eye);
        // draw your toys here
        machine.drawGlass(viewProj, eye);

        glfwSwapBuffers(window);
        glfwPollEvents();
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
    }
    glfwTerminate();
}
