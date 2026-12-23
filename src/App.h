#pragma once
#include "Camera.h"
#include "Scene.h"
#include "TextureCache.h"

#include <GLFW/glfw3.h>

#include <memory>

// Головний клас застосунку: вікно GLFW, контекст OpenGL 3.3 Core, головний цикл та введення.
class App {
public:
    App();
    ~App();

    App(const App&) = delete;
    App& operator=(const App&) = delete;

    int run();

private:
    struct GlfwSession {
        GlfwSession();
        ~GlfwSession();
    };

    void printControls() const;
    void processContinuousInput(float deltaTime);
    void toggleCursorCapture();

    static void onFramebufferResize(GLFWwindow* window, int width, int height);
    static void onMouseMove(GLFWwindow* window, double x, double y);
    static void onScroll(GLFWwindow* window, double xOffset, double yOffset);
    static void onKey(GLFWwindow* window, int key, int scancode, int action, int mods);

    GlfwSession glfw_;
    GLFWwindow* window_ = nullptr;
    int width_ = 1280;
    int height_ = 720;

    Camera camera_;
    bool firstMouse_ = true;
    bool cursorCaptured_ = true;
    double lastX_ = 0.0;
    double lastY_ = 0.0;

    std::unique_ptr<TextureCache> textures_;
    std::unique_ptr<Scene> scene_;
};
