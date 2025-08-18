precision mediump float;

varying vec2 fragTexCoord;
uniform sampler2D texture0;

void main() {
	float c = texture2D(texture0, fragTexCoord).r * 255.0;
	gl_FragColor = vec4(vec3(c), 1.0);
}
