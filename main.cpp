#include<glad/glad.h>
#include<GLFW/glfw3.h>

#include<glm/glm.hpp>
#include<glm/gtc/matrix_transform.hpp>
#include<glm/gtc/type_ptr.hpp>

#include<shader.h>
#include<texture.h>
#include<loadmap.h>

#include<miniaudio.h>
#include<ft2build.h>
#include FT_FREETYPE_H

#include<iostream>
#include<cmath>
#include<vector>
#include<queue>
#include<algorithm>
#include<cstdlib>
#include<ctime>
#include<map>

//settings
float mouse_sensitivity = 0.1f;
float fov = 90.0f;
float music_volume = 0.25f;

//gameplay balance
int playerMaxHealth = 100;
int startAmmo = 20;
int maxAmmo = 40;
int ammoPerPickup = 8;
int ammoPickupCount = 3;
float shootCooldown = 0.3f;
int zombieMaxHealth = 2;
int zombieDamage = 10;
float zombieAttackCooldown = 1.0f;
float zombieAttackRange = 0.5f;
float zombieBaseSpeed = 0.6f;
float zombieSpeedPerWave = 0.08f;
float zombieMaxSpeed = 1.6f;
float zombieHitboxRadius = 0.3f;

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

float playerHitboxRadius = 0.2f;

//player state
int playerHealth = 100;
int ammo = 12;
float shootTimer = 0.0f;
int wave = 0;
int kills = 0;
int killsPerWave = 0;
float survivalTime = 0.0f;

//miniaudio sound engine
ma_engine soundEngine;
ma_sound musicLoop;

//maze, # = wall, one char = 1x1 cell, row = z, column = x
const int gridSize = 20;
Map newMap("map.txt");

int distMap[gridSize][gridSize]; //distance (in cells) from every cell to the player, -1 = unreachable
glm::ivec2 dirs[4] = {glm::ivec2(1, 0), glm::ivec2(-1, 0), glm::ivec2(0, 1), glm::ivec2(0, -1)};

struct textChar{
    unsigned int glyphTextureID;
    glm::ivec2 glyphSize;
    glm::ivec2 bearing;
    unsigned int advance;
};

std::map<GLchar, textChar> textChars;

struct zombie{
    glm::vec2 pos;
    int health;
    float attackTimer;
};

std::vector<zombie> zombies;
std::vector<glm::vec2> ammoPickups;

bool isWall(float x, float z){
    if(x < 0.0f || z < 0.0f || x >= mapSize || z >= mapSize)
        return true;
    return newMap.mapChar[(int)z][(int)x] == '#';
}

bool checkCollision(glm::vec2 pos2D, float radius){ //checks all 4 corners of the hitbox
    return isWall(pos2D.x - radius, pos2D.y - radius) || isWall(pos2D.x + radius, pos2D.y - radius)
        || isWall(pos2D.x - radius, pos2D.y + radius) || isWall(pos2D.x + radius, pos2D.y + radius);
}

glm::vec2 moveWithCollision(glm::vec2 pos, glm::vec2 delta, float radius){ //x and z separately so you slide along walls
    if(!checkCollision(pos + glm::vec2(delta.x, 0.0f), radius))
        pos.x += delta.x;
    if(!checkCollision(pos + glm::vec2(0.0f, delta.y), radius))
        pos.y += delta.y;
    return pos;
}

void moveCamera(glm::vec3 movementDelta){
    glm::vec2 newPos = moveWithCollision(glm::vec2(camPos.x, camPos.z), glm::vec2(movementDelta.x, movementDelta.z), playerHitboxRadius);
    camPos.x = newPos.x;
    camPos.z = newPos.y;
}

//BFS from the player's cell, zombies follow it downhill
void updateDistMap(){
    std::fill(&distMap[0][0], &distMap[0][0] + gridSize * gridSize, -1);
    glm::ivec2 start = glm::ivec2((int)camPos.x, (int)camPos.z);
    std::queue<glm::ivec2> queue;
    distMap[start.y][start.x] = 0;
    queue.push(start);
    while(!queue.empty()){
        glm::ivec2 cell = queue.front();
        queue.pop();
        for(int i=0;i<4;i++){
            glm::ivec2 next = cell + dirs[i];
            if(isWall(next.x + 0.5f, next.y + 0.5f) || distMap[next.y][next.x] != -1)
                continue;
            distMap[next.y][next.x] = distMap[cell.y][cell.x] + 1;
            queue.push(next);
        }
    }
}

