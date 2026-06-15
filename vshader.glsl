
uniform mat4 mvp_matrix;
uniform mat4 m_matrix;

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

    // Calculate vertex position in screen space
    gl_Position = mvp_matrix * a_position;
    v_globalPos = (m_matrix * a_position).xyz;

    if (u_useSecond == 4) {
        vec4 pos = a_position;
        pos.x += sin(time * 2.0 + a_position.x * 0.5) * 0.15 * a_position.y;
        gl_Position = mvp_matrix * pos;
        v_globalPos = (m_matrix * pos).xyz;
    }

    // Pass texture coordinate to fragment shader
    // Value will be automatically interpolated to fragments inside polygon faces
    v_texcoord = a_texcoord;
    v_normal = normalize((m_matrix * vec4(a_normal, 1.0)).xyz);

}
//! [0]
