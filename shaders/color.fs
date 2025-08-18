#version 330

in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;

void main() {
	float c = texture(texture0, fragTexCoord).r * 255;
	finalColor = vec4(vec3(c), 1.0);
}
