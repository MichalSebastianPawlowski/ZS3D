#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 TexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main(){
    mat4 viewModel = view * model;

    float scaleX = length(vec3(model[0]));
    float scaleY = length(vec3(model[1]));
    float scaleZ = length(vec3(model[2]));

    viewModel[0][0] = scaleX;
    viewModel[0][1] = 0.0;
    viewModel[0][2] = 0.0;

    viewModel[2][0] = 0.0;
    viewModel[2][1] = 0.0;
    viewModel[2][2] = scaleZ;

    gl_Position = projection * viewModel * vec4(aPos, 1.0f);
    TexCoord = vec2(aTexCoord.x, aTexCoord.y);
}
