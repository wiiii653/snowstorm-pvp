#version 120
uniform sampler2D source;
uniform vec2 texel;
uniform float scale;
uniform float strength;
uniform float warmth;

void main()
{
    vec2 p = gl_TexCoord[0].xy * 2.0 - 1.0;
    vec2 r = p * p;
    // Leave the native grid intact at 1x. Bend the edges inward at 2x and up.
    float tube = strength * step(2.0, scale);
    vec2 q = p * (1.0 + tube * (vec2(0.003) + r.yx * vec2(0.020, 0.029)));
    vec2 uv = 0.5 * (q + 1.0);
    vec3 c = texture2D(source, uv).rgb;
    vec3 left = texture2D(source, uv - vec2(texel.x, 0.0)).rgb;
    vec3 right = texture2D(source, uv + vec2(texel.x, 0.0)).rgb;
    vec3 above = texture2D(source, uv + vec2(0.0, texel.y)).rgb;
    vec3 below = texture2D(source, uv - vec2(0.0, texel.y)).rgb;

    // Retain a sharp central sample. Only bright phosphors spill into neighbours.
    vec3 glow = max(left - 0.70, 0.0) + max(right - 0.70, 0.0)
              + max(above - 0.70, 0.0) + max(below - 0.70, 0.0);
    c.rb += tube * 0.08 * r.x * (vec2(left.r, right.b) - c.rb);
    c += strength * 0.21 * glow * (1.0 - c);

    // Anchor the mask to the output raster so it cannot crawl across lettering.
    float row = fract(gl_FragCoord.y / max(2.0, scale));
    float stripe = mod(floor(gl_FragCoord.x), 3.0);
    vec3 mask = 1.0 - step(0.5, abs(stripe - vec3(0.0, 1.0, 2.0)));
    c *= 1.0 + tube * (0.10 - 0.23 * step(0.5, row) + 0.075 * (mask - 0.333));

    float rim = dot(r, vec2(0.5));
    c *= 1.0 - (0.19 * strength + 0.105 * warmth) * rim * rim;
    c *= 1.0 + warmth * vec3(0.065, -0.012, -0.070);
    float edge = max(abs(q.x), abs(q.y));
    float bezel = step(2.0, scale) * smoothstep(0.995, 1.002, edge);
    gl_FragColor = vec4(mix(c, vec3(0.018, 0.024, 0.069), bezel), 1.0);
}
