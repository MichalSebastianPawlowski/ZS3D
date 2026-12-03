#version 330 core

out vec4 FragTex;

in vec2 TexCoord;

uniform sampler2D texture2;

void main(){
    FragTex = texture(texture2, TexCoord);
}
