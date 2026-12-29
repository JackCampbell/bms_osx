#ifdef GL_ES
precision highp float;
#endif // GL_ES

uniform sampler2D textureSampler2D;
uniform vec2 uvRegion;

varying vec2 varyingUV;

void main() {
    vec2 uvOffset = vec2(0.0, 1.0 - uvRegion.y);
    vec4 textureColor = texture2D(textureSampler2D, varyingUV * uvRegion + uvOffset);

    textureColor.a = sqrt(textureColor.a);
    textureColor.rgb /= max(textureColor.a, 0.00390625);

    float rgbNormalizationDenominator = max(1.0, max(textureColor.r, max(textureColor.g, textureColor.b)));

    textureColor.rgb /= rgbNormalizationDenominator;

    gl_FragColor = textureColor;
}
