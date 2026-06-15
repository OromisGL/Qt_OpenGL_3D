
#version 120
#extension GL_ARB_draw_instanced : enable

uniform mat4 mvp_matrix;
uniform mat4 m_matrix;

uniform vec3 u_offsets[100];

attribute vec4 a_position;
attribute vec2 a_texcoord;
attribute vec3 a_normal;

varying vec2 v_texcoord;
varying vec3 v_normal;
varying vec3 v_globalPos;

uniform float time;
uniform int u_useSecond;

//! [0]
void main()
{
    vec4 finalPos = a_position;

    if (u_useSecond == 4) {
        vec3 offset = u_offsets[gl_InstanceIDARB];
        // wind animation — phase varies per instance via offset.x
        float windX = sin(time * 2.0 + offset.x * 0.3) * 0.15 * a_position.y;
        finalPos = a_position + vec4(offset.x + windX, offset.y, offset.z, 0.0);
    }

    gl_Position = mvp_matrix * finalPos;
    v_globalPos = (m_matrix * finalPos).xyz;

    // Pass texture coordinate to fragment shader
    v_texcoord = a_texcoord;
    v_normal = normalize(mat3(m_matrix) * a_normal);
}
//! [0]
