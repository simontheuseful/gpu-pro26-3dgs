#pragma once

#include <GLFW/glfw3.h>

#include "vulkan/Camera.hpp"

class Window
{
    public:
        GLFWwindow* getWindow() const { return window; }
        uint32_t getWidth() const { return WIDTH; }
        uint32_t getHeight() const { return HEIGHT; }

        void initWindow(Camera& camera, bool &compute_pipeline_active);

        void processInput(float deltaTime);
        void cleanup();

    private:
        Camera *camera = nullptr;
        GLFWwindow *window = nullptr; 
        const uint32_t WIDTH = 800;
        const uint32_t HEIGHT = 600;
        bool *compute_pipeline_active = nullptr;

        static void mouseCallBack(GLFWwindow* window, double xpos, double ypos);
        void onMouseMove(double xpos, double ypos);
        static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);
        void onScroll(double yoffset);

        static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
        void onKey(int key, int action);

};