//random reachable cell at least minDist cells away from the player
glm::vec2 randomFreeCell(int minDist){
    while(true){
        int x = rand() % gridSize;
        int z = rand() % gridSize;
        if(distMap[z][x] >= minDist)
            return glm::vec2(x + 0.5f, z + 0.5f);
    }
}

void startWave(){
    ma_engine_play_sound(&soundEngine, "assets/audio/newwave.wav", NULL);
    wave++;
    killsPerWave = 0;
    updateDistMap();
    int count = 2 + wave * 2;
    for(int i=0;i<count;i++)
        zombies.push_back({randomFreeCell(8), zombieMaxHealth, 0.0f});
    //std::cout << "Wave " << wave << ": " << count << " zombies" << std::endl;
}

void resetGame(){
    shootTimer = shootCooldown;
    camPos = glm::vec3(0.5f, 0.0f, 0.5f);
    playerHealth = playerMaxHealth;
    ammo = startAmmo;
    wave = 0;
    kills = 0;
    killsPerWave = 0;
    survivalTime = 0.0f;
    zombies.clear();
    ammoPickups.clear();
    updateDistMap();
    for(int i=0;i<ammoPickupCount;i++)
        ammoPickups.push_back(randomFreeCell(3));
    startWave();
}

void updateZombies(){
    updateDistMap();
    glm::vec2 playerPos = glm::vec2(camPos.x, camPos.z);
    float speed = std::min(zombieBaseSpeed + wave * zombieSpeedPerWave, zombieMaxSpeed);
    for(auto& enemy : zombies){
        //go to the neighbour cell closer to the player, or straight at him in the same cell
        glm::vec2 target = playerPos;
        glm::ivec2 cell = glm::ivec2((int)enemy.pos.x, (int)enemy.pos.y);
        int bestDist = distMap[cell.y][cell.x];
        for(int i=0;i<4;i++){
            glm::ivec2 next = cell + dirs[i];
            if(!isWall(next.x + 0.5f, next.y + 0.5f) && distMap[next.y][next.x] != -1 && distMap[next.y][next.x] < bestDist){
                bestDist = distMap[next.y][next.x];
                target = glm::vec2(next.x + 0.5f, next.y + 0.5f);
            }
        }
        float distToPlayer = glm::length(playerPos - enemy.pos);
        if(distToPlayer > 0.4f && glm::length(target - enemy.pos) > 0.01f){
            glm::vec2 step = glm::normalize(target - enemy.pos) * speed * deltaTime;
            enemy.pos = moveWithCollision(enemy.pos, step, zombieHitboxRadius);
        }
        enemy.attackTimer -= deltaTime;
        if(distToPlayer <= zombieAttackRange && enemy.attackTimer <= 0.0f){
            ma_engine_play_sound(&soundEngine, "assets/audio/playerhurt.wav", NULL);
            playerHealth -= zombieDamage;
            enemy.attackTimer = zombieAttackCooldown;
        }
    }
    if(zombies.empty())
        startWave();
}

void updatePickups(){
    glm::vec2 playerPos = glm::vec2(camPos.x, camPos.z);
    for(auto& pickup : ammoPickups){
        if(glm::length(pickup - playerPos) < 0.4f && ammo < maxAmmo){
            ma_engine_play_sound(&soundEngine, "assets/audio/ammopickup.wav", NULL);
            ammo = std::min(ammo + ammoPerPickup, maxAmmo);
            pickup = randomFreeCell(5);
        }
    }
}

