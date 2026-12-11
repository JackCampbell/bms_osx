attribute vec2 attributePosition;
attribute vec2 attributeUV;
varying highp vec2 uv;

void main()
{
    gl_Position = vec4(attributePosition, 0.0, 1.0);
    uv = attributeUV;
}
