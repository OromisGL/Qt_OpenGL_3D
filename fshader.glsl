
uniform sampler2D texture;
uniform sampler2D grasTexture;
uniform sampler2D transparent_gras;

uniform float time;
uniform int u_useSecond;

uniform vec3  u_lightPos;
uniform float u_ambient;
uniform float u_tile;

varying vec2 v_texcoord;
varying vec3 v_normal;
varying vec3 v_globalPos;

//! [0]
void main()
{

    if (u_useSecond == 2) {
        gl_FragColor = vec4(1.0, 1.0, 0.8, 1.0);
        return;
    }

    vec4 baseColor;

    if (u_useSecond == 1) {
        baseColor = texture2D(grasTexture, v_texcoord * 0.5);
    } else if (u_useSecond == 4) {
        vec4 c = texture2D(transparent_gras, v_texcoord);
        if (c.a < 0.5)
            discard;
        // gl_FragColor = vec4(v_texcoord, 0.0, 1.0);
        gl_FragColor = vec4(c.rgb, 1.0);
        return;
    } else {
        // Set fragment color from texture
        baseColor = texture2D(texture, v_texcoord);
    }

    vec3 N = normalize(v_normal);
    vec3 L = normalize(u_lightPos - v_globalPos);

    float diff = max(dot(N,L), 0.0);

    //gl_FragColor= vec4(diff);

    vec3 light = vec3(u_ambient) + diff * vec3(1.0, 1.0, 0.8);
    gl_FragColor = vec4(baseColor.rgb * light, 1.0);

}
//! [0]