//hit detection - ray from the camera, closest zombie in front of the wall gets hit
void shoot(){
    shootTimer = shootCooldown;
    if(ammo <= 0){
        ma_engine_play_sound(&soundEngine, "assets/audio/noammo.wav", NULL);
        return;
    }
    ma_engine_play_sound(&soundEngine, "assets/audio/gunshot.wav", NULL);
    ammo--;
    glm::vec2 rayStart = glm::vec2(camPos.x, camPos.z);
    glm::vec2 rayDir = glm::normalize(glm::vec2(camFront.x, camFront.z));
    float wallDist = 0.0f;
    while(wallDist < 30.0f && !isWall(rayStart.x + rayDir.x * wallDist, rayStart.y + rayDir.y * wallDist))
        wallDist += 0.02f;
    int hitIndex = -1;
    float hitDist = wallDist;
    for(int i=0;i<(int)zombies.size();i++){
        float along = glm::dot(zombies[i].pos - rayStart, rayDir); //distance along the ray to the closest point
        if(along > 0.0f && along < hitDist && glm::length(zombies[i].pos - (rayStart + rayDir * along)) <= zombieHitboxRadius){
            hitDist = along;
            hitIndex = i;
        }
    }
    if(hitIndex != -1){
        zombies[hitIndex].health--;
        if(zombies[hitIndex].health <= 0){
            ma_engine_play_sound(&soundEngine, "assets/audio/zombiedeath.wav", NULL);
            zombies.erase(zombies.begin() + hitIndex);
            kills++;
            killsPerWave++;
        }
        else{
            ma_engine_play_sound(&soundEngine, "assets/audio/zombiehurt.wav", NULL);
        }
    }
}

//one wall face, same format as outer_wallVert
void addWallFace(std::vector<float>& verts, glm::vec2 a, glm::vec2 b){
    float face[] = {
        a.x,  1.0f, a.y,  /*|*/  0.0f, 1.0f,
        a.x, -0.5f, a.y,  /*|*/  0.0f, 0.0f,
        b.x, -0.5f, b.y,  /*|*/  1.0f, 0.0f,
        a.x,  1.0f, a.y,  /*|*/  0.0f, 1.0f,
        b.x, -0.5f, b.y,  /*|*/  1.0f, 0.0f,
        b.x,  1.0f, b.y,  /*|*/  1.0f, 1.0f
    };
    verts.insert(verts.end(), face, face + 30);
}

//only faces that touch an empty cell are added
std::vector<float> buildMazeVertices(){
    std::vector<float> verts;
    for(int z=0;z<gridSize;z++){
        for(int x=0;x<gridSize;x++){
            if(newMap.mapChar[z][x] != '#')
                continue;
            if(!isWall(x - 0.5f, z + 0.5f)) addWallFace(verts, glm::vec2(x, z), glm::vec2(x, z + 1));
            if(!isWall(x + 1.5f, z + 0.5f)) addWallFace(verts, glm::vec2(x + 1, z), glm::vec2(x + 1, z + 1));
            if(!isWall(x + 0.5f, z - 0.5f)) addWallFace(verts, glm::vec2(x, z), glm::vec2(x + 1, z));
            if(!isWall(x + 0.5f, z + 1.5f)) addWallFace(verts, glm::vec2(x, z + 1), glm::vec2(x + 1, z + 1));
        }
    }
    return verts;
}

//flat rectangle, used for the hud and the ammo pickup billboard
void addQuad2D(std::vector<float>& verts, float x1, float y1, float x2, float y2){
    float quad[] = {
        x1, y1, 0.0f,  /*|*/  0.0f, 0.0f, //BL
        x1, y2, 0.0f,  /*|*/  0.0f, 1.0f, //TL
        x2, y2, 0.0f,  /*|*/  1.0f, 1.0f, //TR
        x2, y2, 0.0f,  /*|*/  1.0f, 1.0f, //TR (2)
        x2, y1, 0.0f,  /*|*/  1.0f, 0.0f, //BR
        x1, y1, 0.0f,  /*|*/  0.0f, 0.0f  //BL (2)
    };
    verts.insert(verts.end(), quad, quad + 30);
}

//VAO with the same layout as the others (3 pos + 2 tex coords)
unsigned int makeVAO(const float* verts, int size, GLenum usage, unsigned int& VBO){
    unsigned int VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, size, verts, usage);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    return VAO;
}

