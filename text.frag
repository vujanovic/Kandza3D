#version 330 core

in vec2 chUV;
out vec4 outCol;

uniform sampler2D uTex;
uniform vec4 uColor;

void main()
{
    outCol = vec4(uColor.rgb, uColor.a * texture(uTex, chUV).a);
}
