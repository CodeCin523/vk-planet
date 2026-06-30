#include "engine/camera.h"

#include <glm/gtx/transform.hpp>
#include <glm/gtx/quaternion.hpp>

#include "iostream"
#include <glm/gtx/string_cast.hpp>

void Camera::update(float _deltaTime)
{
    rot += rotVelocity * _deltaTime * _rotSpeed;
    glm::mat4 cameraRotation = getRotationMatrix();
    pos += glm::vec3(cameraRotation * glm::vec4(posVelocity, 0.f)) * _deltaTime * _camSpeed;

    //std::cout << glm::to_string(position) << std::endl;
}

void Camera::processSDLEvent(SDL_Event& e)
{
    if (e.type == SDL_EVENT_KEY_DOWN) {
        if (e.key.key == SDLK_W) { posVelocity.z = -1; }
        if (e.key.key == SDLK_S) { posVelocity.z = 1; }
        if (e.key.key == SDLK_A) { posVelocity.x = -1; }
        if (e.key.key == SDLK_D) { posVelocity.x = 1; }

        switch (e.key.key) {
        case SDLK_DELETE:
            rotVelocity.y = 1;
            break;
        case SDLK_PAGEDOWN:
            rotVelocity.y = -1;
            break;
        case SDLK_HOME:
            rotVelocity.x = 1;
            break;
        case SDLK_END:
            rotVelocity.x = -1;
            break;
        case SDLK_INSERT:
            rotVelocity.z = 1;
            break;
        case SDLK_PAGEUP:
            rotVelocity.z = -1;
            break;
        default:
            break;
        }
    }

    if (e.type == SDL_EVENT_KEY_UP) {
        if (e.key.key == SDLK_W) { posVelocity.z = 0; }
        if (e.key.key == SDLK_S) { posVelocity.z = 0; }
        if (e.key.key == SDLK_A) { posVelocity.x = 0; }
        if (e.key.key == SDLK_D) { posVelocity.x = 0; }

        switch (e.key.key) {
        case SDLK_DELETE:
            rotVelocity.y = 0;
            break;
        case SDLK_PAGEDOWN:
            rotVelocity.y = 0;
            break;
        case SDLK_HOME:
            rotVelocity.x = 0;
            break;
        case SDLK_END:
            rotVelocity.x = 0;
            break;
        case SDLK_INSERT:
            rotVelocity.z = 0;
            break;
        case SDLK_PAGEUP:
            rotVelocity.z = 0;
        default:
            break;
        }
    }
}

glm::mat4 Camera::getViewMatrix()
{
    // to create a correct model view, we need to move the world in opposite
    // direction to the camera
    //  so we will create the camera model matrix and invert
    glm::mat4 cameraTranslation = glm::translate(glm::mat4(1.f), pos);
    glm::mat4 cameraRotation = getRotationMatrix();
    return glm::inverse(cameraTranslation * cameraRotation);
}

glm::mat4 Camera::getRotationMatrix()
{
    // Create quaternions from Euler angles
    glm::quat qPitch = glm::angleAxis(rot.x, glm::vec3(1, 0, 0)); // Pitch rotation
    glm::quat qYaw = glm::angleAxis(rot.y, glm::vec3(0, 1, 0));     // Yaw rotation
    glm::quat qRoll = glm::angleAxis(rot.z, glm::vec3(0, 0, 1));   // Roll rotation

    // Combine the quaternions: q = qYaw * qPitch * qRoll
    glm::quat qCombined = qYaw * qPitch * qRoll;

    // Convert the combined quaternion to a rotation matrix
    return glm::toMat4(qCombined);
}