//1x1 texture with one color, for ui bars and temp ammo boxes
unsigned int makeColorTexture(unsigned char r, unsigned char g, unsigned char b){
    unsigned char pixel[] = {r, g, b, 255};
    unsigned int tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    return tex;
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

    if(playerHealth > 0){
        if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            moveDir += camSpeed * camFront;
        if(glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            moveDir -= camSpeed * camFront;
        if(glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            moveDir -= glm::normalize(glm::cross(camFront, camUp)) * camSpeed;
        if(glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            moveDir += glm::normalize(glm::cross(camFront, camUp)) * camSpeed;
    }
    if (glm::length(moveDir) > 0.0f){
        moveCamera(moveDir);
    }

    //shooting
    shootTimer -= deltaTime;
    if(glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS && shootTimer <= 0.0f && playerHealth > 0)
        shoot();

    //reset game
    if(glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS && shootTimer <= 0.0f)
        resetGame();
}

//mouse processing
void mouse_callback(GLFWwindow* window, double posX_in, double posY_in){
    if(playerHealth > 0){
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
}

void render_text(Shader &textShader, std::string text, float x, float y, float scale, glm::vec3 color, unsigned int textVAO, unsigned int textVBO){
    textShader.use();
    glUniform3f(glGetUniformLocation(textShader.programID, "textColor"), color.x, color.y, color.z);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(textVAO);

    //iterator
    std::string::const_iterator ci;
    for(ci = text.begin(); ci != text.end(); ci++){
        textChar ch = textChars[*ci];

        float xpos = x + ch.bearing.x * scale;
        float ypos = y - (ch.glyphSize.y - ch.bearing.y) * scale;

        float w = ch.glyphSize.x * scale;
        float h = ch.glyphSize.y * scale;
        float vertices[6][4] = {
            { xpos,     ypos + h, 0.0f, 0.0f },
            { xpos,     ypos,     0.0f, 1.0f },
            { xpos + w, ypos,     1.0f, 1.0f },
            { xpos,     ypos + h, 0.0f, 0.0f },
            { xpos + w, ypos,     1.0f, 1.0f },
            { xpos + w, ypos + h, 1.0f, 0.0f }
        };

        glBindTexture(GL_TEXTURE_2D, ch.glyphTextureID);
        glBindBuffer(GL_ARRAY_BUFFER, textVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        //advance to next glyph
        x += (ch.advance >> 6) * scale;
    }
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

//main
int main(){
    srand(time(0));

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
    std::cout<<glGetString(GL_VERSION)<<std::endl;

    //sound engine init
    ma_engine_init(NULL, &soundEngine);

    //music
    if (ma_sound_init_from_file(&soundEngine, "assets/audio/musicloop.wav", 0, NULL, NULL, &musicLoop) != MA_SUCCESS){
        std::cout << "Failed to load music!";
        return -1;
    }
    ma_sound_set_volume(&musicLoop, music_volume);
    ma_sound_set_looping(&musicLoop, MA_TRUE);
    ma_sound_start(&musicLoop);

    //font loading
    FT_Library ft;
    if(FT_Init_FreeType(&ft))
    {
        std::cout << "ERROR::FREETYPE: Could not init FreeType Library" << std::endl;
        return -1;
    }

    std::string fontName = "assets/fonts/VCR_OSD_MONO_1.001.ttf";
    if(fontName.empty())
    {
        std::cout << "ERROR::FREETYPE: Failed to load fontName" << std::endl;
        return -1;
    }

    FT_Face fontFace;
    if(FT_New_Face(ft, fontName.c_str(), 0, &fontFace)) {
        std::cout << "ERROR::FREETYPE: Failed to load font" << std::endl;
        return -1;
    }
    else{
        FT_Set_Pixel_Sizes(fontFace, 0, 48);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        for(unsigned char ch = 0; ch < 128; ch++){
            if(FT_Load_Char(fontFace, ch, FT_LOAD_RENDER)){
                std::cout << "ERROR::FREETYPE: Failed to load Glyph" << std::endl;
                continue;
            }

            //generate font texture
            unsigned int fontTex;
            glGenTextures(1, &fontTex);
            glBindTexture(GL_TEXTURE_2D, fontTex);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, fontFace->glyph->bitmap.width, fontFace->glyph->bitmap.rows, 0, GL_RED, GL_UNSIGNED_BYTE, fontFace->glyph->bitmap.buffer);

            //font texture parameters
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

            //storing characters
            textChar newTextChar = {
                fontTex,
                glm::ivec2(fontFace->glyph->bitmap.width, fontFace->glyph->bitmap.rows),
                glm::ivec2(fontFace->glyph->bitmap_left, fontFace->glyph->bitmap_top),
                static_cast<unsigned int>(fontFace->glyph->advance.x)
            };
            textChars.insert(std::pair<char, textChar>(ch, newTextChar));
        }
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    FT_Done_Face(fontFace);
    FT_Done_FreeType(ft);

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

    std::vector<float> ammoVert;
    addQuad2D(ammoVert, -0.12f, -0.12f, 0.12f, 0.12f);
    std::vector<float> mazeVert = buildMazeVertices();
    std::vector<float> hudVert; //health background + health + one quad per bullet, rebuilt every frame

    //vertex buffer and vertex array objects
    unsigned int floorVBO, outer_wallVBO, zombieVBO, crosshairVBO, textVBO;
    glGenBuffers(1, &floorVBO);
    glGenBuffers(1, &outer_wallVBO);
    glGenBuffers(1, &zombieVBO);
    glGenBuffers(1, &crosshairVBO);
    glGenBuffers(1, &textVBO);

    unsigned int floorVAO, outer_wallVAO, zombieVAO, crosshairVAO, textVAO;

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

    //text VAO and VBO
    glGenVertexArrays(1, &textVAO);
    glBindVertexArray(textVAO);

    glBindBuffer(GL_ARRAY_BUFFER, textVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    //maze, ammo pickup and hud VAOs (hud changes every frame)
    unsigned int mazeVBO, ammoVBO, hudVBO;
    unsigned int mazeVAO = makeVAO(mazeVert.data(), mazeVert.size() * sizeof(float), GL_STATIC_DRAW, mazeVBO);
    unsigned int ammoVAO = makeVAO(ammoVert.data(), ammoVert.size() * sizeof(float), GL_STATIC_DRAW, ammoVBO);
    unsigned int hudVAO = makeVAO(NULL, 30 * 64 * sizeof(float), GL_DYNAMIC_DRAW, hudVBO);

    //textures
    Texture wallTex("assets/textures/wall.png");
    Texture ceilingTex("assets/textures/ceiling.png");
    Texture floorTex("assets/textures/floor.png");
    Texture zombie1Tex("assets/textures/zombie1.png");
    Texture zombie2Tex("assets/textures/zombie2.png");
    Texture crosshairTex("assets/textures/crosshair.png");

    unsigned int grayTex = makeColorTexture(60, 60, 60);
    unsigned int redTex = makeColorTexture(200, 20, 20);
    unsigned int yellowTex = makeColorTexture(230, 200, 40);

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

    //text shader program
    Shader textShader("src/shaders/text_vertex.glsl", "src/shaders/text_frag.glsl");
    glm::mat4 textProjection = glm::ortho(0.0f, static_cast<float>(window_width), 0.0f, static_cast<float>(window_height));
    textShader.use();
    glUniformMatrix4fv(glGetUniformLocation(textShader.programID, "projection"), 1, GL_FALSE, glm::value_ptr(textProjection));

    //projection
    glm::mat4 projection = glm::perspective(glm::radians(fov), (float)window_width / (float)window_height, 0.05f, 100.0f);
    wallShader.use();
    wallShader.setMat4("projection", projection);
    floorShader.use();
    floorShader.setMat4("projection", projection);
    zombieShader.use();
    zombieShader.setMat4("projection", projection);

    resetGame();

    //main loop
    while(!glfwWindowShouldClose(window)){
        //time logic
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = std::min(currentFrame - lastFrame, 0.05f); //so lag spikes don't let you walk through walls
        lastFrame = currentFrame;
        survivalTime += deltaTime;

        //input
        processInput(window);

        //game logic
        if(playerHealth > 0){
            updateZombies();
            updatePickups();
        }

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
        zombie1Tex.bindTex();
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
        zombieShader.setMat4("model", model);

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

        //outer wall rotation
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

        //render - maze walls
        wallShader.setMat4("model", glm::mat4(1.0f));
        glBindVertexArray(mazeVAO);
        glDrawArrays(GL_TRIANGLES, 0, (int)mazeVert.size() / 5);

        //render - ammo pickups
        zombieShader.use();
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, yellowTex);
        glBindVertexArray(ammoVAO);
        for(const auto& pickup : ammoPickups){
            zombieShader.setMat4("model", glm::translate(glm::mat4(1.0f), glm::vec3(pickup.x, -0.38f, pickup.y)));
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }

        //render - zombies (far to near, so transparency works)
        glm::vec2 camPos2D = glm::vec2(camPos.x, camPos.z);
        std::sort(zombies.begin(), zombies.end(), [camPos2D](const zombie& a, const zombie& b){
            return glm::length(a.pos - camPos2D) > glm::length(b.pos - camPos2D);
        });

        //zombie "animation"
        if((int)survivalTime % 2 == 0 && playerHealth > 0){
            zombie1Tex.bindTex();
        }
        else{
            zombie2Tex.bindTex();
        }

        glBindVertexArray(zombieVAO);
        for(const auto& enemy : zombies){
            zombieShader.setMat4("model", glm::translate(glm::mat4(1.0f), glm::vec3(enemy.pos.x, -0.1f, enemy.pos.y)));
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }

        //hud - rendered only when player is alive
        if(playerHealth > 0){
            //render - hud (health bar bottom left, bullets bottom right)
            glDisable(GL_DEPTH_TEST);
            uiShader.use();
            hudVert.clear();
            addQuad2D(hudVert, -0.95f, -0.95f, -0.45f, -0.88f);
            addQuad2D(hudVert, -0.95f, -0.95f, -0.95f + 0.5f * std::max(playerHealth, 0) / playerMaxHealth, -0.88f);
            for(int i=0;i<ammo;i++)
                addQuad2D(hudVert, 0.94f - i * 0.015f, -0.95f, 0.95f - i * 0.015f, -0.85f);
            glBindVertexArray(hudVAO);
            glBindBuffer(GL_ARRAY_BUFFER, hudVBO);
            glBufferSubData(GL_ARRAY_BUFFER, 0, hudVert.size() * sizeof(float), hudVert.data());
            glActiveTexture(GL_TEXTURE3);
            glBindTexture(GL_TEXTURE_2D, grayTex);
            glDrawArrays(GL_TRIANGLES, 0, 6);
            glBindTexture(GL_TEXTURE_2D, redTex);
            glDrawArrays(GL_TRIANGLES, 6, 6);
            glBindTexture(GL_TEXTURE_2D, yellowTex);
            glDrawArrays(GL_TRIANGLES, 12, (int)hudVert.size() / 5 - 12);

            //render - crosshair
            crosshairTex.bindTex();
            glBindVertexArray(crosshairVAO);
            glDrawArrays(GL_TRIANGLES, 0, 6);

            //render - text
            std::string waveText = "Wave: " + std::to_string(wave);
            render_text(textShader, waveText, 30.0f, 1010.0f, 1.0f, glm::vec3(1.0f, 1.0f, 1.0f), textVAO, textVBO);

            std::string remainingText = "Remaining zombies: " + std::to_string((2 + wave * 2) - killsPerWave);
            render_text(textShader, remainingText, 30.0f, 960.0f, 1.0f, glm::vec3(1.0f, 1.0f, 1.0f), textVAO, textVBO);

            std::string healthText = std::to_string(playerHealth) + "/100";
            render_text(textShader, healthText, 50.0f, 90.0f, 1.0f, glm::vec3(1.0f, 1.0f, 1.0f), textVAO, textVBO);

            std::string ammoText = std::to_string(ammo) + "/" + std::to_string(maxAmmo);
            render_text(textShader, ammoText, 1730.0f, 90.0f, 1.0f, glm::vec3(1.0f, 1.0f, 1.0f), textVAO, textVBO);
        }
        else{
            //std::cout << "Game over! Wave: " << wave << ", kills: " << kills << ", time: " << (int)survivalTime << "s" << std::endl;
            std::string gameOverText1 = "Game Over!";
            render_text(textShader, gameOverText1, 730.0f, 650.0f, 1.5f, glm::vec3(1.0f, 0.0f, 0.0f), textVAO, textVBO);
            std::string gameOverText2 = "Waves: " + std::to_string(wave - 1);
            render_text(textShader, gameOverText2, 810.0f, 580.0f, 1.0f, glm::vec3(1.0f, 1.0f, 1.0f), textVAO, textVBO);
            std::string gameOverText3 = "Kills: " + std::to_string(kills);
            render_text(textShader, gameOverText3, 810.0f, 530.0f, 1.0f, glm::vec3(1.0f, 1.0f, 1.0f), textVAO, textVBO);
            std::string gameOverText4 = "Press R to restart";
            render_text(textShader, gameOverText4, 570.0f, 400.0f, 1.5f, glm::vec3(1.0f, 1.0f, 1.0f), textVAO, textVBO);
        }

        //continue the window
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    //exiting
    glfwTerminate();
    return 0;
}
