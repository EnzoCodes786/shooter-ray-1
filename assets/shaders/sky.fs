in vec2 uv;
out vec4 outColor;
uniform mat4 uInvVP;
uniform vec4 uSkyFx;   // clouds, stars, ridge height, snow on the mountains
uniform int uDetail;   // quality preset
float cover(vec2 p, float n) { return n * .6 + fbm(p * 2.3 - uTime * .012 + n * 1.5) * .55; }
float ridged(vec2 p) { float a = .5, r = 0.; for (int i = 0; i < 5; i++) { float v = 1. - abs(vnoise(p) * 2. - 1.); r += a * v * v; p = p * 2.07 + 11.3; a *= .5; } return r; }
void main() {
    vec4 a = uInvVP * vec4(uv * 2. - 1., 1, 1); vec3 d = normalize(a.xyz / a.w - uViewPos);
    vec3 c = skyGradient(d);
    float s = dot(d, uSunDir);
    float up = max(d.y, 0.);
    if (uSkyFx.y > 0. && d.y > 0.) {
        vec3 q = d * 190.; vec3 i = floor(q);
        float h = fract(sin(dot(i, vec3(12.99, 78.23, 37.7))) * 43758.5453);
        vec3 f = fract(q) - .5;
        c += uSkyFx.y * step(.9965, h) * smoothstep(.42, .0, length(f)) * (.6 + .4 * sin(uTime * 2. + h * 900.)) * vec3(.8, .9, 1.) * smoothstep(0., .25, d.y) * (1. + 2. * fract(h * 7919.));
        if (uDetail > 1) { float band = smoothstep(.42, 0., abs(dot(d, normalize(vec3(.6, .45, -.65))))); c += uSkyFx.y * band * band * pow(fbm(d.xz * 5. + d.y * 3.), 3.) * vec3(.10, .12, .19) * smoothstep(0., .3, d.y); } // a faint band of far stars
    }
    c += uSunCol * smoothstep(.99935, .9997, s) * 5.;
    if (uSkyFx.x > 0. && d.y > .01) {
        vec2 p = d.xz / (d.y + .12);
        float n = fbm(p * 1.1 + uTime * .008), lo = .62 - uSkyFx.x * .45, hi = .95 - uSkyFx.x * .3, m = cover(p, n), k = smoothstep(lo, hi, m);
        vec3 lit;
        if (uDetail > 1) { // thickness towards the sun decides how much light is left: bright rims, dark bellies
            vec2 l = uSunDir.xz / (uSunDir.y + .35) * .16; float thick = 0.; int steps = uDetail > 2 ? 4 : 2;
            for (int i = 1; i <= steps; i++) { vec2 q = p + l * float(i) * 4. / float(steps) * .5; thick += smoothstep(lo, hi, cover(q, fbm(q * 1.1 + uTime * .008))); }
            float t = exp(-thick / float(steps) * 1.9), silver = pow(max(s, 0.), 10.) * (1. - k) * 1.6; float wisp = fbm(p * 7. + n * 3. + uTime * .02); k = sat(k + (wisp - .5) * .42 * k * (1. - k) * 4.);
            lit = mix(uSkyHorizon * .62 + uSkyTop * .35, uSkyHorizon * 1.55 + uSunCol * (.12 + .30 * pow(max(s, 0.), 4.)), sat(t * 1.25 - k * .28 + (wisp - .5) * .3)) + uSunCol * silver * .5 * t;
            float high = smoothstep(.5, .85, fbm(vec2(p.x * .5 + p.y * .2, p.y * 2.2) + uTime * .004)) * .35; c = mix(c, uSkyHorizon * 1.4 + uSunCol * .1, high * smoothstep(.08, .4, d.y) * uSkyFx.x); // thin high cloud behind
        } else lit = mix(uSkyHorizon * .9 + uSkyTop * .4, uSkyHorizon * 1.5 + uSunCol * (.05 + .35 * pow(max(s, 0.), 4.)), sat(m * .9 - .35));
        c = mix(c, lit, k * smoothstep(.01, .16, d.y) * .92);
    }
    if (uSkyFx.z > 0.) {
        float an = atan(d.x, d.z), el = d.y;
        for (int i = 0; i < 3; i++) {
            float fi = float(i), x = an * (3. + fi * 2.) + fi * 11.3;
            // Blend across the seam at +-PI so the ridge line is continuous.
            float r0 = fbm(vec2(x, fi)), r1 = fbm(vec2(x - 2. * PI * (3. + fi * 2.), fi));
            float seam = smoothstep(2.6, 3.14159, an), r = mix(r0, r1, seam);
            float h = uSkyFx.z * (r * r * (1.25 - fi * .32) - fi * .05);
            float w = smoothstep(h + .0025, h - .0025, el);
            vec3 rock = mix(uFogCol, uAmbGround * .35, .22 + fi * .22);
            if (uDetail > 1 && el <= 0.) rock = fogColor(d);
            if (uDetail > 1 && w > 0. && el > 0.) { // faces and gullies, lit from the side the sun is on
                float g = 9. + fi * 5., bend = (fbm(vec2(an * 5., el * 9. + fi)) - .5) * 1.5; vec2 q = vec2(an * g + fi * 7. + bend, el * g * .85 + bend * .6), q1 = q - vec2(2. * PI * g, 0);
                float e = .06, h0 = mix(ridged(q), ridged(q1), seam), h1 = mix(ridged(q + vec2(e, 0)), ridged(q1 + vec2(e, 0)), seam), h2 = mix(ridged(q + vec2(0, e)), ridged(q1 + vec2(0, e)), seam);
                vec3 side = vec3(cos(an), 0, -sin(an)), nr = normalize(-vec3(d.x, 0, d.z) * .75 + vec3(0, .55, 0) - side * clamp((h1 - h0) / e, -1.6, 1.6) * .42 - vec3(0, 1, 0) * clamp((h2 - h0) / e, -1.6, 1.6) * .22);
                float li = sat(dot(nr, uSunDir)), top = smoothstep(.25, .95, el / max(h, 1e-3));
                vec3 al = mix(vec3(.17, .16, .16), vec3(.075, .085, .06), smoothstep(.55, .15, el / max(h, 1e-3) + (h0 - .5) * .5)); // forest low, bare rock high
                float sn = uSkyFx.w * smoothstep(.30, .85, nr.y * .8 + top * .35 + (h0 - .5) * .9); al = mix(al, vec3(.62, .67, .76), sn);
                vec3 face = al * (uSunCol * li * 1.15 + mix(uAmbGround, uAmbSky, nr.y * .5 + .5) * 1.25);
                float haze = mix(1., (.80 - fi * .10) * mix(1.08, .86, top), smoothstep(0., .05 + h * .3, el)); rock = mix(face, fogColor(d), sat(haze));
            }
            c = mix(c, rock, w);
        }
    }
    if (d.y < 0.) c = mix(c, uFogCol, sat(-d.y * 12.));
    c = mix(c, fogColor(d), sat(uFog.x * 26.) * exp(-up * 9.));
    outColor = vec4(c, 0);
}
