#ifdef GL_ES
precision highp float;
#endif

varying highp vec2 uv;
uniform sampler2D textureSampler2D;
uniform vec2 uvRegion;

void main()
{
    float flippedV = 1.0 - uv.y;
    vec2 sampleAt = vec2(uv.x * uvRegion.x, 1.0 - flippedV * uvRegion.y);
    vec4 pixel = texture2D(textureSampler2D, sampleAt);

    float alpha = sqrt(pixel.a);
    float peakChannel = max(pixel.r, max(pixel.g, pixel.b));
    const float minScale = 1.0 / 256.0;
    float scale = max(peakChannel, max(alpha, minScale));
    gl_FragColor = vec4(pixel.rgb / scale, alpha);
}
