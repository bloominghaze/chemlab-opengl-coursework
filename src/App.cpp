#ifdef _WIN32
#include <windows.h>
#endif

#include "App.h"

#include <glad/glad.h>

#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace {

constexpr int kWindowWidth = 1280;
constexpr int kWindowHeight = 720;
constexpr const char* kWindowTitle = "Tkachenko-IT-33-4";
constexpr int kMinConsoleW = 420;
constexpr int kMaxConsoleW = 680;
constexpr int kTopMargin = 40;
constexpr float kOpacityStep = 0.1f;

// Розташовує консольне вікно ліворуч, а вікно OpenGL 1280x720 праворуч без перекриття.
void arrangeWindows(GLFWwindow* window) {
    const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
    if (!mode) {
        return;
    }
    const int winX = std::max(0, mode->width - kWindowWidth);
    const int consoleW = std::clamp(winX, kMinConsoleW, kMaxConsoleW);
    glfwSetWindowPos(window, winX, kTopMargin);

#ifdef _WIN32
    HWND console = GetConsoleWindow();
    if (console) {
        HWND owner = GetAncestor(console, GA_ROOTOWNER);
        HWND target = owner ? owner : console;
        const int height = std::max(320, mode->height - kTopMargin);
        MoveWindow(target, 0, 0, consoleW, height, TRUE);
    }
#endif
}

}

App::GlfwSession::GlfwSession() {
    if (!glfwInit()) {
        throw std::runtime_error("Не вдалося ініціалізувати GLFW");
    }
}

App::GlfwSession::~GlfwSession() {
    glfwTerminate();
}

App::App() : camera_(glm::vec3(0.0f, 1.40f, 2.24f), -90.0f, -4.0f) {
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    window_ = glfwCreateWindow(kWindowWidth, kWindowHeight, kWindowTitle, nullptr, nullptr);
    if (!window_) {
        throw std::runtime_error("Не вдалося створити вікно OpenGL 3.3 Core");
    }
    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);
    arrangeWindows(window_);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        throw std::runtime_error("Не вдалося завантажити функції OpenGL через GLAD");
    }

    glfwSetWindowUserPointer(window_, this);
    glfwSetFramebufferSizeCallback(window_, onFramebufferResize);
    glfwSetCursorPosCallback(window_, onMouseMove);
    glfwSetScrollCallback(window_, onScroll);
    glfwSetKeyCallback(window_, onKey);
    glfwSetInputMode(window_, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glfwGetFramebufferSize(window_, &width_, &height_);
    glViewport(0, 0, width_, height_);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    textures_ = std::make_unique<TextureCache>();
    scene_ = std::make_unique<Scene>(*textures_);
}

App::~App() {
    scene_.reset();
    textures_.reset();
    if (window_) {
        glfwDestroyWindow(window_);
    }
}

void App::printControls() const {
    std::cout << "=== Хімічна лабораторія (Ткаченко І.О., ІТ-33-4) ===\n"
                 "  W/A/S/D (I/J/K/L)  - рух вперед / вліво / назад / вправо\n"
                 "  Space / Left Shift - підйом / спуск камери\n"
                 "  Миша               - обертання камери (огляд)\n"
                 "  Коліщатко миші     - оптичне масштабування (Zoom)\n"
                 "  R                  - скинути Zoom\n"
                 "  1 / 5              - денне світло з вікна (DirLight)\n"
                 "  2 / 6              - верхні стельові LED-панелі (PointLight 1)\n"
                 "  3 / 7              - полум'я пальника Бунзена (PointLight 2)\n"
                 "  4 / 8              - ліхтарик на камері (SpotLight)\n"
                 "  C                  - змінити колір полум'я пальника Бунзена\n"
                 "  Стрілка вгору/вниз - прозорість скла +0.1 / -0.1 (0.1 .. 0.9)\n"
                 "  Tab                - звільнити / захопити курсор миші\n"
                 "  Esc                - вихід із програми\n"
                 "====================================================\n";
}

