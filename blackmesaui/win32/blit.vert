attribute vec2 attributePosition;
attribute vec2 attributeUV;

varying vec2 varyingUV;

void main() {
    varyingUV = attributeUV;
    gl_Position = vec4(attributePosition.xy, 0.0, 1.0);
}
