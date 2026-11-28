#pragma once
// The ground, drawn by the graphics card: one full-screen pass that reads the world's tile data from textures.
// uA = (tile, elevation, vegetation, fire), uB = (owner low byte, owner high byte, building, road),
// uPal = realm colour for each village id (256 x 256).
namespace dm {
static const char* kMapVert = R"(#version 330 core
void main() { gl_Position = vec4(vec2(gl_VertexID & 1, gl_VertexID >> 1) * 4.0 - 1.0, 0.0, 1.0); }
)";
static const char* kMapFrag = R"(#version 330 core
uniform sampler2D uA, uB, uPal;
uniform vec2 uSize, uCam, uScreen;
uniform float uZoom, uTime, uWinter, uAutumn, uRealms, uClouds, uGrade, uAnim;
uniform vec3 uNight;
uniform int uOverlay;
out vec4 o;
const vec3 kTile[17] = vec3[17](vec3(22, 52, 104), vec3(44, 100, 164), vec3(224, 206, 152), vec3(116, 172, 82), vec3(46, 110, 58),
    vec3(146, 134, 104), vec3(108, 106, 112), vec3(236, 240, 246), vec3(242, 98, 24), vec3(74, 68, 64), vec3(196, 206, 200),
    vec3(84, 112, 72), vec3(228, 190, 118), vec3(64, 150, 150), vec3(92, 60, 104), vec3(168, 108, 154), vec3(132, 126, 138));
