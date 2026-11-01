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
float fov = 100.0f;

//global variables
int window_width = 1920;
int window_height = 1080;
const char* WINDOW_TITLE = "Zombie Siege 3D";

glm::vec3 camPos = glm::vec3(10.0f, 0.0f, 10.0f);  //start pos
glm::vec3 camFront = glm::vec3(0.0f, 0.0f, -1.0f); //start rotation
glm::vec3 camUp = glm::vec3(0.0f, 1.0f, 0.0f);     //don't change this

bool firstMouse = true;
float yaw = -90.0f;
float pitch = 0.0f;
float lastX = (float)(window_width / 2);

float deltaTime = 0.0f;
float lastFrame = 0.0f;

float camSpeedMultiplier = 1.0f;
float mapSize = 20.0f;

float playerHitboxRadius = 0.2f;

//wall hitbox
struct wallBarrier{
    glm::vec2 SWCorner;
    glm::vec2 NECorner;
};

wallBarrier outerWallBarrier = {glm::vec2(0.0f, 0.0f), glm::vec2(mapSize, mapSize)};

int checkCollision(glm::vec3 camPos, float radius, const wallBarrier& box){
    if(camPos.x - radius <= box.SWCorner.x || camPos.x + radius >= box.NECorner.x){
        return 1;
    }
    else if(camPos.z - radius <= box.SWCorner.y || camPos.z + radius >= box.NECorner.y){
        return 2;
    }
    return 0;
}

void moveCamera(){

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

    //checking collision with walls
    int colliding = checkCollision(camPos, playerHitboxRadius, outerWallBarrier);

    //movement
    float camSpeed = static_cast<float>(camSpeedMultiplier * deltaTime);
    if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS && colliding != 1)
        camPos += camSpeed * camFront;
    if(glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS && colliding != 1)
        camPos -= camSpeed * camFront;
    if(glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS && colliding != 2)
        camPos -= glm::normalize(glm::cross(camFront, camUp)) * camSpeed;
    if(glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS && colliding != 2)
        camPos += glm::normalize(glm::cross(camFront, camUp)) * camSpeed;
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
    glEnable(GL_DEPTH_TEST);

    //hardcoded vertices
    float floor_vertices[] = {
           0.0f, -0.5f,    0.0f,  /*|*/     0.0f, mapSize, //SW/BL
        mapSize, -0.5f,    0.0f,  /*|*/  mapSize, mapSize, //NW/TL
        mapSize, -0.5f, mapSize,  /*|*/  mapSize,    0.0f, //NE/TR
        mapSize, -0.5f, mapSize,  /*|*/  mapSize,    0.0f, //NE/TR (2)
           0.0f, -0.5f, mapSize,  /*|*/     0.0f,    0.0f, //SE/BR
           0.0f, -0.5f,    0.0f,  /*|*/     0.0f, mapSize  //SW/BL (2)
    };

    float outer_wall_vertices[] = {
        0.0f,  1.0f,    0.0f,  /*|*/  0.0f, 1.0f,
        0.0f, -0.5f,    0.0f,  /*|*/  0.0f, 0.0f,
        0.0f, -0.5f, mapSize,  /*|*/  mapSize, 0.0f,
        0.0f,  1.0f,    0.0f,  /*|*/  0.0f, 1.0f,
        0.0f, -0.5f, mapSize,  /*|*/  mapSize, 0.0f,
        0.0f,  1.0f, mapSize,  /*|*/  mapSize, 1.0f
    };

    //vertex buffer and vertex array objects
    unsigned int floorVBO, outer_wallVBO;
    glGenBuffers(1, &floorVBO);
    glGenBuffers(1, &outer_wallVBO);

    unsigned int floorVAO, outer_wallVAO;

    //floor VAO and VBO
    glGenVertexArrays(1, &floorVAO);
    glBindVertexArray(floorVAO);

    glBindBuffer(GL_ARRAY_BUFFER, floorVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(floor_vertices), floor_vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    //outer walls VAO and VBO
    glGenVertexArrays(1, &outer_wallVAO);
    glBindVertexArray(outer_wallVAO);

    glBindBuffer(GL_ARRAY_BUFFER, outer_wallVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(outer_wall_vertices), outer_wall_vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    //textures
    Texture texture0("assets/textures/tempbricks.png");
    Texture texture1("assets/textures/tempceiling.png");
    Texture texture2("assets/textures/tempfloor.png");

    //wall shader program
    Shader wallShader("src/shaders/vertex.glsl", "src/shaders/wall_frag.glsl");
    wallShader.use();
    wallShader.setInt("texture0", 0);

    //floor shader program
    Shader floorShader("src/shaders/vertex.glsl", "src/shaders/floor_ceiling_frag.glsl");
    floorShader.use();
    floorShader.setInt("texture1", 1);

    //projection
    glm::mat4 projection = glm::perspective(glm::radians(fov), (float)window_width / (float)window_height, 0.05f, 100.0f);
    wallShader.use();
    wallShader.setMat4("projection", projection);
    floorShader.use();
    floorShader.setMat4("projection", projection);

    //main loop
    while(!glfwWindowShouldClose(window)){
        //time logic
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        //input
        processInput(window);

        //backgroud color
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        //texture binding
        glActiveTexture(GL_TEXTURE0);
        texture0.bindTex();
        glActiveTexture(GL_TEXTURE1);
        texture2.bindTex();

        //perspective transformations
        glm::mat4 model = glm::mat4(1.0f);
        glm::mat4 view = glm::lookAt(camPos, camPos + camFront, camUp);

        wallShader.use();
        wallShader.setMat4("view", view);
        wallShader.setMat4("model", model);

        floorShader.use();
        floorShader.setMat4("view", view);
        floorShader.setMat4("model", model);

        //render - floor
        floorShader.use();
        glBindVertexArray(floorVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        //render - ceiling
        glActiveTexture(GL_TEXTURE1);
        texture1.bindTex();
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

        //continue the window
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    //exiting
    glfwTerminate();
    return 0;
}
