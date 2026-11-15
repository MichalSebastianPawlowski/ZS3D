#version 460 core

out vec4 FragTex;

in vec2 TexCoord;

uniform sampler2D textureID;

void main(){
    FragTex = texture(textureID, TexCoord);
}
