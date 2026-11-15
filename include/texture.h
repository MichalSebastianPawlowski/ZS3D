#ifndef TEXTURE_H
#define TEXTURE_H

#include<glad/glad.h>
#include<stb_image.h>
#include<iostream>

class Texture{
public:
    unsigned int texVar;

    Texture(const char* texPath){
        int width, height, nrChannels;
        unsigned char* data;
        stbi_set_flip_vertically_on_load(true);

        glGenTextures(1, &texVar);
        glBindTexture(GL_TEXTURE_2D, texVar);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        data = stbi_load(texPath, &width, &height, &nrChannels, 0);

        if(data){
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
            glGenerateMipmap(GL_TEXTURE_2D);
        }
        else{
            std::cout << "Failed to load texture" << std::endl;
        }

        stbi_image_free(data);
    }

    void bindTex(){
        glBindTexture(GL_TEXTURE_2D, texVar);
    }
};

#endif
