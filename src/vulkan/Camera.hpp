#pragma once 

#include <algorithm>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>


enum class CameraMovement
{
    FORWARD, 
    BACKWARD,
    LEFT,
    RIGHT,
    UP,
    DOWN
};

class Camera
{
public:
    
    Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f),
           float yaw = -90.0f, // initialization to look to negative z direction (into the monitor)
           float pitch = 0.0f);

    void processKeyboard(CameraMovement direction, float deltaTime);
    void processMouseMovement(float xOffset, float yOffset, bool constrainPitch = true);
    void processMouseScroll(float yOffset);

    // Getters
    glm::mat4 getViewMatrix() const; 
    glm::mat4 getProjectionMatrix(float aspectRatio) const;

    glm::vec3 getPosition() const {return position; };
    glm::vec3 getUp() const {return up; };
    float getZoom() const {return zoom; };

private:

    // GLM uses right hand coordinate system
    glm::vec3 position;
    glm::vec3 front;     // Camera's forward direction
    glm::vec3 up;        // Camera's local up direction
    glm::vec3 right;     // Camera's local right direction
    glm::vec3 worldUp = glm::vec3(0.0f, 1.0f, 0.0f);   // global up vector for reference (prevents the camera from disorientation during rotations)

    // rotation (euler angles)
    float yaw;   // horizontal rotation (along y-Axis)
    float pitch; // vertical rotation  (along x-Axis)

    // user interaction with camera parameters
    float movementSpeed = 1.0f;
    float mouseSensitivity = 0.1f;
    float zoom = 45.0f;

    float nearPlane = 0.1f;
    float farPlane = 100.0f;

    // recalculate front, up, right vectors whenever euler angles change
    void updateCameraVectors();
};
