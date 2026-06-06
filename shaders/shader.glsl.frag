#version 460

layout(location=0) in vec4 colour;
layout(location=0) out vec4 Fragcolour;

void main(){
    Fragcolour = colour;
}