#pragma once

#include <engine/vk_types.h>
#include <SDL3/SDL_events.h>

class Camera {
public:
    glm::vec3 posVelocity;
    glm::vec3 pos;
    // vertical rotation

    glm::vec3 rotVelocity;
    glm::vec3 rot;  //x = pitch, y = yaw

    float _camSpeed = 5;
    float _rotSpeed = 5;

    glm::mat4 getViewMatrix();
    glm::mat4 getRotationMatrix();

    void processSDLEvent(SDL_Event& e);

    void update(float _deltaTime);
};