int App::run() {
    printControls();
    scene_->printStats();
    std::cout.flush();

    double prevTime = glfwGetTime();
    while (!glfwWindowShouldClose(window_)) {
        const double now = glfwGetTime();
        const float deltaTime = static_cast<float>(now - prevTime);
        prevTime = now;

        processContinuousInput(deltaTime);
        scene_->update(deltaTime);

        // Світло-блакитний денний фон за вікном (не чорний за вимогами методички).
        glClearColor(0.58f, 0.74f, 0.88f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const float aspect = height_ > 0 ? static_cast<float>(width_) / static_cast<float>(height_) : 1.0f;
        scene_->render(camera_, aspect);

        glfwSwapBuffers(window_);
        glfwPollEvents();
    }
    return 0;
}

void App::processContinuousInput(float deltaTime) {
    struct KeyMove {
        int key;
        Camera::Direction dir;
    };
    static const KeyMove map[] = {
        {GLFW_KEY_W, Camera::Direction::Forward},
        {GLFW_KEY_I, Camera::Direction::Forward},
        {GLFW_KEY_S, Camera::Direction::Backward},
        {GLFW_KEY_K, Camera::Direction::Backward},
        {GLFW_KEY_A, Camera::Direction::Left},
        {GLFW_KEY_J, Camera::Direction::Left},
        {GLFW_KEY_D, Camera::Direction::Right},
        {GLFW_KEY_L, Camera::Direction::Right},
        {GLFW_KEY_SPACE, Camera::Direction::Up},
        {GLFW_KEY_LEFT_SHIFT, Camera::Direction::Down},
    };
    for (const KeyMove& item : map) {
        if (glfwGetKey(window_, item.key) == GLFW_PRESS) {
            camera_.move(item.dir, deltaTime);
        }
    }
}

void App::toggleCursorCapture() {
    cursorCaptured_ = !cursorCaptured_;
    glfwSetInputMode(window_, GLFW_CURSOR, cursorCaptured_ ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    firstMouse_ = true;
    std::cout << "Курсор миші: " << (cursorCaptured_ ? "захоплено" : "звільнено") << '\n';
}

void App::onFramebufferResize(GLFWwindow* window, int width, int height) {
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    app->width_ = width;
    app->height_ = height;
    glViewport(0, 0, width, height);
}

void App::onMouseMove(GLFWwindow* window, double x, double y) {
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    if (!app->cursorCaptured_) {
        return;
    }
    if (app->firstMouse_) {
        app->lastX_ = x;
        app->lastY_ = y;
        app->firstMouse_ = false;
    }
    const float dx = static_cast<float>(x - app->lastX_);
    const float dy = static_cast<float>(app->lastY_ - y);
    app->lastX_ = x;
    app->lastY_ = y;
    app->camera_.rotate(dx, dy);
}

void App::onScroll(GLFWwindow* window, double, double yOffset) {
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    app->camera_.zoomBy(static_cast<float>(yOffset));
}

void App::onKey(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    switch (key) {
    case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, GLFW_TRUE); break;
    case GLFW_KEY_R:      app->camera_.resetZoom(); break;
    case GLFW_KEY_1:
    case GLFW_KEY_5:      app->scene_->toggleDirLight(); break;
    case GLFW_KEY_2:
    case GLFW_KEY_6:      app->scene_->toggleCeilingLights(); break;
    case GLFW_KEY_3:
    case GLFW_KEY_7:      app->scene_->toggleBurnerLight(); break;
    case GLFW_KEY_4:
    case GLFW_KEY_8:      app->scene_->toggleSpotLight(); break;
    case GLFW_KEY_C:      app->scene_->cycleBurnerColor(); break;
    case GLFW_KEY_UP:
    case GLFW_KEY_EQUAL:
    case GLFW_KEY_KP_ADD: app->scene_->adjustGlassOpacity(kOpacityStep); break;
    case GLFW_KEY_DOWN:
    case GLFW_KEY_MINUS:
    case GLFW_KEY_KP_SUBTRACT: app->scene_->adjustGlassOpacity(-kOpacityStep); break;
    case GLFW_KEY_TAB:    app->toggleCursorCapture(); break;
    default: break;
    }
}
