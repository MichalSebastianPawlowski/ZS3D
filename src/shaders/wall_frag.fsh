#version 460 core

out vec4 FragTex;

in vec2 TexCoord;

uniform sampler2D texture0;

void main(){
    FragTex = texture(texture0, TexCoord);
}
