precision highp float;
varying highp vec2 uv;
uniform sampler2D textureSampler2D;
uniform vec2 uvRegion;

void main()
{
    vec2 sampleAt = vec2(uv.x * uvRegion.x, 1.0 - (1.0 - uv.y) * uvRegion.y);
    vec4 pixel = texture2D(textureSampler2D, sampleAt);
    float alpha = sqrt(pixel.a);
    float peak = max(pixel.r, max(pixel.g, pixel.b));
    gl_FragColor = vec4(pixel.rgb / max(peak, max(alpha, 1.0 / 256.0)), alpha);
}
