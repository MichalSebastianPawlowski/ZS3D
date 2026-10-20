#version 460 core

out vec4 fragTex;

in vec2 TexCoord;

uniform sampler2D texture1;

void main(){
    fragTex = texture(texture1, TexCoord);
}
