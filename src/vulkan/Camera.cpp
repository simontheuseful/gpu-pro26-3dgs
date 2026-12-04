#include "vulkan/Camera.hpp"

Camera::Camera(glm::vec3 position, float yaw, float pitch):
    position(position), yaw(yaw), pitch(pitch) 
{
    updateCameraVectors();
}

void Camera::processKeyboard(CameraMovement direction, float deltaTime)
{
    float velocity = movementSpeed * deltaTime;

    switch(direction){
        case CameraMovement::FORWARD:
            position += front * velocity;
            break;
        case CameraMovement::BACKWARD:
            position -= front * velocity;
            break;
        case CameraMovement::LEFT:
            position -= right * velocity;
            break;
        case CameraMovement::RIGHT:
            position += right * velocity;
            break;
        case CameraMovement::UP:
            position += worldUp * velocity;
            break;
        case CameraMovement::DOWN:
            position -= worldUp * velocity;
            break;

    }
}

void Camera::processMouseMovement(float xOffset, float yOffset, bool constrainPitch)
{
    yOffset *= mouseSensitivity;
    xOffset *= mouseSensitivity;

    yaw += xOffset;
    pitch -= yOffset;

    if(constrainPitch)
        pitch = std::clamp(pitch, -89.0f, 89.0f);

    updateCameraVectors();

}

void Camera::processMouseScroll(float yOffset)
{
    zoom += yOffset;
    zoom = std::clamp(zoom, 0.1f, 180.0f);
}

void Camera::updateCameraVectors()
{
    glm::vec3 newFront;
    // cos(yaw) gives us the direction value on for the x-Axis 
    // cos(pitch) gives us the projection of the up/down direction for the x-Axis 
    // sin(pitch) gives us the up/down direction value on the y-Axis
    // sin(yaw) gives us the direction value for the z axis 
    newFront.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    newFront.y = sin(glm::radians(pitch));
    newFront.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

    front = glm::normalize(newFront);
    right = glm::normalize(glm::cross(front, worldUp));
    up = glm::normalize(glm::cross(right, front));
}

glm::mat4 Camera::getViewMatrix() const 
{
    return glm::lookAt(position, position+front, up);
}

glm::mat4 Camera::getProjectionMatrix(float aspectRatio) const
{
    return glm::perspective(glm::radians(zoom), aspectRatio, nearPlane, farPlane);
}