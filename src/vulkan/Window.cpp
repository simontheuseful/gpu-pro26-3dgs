#include "vulkan/Window.hpp"


void Window::initWindow(Camera& camera, bool & compute_pipeline_active)
{
    // a pointer is passed rather than a reference,
    // if having: Camera& camera as a member (and the class does not have a constructor)
    // then the member would be initialized to nullpointer AND it cannot be reassigned!
    // otherwise you could have Camera& camera and initialize it in the member initializer list on the constructor 
    this->camera = &camera;
    this->compute_pipeline_active = &compute_pipeline_active;

    glfwInit();

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    window = glfwCreateWindow(WIDTH, HEIGHT, "Vulkan", nullptr, nullptr);

    // this is necessary for the callback methods 
    // the callback methods can not be 'normal' class methods (otherwise e.g. glfwSetCursorPosCallback won't work) 
    // because with class methdos (this) is implicitly passed, which is not accepted by glfwSetCursorPosCallback
    // we can use the class methods only if they are 'static' 
    // then 'this' is not passed, and therefore we cannot use the members of the class
    // but we can store one pointer (void*) per window
    // and retrieve it in every call back -> then we can access the members of the class within the static method 
    glfwSetWindowUserPointer(window, this);

    // connect the callbacks with the windowing system
    glfwSetCursorPosCallback(window, mouseCallBack);
    glfwSetScrollCallback(window, scrollCallback);

    glfwSetKeyCallback(window, keyCallback);

    // disable the mouse cursor on the window 
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void Window::cleanup()
{
    glfwDestroyWindow(window);
    glfwTerminate();
}


// Keyboard input processing for camera translation
void Window::processInput(float deltaTime)
{
    if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera->processKeyboard(CameraMovement::FORWARD, deltaTime);

    if(glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera->processKeyboard(CameraMovement::LEFT, deltaTime);

    if(glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera->processKeyboard(CameraMovement::BACKWARD, deltaTime);
 
    if(glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera->processKeyboard(CameraMovement::RIGHT, deltaTime);

    // for vertical control

    if(glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        camera->processKeyboard(CameraMovement::UP, deltaTime);

    if(glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
        camera->processKeyboard(CameraMovement::DOWN, deltaTime);

    // quit window 
    if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);

}

// static class method
// we get the pointer to this class (Window) to then call onMouseMove with access to the members 
// as this is static, it is accepted by glfwSetCursorPosCallback
void Window::mouseCallBack(GLFWwindow* window, double xpos, double ypos)
{
    static_cast<Window*>(glfwGetWindowUserPointer(window))->onMouseMove(xpos, ypos);

}

// Mouse movement callback for continous camera rotation
void Window::onMouseMove(double xpos, double ypos)
{
    // state persistance to calculate movement deltas (given by the  static variables)
    // they mantain the previous state between callbacks
    // these lines are only called once, then they are skipped
    static bool firstMouse = true;
    static float lastX = 0.0f, lastY = 0.0f;

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }
    
    // mouse deltas since last callback
    float xoffset = xpos - lastX;
    float yoffset = ypos - lastY;

    lastX = xpos;
    lastY = ypos;

    camera->processMouseMovement(xoffset, yoffset);
}

void Window::scrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    static_cast<Window*>(glfwGetWindowUserPointer(window))->onScroll(yoffset);
}

void Window::onScroll(double yoffset)
{
    camera->processMouseScroll(yoffset);
}

// only calls once per event, thus holding P won't change the pipelines constantly
void Window::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    static_cast<Window*>(glfwGetWindowUserPointer(window))->onKey(key, action);
}

void Window::onKey(int key, int action)
{
    // only react to the initial press: holding P sends GLFW_REPEAT, which is ignored
    if (key == GLFW_KEY_P && action == GLFW_PRESS)
        *compute_pipeline_active = !*compute_pipeline_active;
}
