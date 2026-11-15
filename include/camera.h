#ifndef CAMERA_H
#define CAMERA_H

#include<glad/glad.h>
#include<glm/glm.hpp>

#include<iostream>

class Camera{
public:
    glm::vec3 camPos = glm::vec3(10.0f, 0.0f, 10.0f);  //start pos
    glm::vec3 camFront = glm::vec3(0.0f, 0.0f, -1.0f); //start rotation
    glm::vec3 camUp = glm::vec3(0.0f, 1.0f, 0.0f);     //don't change this

    bool firstMouse = true;
    float yaw = -90.0f;
    float pitch = 0.0f;
    float lastX = (float)(window_width / 2);

};

#endif
