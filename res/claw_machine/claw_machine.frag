#version 330 core
in vec3 worldPos; in vec3 normal; in vec2 uv;
uniform sampler2D tex;
uniform vec3 lightPos, cameraPos;
uniform float alpha;
uniform float specular;              // jacina highligha 0 = matirano
uniform vec3 lampPos, lampColor;     // lampica na krovu
uniform float lampRange;
uniform vec3 emission;               // svetlo od lampe
out vec4 color;
void main() {
    vec3 N = normalize(normal), V = normalize(cameraPos - worldPos), L = normalize(lightPos - worldPos);
    if (dot(N, V) < 0.0) N = -N;
    float light = 0.45 + 0.60 * max(dot(N, L), 0.0);
    float shine = specular * pow(max(dot(N, normalize(L + V)), 0.0), 32.0);

    vec3 toLamp = lampPos - worldPos;
    float d = length(toLamp) / lampRange;
    vec3 lamp = lampColor * (0.15 + max(dot(N, normalize(toLamp)), 0.0)) / (1.0 + d * d);

    vec3 glow = emission * (0.6 + 0.4 * max(dot(N, V), 0.0));   // tamnije na krajevima da bude smooth
    color = vec4(texture(tex, uv).rgb * (light + lamp) + shine + glow, alpha);
}