float tn(ivec2 p) {
    uint h = uint(p.x) * 73856093u ^ uint(p.y) * 19349663u;
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return float(h & 255u) / 255.0;
}
float vn(vec2 p) { // smooth value noise
    ivec2 i = ivec2(floor(p));
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(tn(i), tn(i + ivec2(1, 0)), f.x), mix(tn(i + ivec2(0, 1)), tn(i + ivec2(1, 1)), f.x), f.y);
}
ivec2 cl(ivec2 p) { return clamp(p, ivec2(0), ivec2(uSize) - 1); }
vec4 A(ivec2 p) { return texelFetch(uA, cl(p), 0) * 255.0; }
bool land(ivec2 p) { return A(p).r > 1.5; }
float L(vec2 p) { // land coverage, bilinear
    vec2 q = p - 0.5, f = fract(q);
    ivec2 b = ivec2(floor(q));
    return mix(mix(float(land(b)), float(land(b + ivec2(1, 0))), f.x), mix(float(land(b + ivec2(0, 1))), float(land(b + ivec2(1, 1))), f.x), f.y);
}
float H(vec2 p) { // elevation, smoothly interpolated between tile centres
    vec2 q = p - 0.5, f = smoothstep(0.0, 1.0, fract(q));
    ivec2 b = ivec2(floor(q));
    return mix(mix(A(b).g, A(b + ivec2(1, 0)).g, f.x), mix(A(b + ivec2(0, 1)).g, A(b + ivec2(1, 1)).g, f.x), f.y);
}
vec4 realm(ivec2 p) {
    vec4 b = texelFetch(uB, cl(p), 0) * 255.0;
    int id = int(b.r + 0.5) + int(b.g + 0.5) * 256;
    return id == 0 ? vec4(0.0) : texelFetch(uPal, ivec2(id & 255, id >> 8), 0);
}
// Bare ground of one tile. wp is the pixel's own position, so water, dunes and lava ripple finer than a tile.
vec4 ground(ivec2 t, vec2 wp) {
    vec4 a = A(t);
    int raw = int(a.r + 0.5), biome = (raw >> 5) + ((int(a.a + 0.5) & 1) << 3), tile = raw & 31; // the biome skin rides in the high bits of the tile id, a fourth bit in the alpha's low bit
    float n = tn(t), glow = 0.0;
    vec3 c = kTile[tile];
    if (tile <= 1) {
        float d = clamp((a.g - 60.0) / 60.0, 0.0, 1.0);
        float sh = 0.5 + 0.5 * sin(wp.x * 1.1 + wp.y * 0.8 + uTime * 1.3 + sin(wp.y * 0.6 - uTime * 0.7) * 1.6);
        c = mix(vec3(16, 44, 96), vec3(58, 122, 182), d) + sh * vec3(5, 8, 9);
        vec2 f = clamp(wp - vec2(t), 0.0, 1.0); // surf: a bright band hugging whichever side touches land
        float s = 0.0;
        if (land(t + ivec2(1, 0))) s = max(s, f.x);
        if (land(t - ivec2(1, 0))) s = max(s, 1.0 - f.x);
        if (land(t + ivec2(0, 1))) s = max(s, f.y);
        if (land(t - ivec2(0, 1))) s = max(s, 1.0 - f.y);
        float wave = 0.5 + 0.5 * sin(uTime * 2.0 + (wp.x + wp.y) * 1.7);
        c = mix(c, vec3(226, 240, 248), smoothstep(0.45 + 0.3 * wave, 1.0, s) * 0.75);
        float gl = smoothstep(0.80, 1.0, vn(wp * 2.4 + vec2(uTime * 0.55, -uTime * 0.35))) * smoothstep(0.45, 0.9, vn(wp * 5.3 - vec2(uTime * 0.4, uTime * 0.2)));
        c += gl * vec3(120, 150, 165) * (1.0 - 0.5 * d); // sun glints dance on the surface
    } else {
        float v = a.b / 255.0;
        if (tile == 3) {
            c = mix(vec3(178, 170, 96), vec3(104, 172, 78), v);
            c.rg = mix(c.rg, vec2(190, 160), uAutumn * 0.35);
            c *= 1.0 + uAnim * 0.045 * sin(wp.x * 1.3 - uTime * 1.6 + wp.y * 0.7 + n * 2.0); // wind rolling over the grass
        }
        if (tile == 4) c.rg = mix(c.rg, vec2(170, 104), uAutumn * n * vec2(0.7, 0.4));
        if (tile == 11 && n > 0.78) c = vec3(52, 86, 92);
        if (tile == 13) { c = mix(c, vec3(110, 235, 205), 0.10 + 0.22 * smoothstep(0.55, 0.9, n) * (0.6 + 0.4 * sin(uTime * 1.5 + n * 12.56))); glow = 0.35; } // glowwood shines at night
        if (biome == 1) c = mix(c, vec3(214, 184, 92) * (0.92 + 0.16 * vn(wp * 2.0)), 0.82);            // savanna: dry golden grass
        else if (biome == 2) c = mix(c, vec3(30, 130, 54) * (0.85 + 0.3 * vn(wp * 1.6 + n)), 0.85);     // jungle: deep, wet green
        else if (biome == 3) c = mix(c, vec3(150, 200, 232) + 40.0 * step(0.9, vn(wp * 3.0)), 0.85);    // crystal: pale blue with glints
        else if (biome == 4) c = mix(c, mix(vec3(246, 160, 208), vec3(255, 236, 246), step(0.5, fract((wp.x + wp.y) * 1.5))), 0.85); // candy: pink stripes
        else if (biome == 5) c = mix(c, vec3(52, 26, 24) * (0.8 + 0.4 * vn(wp * 2.0)) + vec3(220, 80, 20) * step(0.86, vn(wp * 3.3 + 7.0)), 0.9);   // infernal: scorched, cracked with embers
        else if (biome == 6) c = mix(c, vec3(70, 38, 90) * (0.8 + 0.4 * vn(wp * 1.7 + n)) + vec3(120, 50, 150) * step(0.88, vn(wp * 2.6)), 0.88);    // corrupted: bruise purple
        else if (biome == 8) c = mix(c, mix(vec3(210, 170, 70), vec3(90, 60, 150), 0.5 + 0.5 * sin(uTime * 0.8 + wp.x * 1.3 + wp.y * 0.9)) * (0.85 + 0.3 * vn(wp * 2.0)), 0.85); // paradox: shifting gold and violet
        else if (biome == 9) c = mix(c, vec3(14, 22, 40) + vec3(40, 220, 230) * step(0.82, vn(wp * 2.4 + uTime * 0.2)), 0.9);                                // singularity swamp: black water, cyan ripples
        else if (biome == 10) c = mix(c, vec3(226, 232, 90) * (0.9 + 0.2 * vn(wp * 2.0)), 0.85);                                                          // lemon: bright yellow-green
        else if (biome == 11) c = mix(c, vec3(206, 168, 130) * (0.9 + 0.2 * vn(wp * 1.8)) + vec3(150, 80, 220) * step(0.9, vn(wp * 3.0)) * 0.5, 0.88); // arcane desert: sand with violet glints
        else if (biome == 12) c = mix(c, vec3(120, 124, 132) * (0.85 + 0.3 * vn(wp * 3.0 + uTime * 0.3)), 0.92);                                          // grey goo
        else if (biome == 13) c = mix(c, mix(vec3(190, 90, 60), vec3(230, 210, 170), step(0.55, vn(wp * 2.2))), 0.85);                                    // MUSH: mottled red and cream
        else if (biome == 14) c = mix(c, vec3(124, 38, 74) * (0.8 + 0.4 * vn(wp * 2.2 + uTime * 0.15)) + vec3(220, 90, 130) * step(0.84, vn(wp * 3.2 + uTime * 0.3)), 0.9);   // creep: dark flesh with wet veins
        else if (biome == 15) c = mix(c, vec3(70, 60, 170) * (0.85 + 0.3 * vn(wp * 1.9)) + vec3(150, 230, 255) * step(0.9, vn(wp * 3.5 + uTime * 0.4)), 0.85);                  // enchanted ground: indigo with drifting sparks
        else if (biome == 7) c = mix(c, vec3(222, 238, 248) * (0.94 + 0.08 * vn(wp * 2.2)) + vec3(40, 70, 110) * step(0.9, vn(wp * 3.0 + 3.0)) * 0.3, 0.9); // permafrost: ice white
        if (tile == 14) c *= 0.8 + 0.4 * vn(wp * 2.3 + n); // blight: mottled
        if (tile == 16) { // the great wall: courses of dressed stone with dark mortar
            vec2 q = wp * vec2(2.0, 3.0);
            float row = floor(q.y), off = mod(row, 2.0) * 0.5;
            vec2 bf = fract(vec2(q.x + off, q.y));
            float m = step(0.08, bf.x) * step(0.12, bf.y);
            c = mix(c * 0.5, c * (0.86 + 0.28 * tn(ivec2(int(floor(q.x + off)), int(row)))), m);
        }
        if (tile == 15) c = mix(c, vec3(222, 170, 120), step(0.78, vn(wp * 3.4 + n * 9.0))) * (0.9 + 0.2 * vn(wp * 1.7)); // mycelium: pale mats with orange fruiting spots
        float shade = 0.94 + n * 0.12 + clamp((A(t + ivec2(1, 1)).g - A(t - ivec2(1, 1)).g) * -0.012, -0.22, 0.22);
        if (tile == 4) shade *= 0.86 + n * 0.28;
        if (tile == 12) shade += 0.07 * sin((wp.x + wp.y * 0.6) * 0.9 + n);
        if (tile == 8) { shade = 0.85 + 0.3 * sin(uTime * 3.0 + n * 6.28 + wp.x * 2.0 + wp.y); glow = 1.0; }
        c *= shade;
        float snow = uWinter * (0.3 + 0.5 * (1.0 - float(t.y) / uSize.y));
        if (snow > 0.0 && (tile == 3 || tile == 4 || tile == 10 || tile == 5 || tile == 11 || tile == 9))
            c = mix(c, vec3(234, 239, 246), snow * (0.55 + 0.45 * n));
    }
    return vec4(c, glow);
}
void main() {
    vec2 wp = uCam + (vec2(gl_FragCoord.x, uScreen.y - gl_FragCoord.y) - uScreen * 0.5) / uZoom;
    ivec2 t = ivec2(floor(wp));
    if (t.x < 0 || t.y < 0 || t.x >= int(uSize.x) || t.y >= int(uSize.y)) { o = vec4(vec3(10, 26, 58) / 255.0 * uNight, 1.0); return; }
    vec4 g;
    if (uZoom >= 3.0) { // up close, blend neighbouring tiles so the land has soft edges instead of squares
        vec2 q = wp - 0.5 + (vec2(vn(wp * 3.1), vn(wp * 3.1 + 17.0)) - 0.5) * 0.55; // wobble the sampling so biome edges wander instead of following the grid
        ivec2 b = ivec2(floor(q));
        vec2 f = smoothstep(0.28, 0.72, fract(q));
        vec4 gs[4] = vec4[4](ground(b, wp), ground(b + ivec2(1, 0), wp), ground(b + ivec2(0, 1), wp), ground(b + ivec2(1, 1), wp));
        float ws[4] = float[4]((1.0 - f.x) * (1.0 - f.y), f.x * (1.0 - f.y), (1.0 - f.x) * f.y, f.x * f.y);
        vec4 gl = vec4(0.0), gw = vec4(0.0);
        float wl = 0.0, ww = 0.0;
        for (int i = 0; i < 4; ++i) {
            if (land(b + ivec2(i & 1, i >> 1))) gl += gs[i] * ws[i], wl += ws[i];
            else gw += gs[i] * ws[i], ww += ws[i];
        }
        if (wl > 0.0 && ww > 0.0) { // a coast: cut it along a smoothed elevation contour so the shore curves instead of stepping
            float hs = L(wp) * 2.0; // blurred so corners round off into a curved shoreline
            for (int i = 0; i < 8; ++i) hs += L(wp + 1.1 * vec2(cos(float(i) * 0.7854), sin(float(i) * 0.7854)));
            hs /= 10.0;
            g = mix(gw / max(ww, 1e-4), gl / max(wl, 1e-4), smoothstep(0.43, 0.57, hs));
        } else
            g = (gl + gw) / (wl + ww);
        g.rgb *= 0.975 + 0.05 * tn(ivec2(floor(wp * 4.0))); // fine grain
    } else
        g = ground(t, wp);
    vec3 c = g.rgb;
    float glow = g.a;
    vec4 a = A(t), bb = texelFetch(uB, t, 0) * 255.0;
    int bld = int(bb.b + 0.5);
    vec2 f = wp - vec2(t);
    if (bb.a > 0.5 && bld == 0 && a.r > 1.5) c = mix(c, vec3(172, 140, 98) * (0.95 + 0.1 * tn(ivec2(floor(wp * 4.0)))), 0.78);
    vec4 k = realm(t);
    if (k.a > 0.0) {
        if (uRealms > 0.0) { // a wash of the realm's colour, and a thin line along its border
            float edge = 0.0;
            if (realm(t + ivec2(1, 0)) != k) edge = max(edge, f.x);
            if (realm(t - ivec2(1, 0)) != k) edge = max(edge, 1.0 - f.x);
            if (realm(t + ivec2(0, 1)) != k) edge = max(edge, f.y);
            if (realm(t - ivec2(0, 1)) != k) edge = max(edge, 1.0 - f.y);
            float line = uZoom >= 3.0 ? step(0.7, edge) : step(0.01, edge);
            c = mix(c, k.rgb * 255.0, mix(0.14, 0.85, line));
        }
        if (bld == 3) {
            c = mix(vec3(150, 112, 70), vec3(232, 200, 84), a.b / 255.0);
            c *= 0.93 + 0.07 * step(0.5, fract(f.y * 4.0)); // furrows
        } else if (bld != 0) c = mix(c, vec3(158, 132, 100), 0.6); // trampled earth under a pixel-art building
    }
    if (bb.a > 200.0 && bld == 0 && a.r > 1.5) { // paved road: cobbles
        vec2 q = floor(f * vec2(4.0, 4.0) + vec2(0.5 * mod(floor(f.y * 4.0), 2.0), 0.0));
        c = mix(c, vec3(150, 146, 142) * (0.88 + 0.2 * tn(ivec2(q) + t)), 0.82);
    }
    if (bld == 4 || bld == 10) c = mix(c, vec3(110, 104, 98), 0.55);
    if (a.a > 127.5) {
        float fl = tn(ivec2(floor(wp * 3.0)) + ivec2(int(uTime * 12.0), 0));
        c = vec3(255.0, mix(90.0, 220.0, fl), mix(20.0, 70.0, fl));
        glow = 1.0;
    }
    if (a.r > 1.5 && a.a < 127.5 && uZoom > 0.0) { // relief: light from the north-west, cool shade in the lee, warm light on the slopes
        float dx = H(wp + vec2(0.7, 0.0)) - H(wp - vec2(0.7, 0.0)), dy = H(wp + vec2(0.0, 0.7)) - H(wp - vec2(0.0, 0.7));
        float lit = clamp(-(dx + dy) * 0.016, -0.42, 0.42);
        c *= 1.0 + lit;
        c += lit > 0.0 ? lit * vec3(26, 20, 6) : lit * vec3(-4, 0, 10);
        float alt = clamp((H(wp) - 120.0) / 110.0, 0.0, 1.0); // high ground is paler and cooler
        c = mix(c, c * vec3(0.94, 0.98, 1.08) + vec3(6, 8, 12), alt * 0.35);
    }
    if (uClouds > 0.0) { // drifting cloud shadows
        float cloud = vn(wp * 0.03 + vec2(uTime * 0.05, uTime * 0.02)) * 0.65 + vn(wp * 0.09 + vec2(uTime * 0.08, 0.0)) * 0.35;
        c *= 1.0 - 0.24 * smoothstep(0.52, 0.7, cloud) * (1.0 - glow);
    }
    if (uOverlay == 1) { // elevation: a banded ramp from sea blue to snow white
        float e = a.g / 255.0, band = fract(e * 14.0);
        vec3 ramp = e < 0.45 ? mix(vec3(10, 40, 110), vec3(70, 150, 200), e / 0.45) : e < 0.62 ? mix(vec3(90, 170, 90), vec3(210, 190, 110), (e - 0.45) / 0.17) : mix(vec3(160, 120, 80), vec3(245, 245, 250), (e - 0.62) / 0.38);
        c = mix(c, ramp * (0.85 + 0.15 * smoothstep(0.0, 0.1, band)), 0.82);
    } else if (uOverlay == 2) { // vegetation: how green each tile is
        float v = a.b / 255.0;
        c = mix(c * 0.55 + vec3(40), mix(vec3(150, 150, 110), vec3(40, 190, 70), v), a.r > 1.5 ? 0.75 : 0.0);
    }
    if (uOverlay == 3) { // temperature: frozen blue through green and yellow to scorching red (a.b carries it)
        float tt = a.b / 255.0;
        vec3 ramp = tt < 0.25 ? mix(vec3(70, 90, 220), vec3(80, 200, 235), tt / 0.25) : tt < 0.5 ? mix(vec3(80, 200, 235), vec3(110, 210, 90), (tt - 0.25) / 0.25) : tt < 0.75 ? mix(vec3(110, 210, 90), vec3(250, 220, 70), (tt - 0.5) / 0.25) : mix(vec3(250, 220, 70), vec3(230, 50, 30), (tt - 0.75) / 0.25);
        c = mix(c, ramp, a.r > 1.5 ? 0.62 : 0.35);
    }
    if (uOverlay == 4) { // borders: claimed land softly tinted, the edge of a claim bright, contested edges red (a.b carries it)
        float bb = a.b;
        if (bb > 200.0) c = mix(c, vec3(240, 50, 40), 0.7);
        else if (bb > 120.0) c = mix(c, vec3(255, 240, 150), 0.55);
        else if (bb > 40.0) c = mix(c, vec3(90, 160, 230), 0.22);
    }
    vec3 col = c / 255.0 * mix(uNight, vec3(1.0), glow);
    if (uZoom >= 3.0) { // bloom: lava, fire and glowwood light the ground around them
        vec3 lightSum = vec3(0.0);
        for (int i = 0; i < 8; ++i) {
            float ang = float(i) * 0.7854;
            vec4 n = A(ivec2(floor(wp + 1.3 * vec2(cos(ang), sin(ang)))));
            if (n.a > 127.5 || n.r > 7.5 && n.r < 8.5) lightSum += vec3(1.0, 0.5, 0.16);
            else if (n.r > 12.5 && n.r < 13.5) lightSum += vec3(0.25, 0.9, 0.8) * 0.6;
        }
        float dark = clamp((1.0 - uNight.r) / 0.44, 0.0, 1.0);
        col += lightSum * (1.0 - glow) * (0.025 + 0.07 * dark);
    }
    if (uGrade > 0.0) { // colour grade: a little more saturation and contrast, soft vignette
        float lum = dot(col, vec3(0.299, 0.587, 0.114));
        col = mix(vec3(lum), col, 1.14);
        col = col * col * (3.0 - 2.0 * col) * 0.35 + col * 0.65;
        vec2 uv = gl_FragCoord.xy / uScreen - 0.5;
        col *= 1.0 - 0.34 * pow(length(uv * vec2(1.0, 1.15)) * 1.25, 2.4);
    }
    o = vec4(col, 1.0);
}
)";
} // namespace dm
