#include<glad/glad.h>
#include<GLFW/glfw3.h>

#include<glm/glm.hpp>
#include<glm/gtc/matrix_transform.hpp>
#include<glm/gtc/type_ptr.hpp>

#include<shader.h>
#include<texture.h>

#include<iostream>
#include<cmath>

//TODO: Camera class
//TODO: Wall class that loads vertices from file
//TODO: Floor
//TODO: better todo xd

//settings
float mouse_sensitivity = 0.1f;
float fov = 90.0f;

//global variables
int window_width = 1920; //1440 for 4:3
int window_height = 1080;
const char* WINDOW_TITLE = "Zombie Siege 3D";

glm::vec3 camPos = glm::vec3(0.5f, 0.0f, 0.5f);  //start pos
glm::vec3 camFront = glm::vec3(0.0f, 0.0f, -1.0f); //don't change this
glm::vec3 camUp = glm::vec3(0.0f, 1.0f, 0.0f);     //don't change this

bool firstMouse = true;
float yaw = -90.0f; //start rotation
float pitch = 0.0f;
float lastX = (float)(window_width / 2);

float deltaTime = 0.0f;
float lastFrame = 0.0f;

float camSpeedMultiplier = 1.0f;
float mapSize = 20.0f;

float playerHitboxRadius = 0.1f;

//wall hitbox
struct wallBarrier{
    glm::vec2 SWCorner;
    glm::vec2 NECorner;
};

wallBarrier outerWallBarrier = {glm::vec2(0.0f, 0.0f), glm::vec2(mapSize, mapSize)};
//wallBarrier thinWall = {glm::vec2(1.0f, 0.0f), glm::vec2(1.0f, 19.0f)};

//array of every barrier
wallBarrier barrierList[1] = {
    outerWallBarrier
};

int checkCollision(glm::vec2 camPos2D, float radius, const wallBarrier& box){
    if((camPos2D.x + radius >= box.SWCorner.x - 0.1f && camPos2D.x - radius <= box.SWCorner.x + 0.1f) || (camPos2D.x + radius >= box.NECorner.x - 0.1f && camPos2D.x - radius <= box.NECorner.x + 0.1f)){
        return 1; //collides with x
    }
    else if((camPos2D.y + radius >= box.SWCorner.y - 0.1f && camPos2D.y - radius <= box.SWCorner.y + 0.1f) || (camPos2D.y + radius >= box.NECorner.y - 0.1f && camPos2D.y - radius <= box.NECorner.y + 0.1f)){
        return 2; //collides with z
    }
    return 0;
}

void moveCamera(glm::vec3 movementDelta){
    glm::vec2 camPos2D = glm::vec2(camPos.x, camPos.z);

    //x movement delta
    glm::vec2 nextPosX = camPos2D + glm::vec2(movementDelta.x, 0.0f);
    bool collisionX = false;
    for(const auto& barrier : barrierList) {
        if(checkCollision(nextPosX, playerHitboxRadius, barrier) == 1){
            collisionX = true;
            break;
        }
    }
    if(!collisionX) {
        camPos.x += movementDelta.x;
    }

    //z movement delta
    glm::vec2 nextPosZ = camPos2D + glm::vec2(0.0f, movementDelta.z);
    bool collisionZ = false;
    for(const auto& barrier : barrierList) {
        if(checkCollision(nextPosZ, playerHitboxRadius, barrier) == 2){
            collisionZ = true;
            break;
        }
    }
    if(!collisionZ) {
        camPos.z += movementDelta.z;
    }
}

//window resizing
void framebuffer_size_callback(GLFWwindow* window, int window_width, int window_height){
    glViewport(0, 0, window_width, window_height);
}

//input processing
void processInput(GLFWwindow* window){
    //exit
    if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    //sprint
    if(glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        camSpeedMultiplier = 2.0f;
    else
        camSpeedMultiplier = 1.0f;

    //movement
    float camSpeed = static_cast<float>(camSpeedMultiplier * deltaTime);
    glm::vec3 moveDir = glm::vec3(0.0f);

    if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        moveDir += camSpeed * camFront;
    if(glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        moveDir -= camSpeed * camFront;
    if(glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        moveDir -= glm::normalize(glm::cross(camFront, camUp)) * camSpeed;
    if(glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        moveDir += glm::normalize(glm::cross(camFront, camUp)) * camSpeed;

    if (glm::length(moveDir) > 0.0f){
        moveCamera(moveDir);
    }
}

//mouse processing
void mouse_callback(GLFWwindow* window, double posX_in, double posY_in){
    float posX = static_cast<float>(posX_in);

    if(firstMouse){
        lastX = posX;
        firstMouse = false;
    }

    float offsetX = posX - lastX;
    lastX = posX;

    offsetX *= mouse_sensitivity;
    yaw += offsetX;

    glm::vec3 direction;
    direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    direction.y = sin(glm::radians(pitch));
    direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    camFront = glm::normalize(direction);
}

//main
int main(){
    //window creation
    glfwInit();

    //borderless mode
    const GLFWvidmode* vidmode = glfwGetVideoMode(glfwGetPrimaryMonitor());
    glfwWindowHint(GLFW_RED_BITS, vidmode->redBits);
    glfwWindowHint(GLFW_GREEN_BITS, vidmode->greenBits);
    glfwWindowHint(GLFW_BLUE_BITS, vidmode->blueBits);
    glfwWindowHint(GLFW_REFRESH_RATE, vidmode->refreshRate);

    GLFWwindow* window = glfwCreateWindow(window_width, window_height, WINDOW_TITLE, glfwGetPrimaryMonitor(), NULL);
    if(window == NULL){
        std::cout << "Failed to create window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }
    glViewport(0, 0, window_width, window_height);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    //hardcoded vertices
    float floor_ceilingVert[] = {
           0.0f, -0.5f,    0.0f,  /*|*/     0.0f, mapSize, //SW/BL
        mapSize, -0.5f,    0.0f,  /*|*/  mapSize, mapSize, //NW/TL
        mapSize, -0.5f, mapSize,  /*|*/  mapSize,    0.0f, //NE/TR
        mapSize, -0.5f, mapSize,  /*|*/  mapSize,    0.0f, //NE/TR (2)
           0.0f, -0.5f, mapSize,  /*|*/     0.0f,    0.0f, //SE/BR
           0.0f, -0.5f,    0.0f,  /*|*/     0.0f, mapSize  //SW/BL (2)
    };

    float outer_wallVert[] = {
        0.0f,  1.0f,    0.0f,  /*|*/  0.0f, 1.0f,
        0.0f, -0.5f,    0.0f,  /*|*/  0.0f, 0.0f,
        0.0f, -0.5f, mapSize,  /*|*/  mapSize, 0.0f,
        0.0f,  1.0f,    0.0f,  /*|*/  0.0f, 1.0f,
        0.0f, -0.5f, mapSize,  /*|*/  mapSize, 0.0f,
        0.0f,  1.0f, mapSize,  /*|*/  mapSize, 1.0f
    };

    float crosshairVert[] = {
        -0.01f, -0.02f, 0.0f,  /*|*/  0.0f, 0.0f, //BL
        -0.01f,  0.02f, 0.0f,  /*|*/  0.0f, 1.0f, //TL
         0.01f,  0.02f, 0.0f,  /*|*/  1.0f, 1.0f, //TR
         0.01f,  0.02f, 0.0f,  /*|*/  1.0f, 1.0f, //TR (2)
         0.01f, -0.02f, 0.0f,  /*|*/  1.0f, 0.0f, //BR
        -0.01f, -0.02f, 0.0f,  /*|*/  0.0f, 0.0f  //BL (2)
    };

    float zombieVert[] = {
        -0.4f, -0.4f, 0.0f,  0.0f, 0.0f,
         0.4f, -0.4f, 0.0f,  1.0f, 0.0f,
         0.4f,  0.4f, 0.0f,  1.0f, 1.0f,
         0.4f,  0.4f, 0.0f,  1.0f, 1.0f,
        -0.4f,  0.4f, 0.0f,  0.0f, 1.0f,
        -0.4f, -0.4f, 0.0f,  0.0f, 0.0f,
    };

    //vertex buffer and vertex array objects
    unsigned int floorVBO, outer_wallVBO, zombieVBO, crosshairVBO;
    glGenBuffers(1, &floorVBO);
    glGenBuffers(1, &outer_wallVBO);
    glGenBuffers(1, &zombieVBO);
    glGenBuffers(1, &crosshairVBO);

    unsigned int floorVAO, outer_wallVAO, zombieVAO, crosshairVAO;

    //floor VAO and VBO
    glGenVertexArrays(1, &floorVAO);
    glBindVertexArray(floorVAO);

    glBindBuffer(GL_ARRAY_BUFFER, floorVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(floor_ceilingVert), floor_ceilingVert, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    //outer walls VAO and VBO
    glGenVertexArrays(1, &outer_wallVAO);
    glBindVertexArray(outer_wallVAO);

    glBindBuffer(GL_ARRAY_BUFFER, outer_wallVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(outer_wallVert), outer_wallVert, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    //zombie VAO and VBO
    glGenVertexArrays(1, &zombieVAO);
    glBindVertexArray(zombieVAO);

    glBindBuffer(GL_ARRAY_BUFFER, zombieVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(zombieVert), zombieVert, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    //crosshair VAO and VBO
    glGenVertexArrays(1, &crosshairVAO);
    glBindVertexArray(crosshairVAO);

    glBindBuffer(GL_ARRAY_BUFFER, crosshairVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(crosshairVert), crosshairVert, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    //textures
    Texture wallTex("assets/textures/tempbricks.png");
    Texture ceilingTex("assets/textures/tempceiling.png");
    Texture floorTex("assets/textures/tempfloor.png");
    Texture zombieTex("assets/textures/tempzombie.png");
    Texture crosshairTex("assets/textures/tempcrosshair.png");

    //wall shader program
    Shader wallShader("src/shaders/world_vertex.glsl", "src/shaders/textured_frag.glsl");
    wallShader.use();
    wallShader.setInt("textureID", 0);

    //floor shader program
    Shader floorShader("src/shaders/world_vertex.glsl", "src/shaders/textured_frag.glsl");
    floorShader.use();
    floorShader.setInt("textureID", 1);

    //zombie shader program
    Shader zombieShader("src/shaders/billboard_vertex.glsl", "src/shaders/textured_frag.glsl");
    zombieShader.use();
    zombieShader.setInt("textureID", 2);

    //ui shader program
    Shader uiShader("src/shaders/ui_vertex.glsl", "src/shaders/textured_frag.glsl");
    uiShader.use();
    uiShader.setInt("textureID", 3);

    //projection
    glm::mat4 projection = glm::perspective(glm::radians(fov), (float)window_width / (float)window_height, 0.05f, 100.0f);
    wallShader.use();
    wallShader.setMat4("projection", projection);
    floorShader.use();
    floorShader.setMat4("projection", projection);
    zombieShader.use();
    zombieShader.setMat4("projection", projection);

    //main loop
    while(!glfwWindowShouldClose(window)){
        //time logic
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        //input
        processInput(window);

        //backgroud color and rendering settings
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        //texture binding
        glActiveTexture(GL_TEXTURE0);
        wallTex.bindTex();
        glActiveTexture(GL_TEXTURE1);
        floorTex.bindTex();
        glActiveTexture(GL_TEXTURE2);
        zombieTex.bindTex();
        glActiveTexture(GL_TEXTURE3);
        crosshairTex.bindTex();

        //perspective transformations
        glm::mat4 model = glm::mat4(1.0f);
        glm::mat4 view = glm::lookAt(camPos, camPos + camFront, camUp);

        wallShader.use();
        wallShader.setMat4("view", view);
        wallShader.setMat4("model", model);

        floorShader.use();
        floorShader.setMat4("view", view);
        floorShader.setMat4("model", model);

        zombieShader.use();
        zombieShader.setMat4("view", view);
        floorShader.setMat4("model", model);

        //render - floor
        floorShader.use();
        glBindVertexArray(floorVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        //render - ceiling
        glActiveTexture(GL_TEXTURE1);
        ceilingTex.bindTex();
        model = glm::translate(model, glm::vec3(0.0f, 1.5f, 0.0f));
        floorShader.setMat4("model", model);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        //render - outer walls
        wallShader.use();
        glBindVertexArray(outer_wallVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        //very very stupid rotation
        model = glm::mat4(1.0f);
        for(int i=0;i<=3;i++){
            model = glm::rotate(model, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            if(i==2){
                model = glm::translate(model, glm::vec3(mapSize, 0.0f, 0.0f-mapSize));
            }
            else if(i==3){
                model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.0f-mapSize));
            }
            wallShader.setMat4("model", model);
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }

        //render - zombies
        zombieShader.use();
        glBindVertexArray(zombieVAO);

        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(10.0f, -0.1f, 10.0f));
        zombieShader.setMat4("model", model);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        //render - crosshair/ui
        glDisable(GL_DEPTH_TEST);
        uiShader.use();
        glBindVertexArray(crosshairVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        //continue the window
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    //exiting
    glfwTerminate();
    return 0;
}
