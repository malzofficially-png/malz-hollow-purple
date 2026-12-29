#pragma once
// Input tracks are sampled once per frame in the 540 x 960 reference plane.
// Track indices are absolute, before the 18-frame catch extension.
static array<V, 302> first{}, second{}, united{};

static bool readTracks(const char *name) {
    ifstream file(name);
    for (auto [track, start, end] : {
            tuple{&first, 99, 165}, tuple{&second, 136, 165}, tuple{&united, 164, 261}}) {
        for (int f = start; f <= end; ++f) {
            auto &p = (*track)[f];
            if (!(file >> p.x >> p.y) || !(p.x >= 0 && p.x <= 540 && p.y >= 0 && p.y <= 960))
                return false;
        }
    }
    return true;
}

float timemap(int n) {
    if (n < 222) return n;
    if (n < 258) return 222 + (n - 222) * .5f;
    return n - 18;
}

struct Point { float f, x, y, r; };

// Radius curve. The last five steps accelerate the return toward the lens.
Point orb(float frame) {
    static constexpr pair<int,float> sizes[] = {
        {164,15},{165,30},{166,46},{167,57},{168,62},{172,59},{175,64},{181,70},
        {189,74},{192,71},{194,66},{197,71},{203,81},{208,87},{212,81},{215,65},
        {216,62},{217,85},{218,74},{219,66},{220,60},{221,55},{222,50},{223,46},
        {224,42},{225,37},{226,31},{227,36},{228,38},{229,37},{230,36},{231,36},
        {232,35.5f},{233,35},{234,35},{235,35},{236,34},{237,31},{238,27},
        {239,34},{240,42},{241,44},{242,45},{243,47},{244,49},{246,53},{248,60},
        {250,69},{252,80},{254,96},{256,125},{257,151},{258,197},{259,270},
        {260,389},{261,630}
    };
    float f = clamp(frame, 164.f, 261.f);
    int i = 0;
    while (sizes[i+1].first < f) ++i;
    auto [a, ra] = sizes[i];
    auto [b, rb] = sizes[i+1];
    int k = int(f);
    V p = mix(united[k], united[min(k+1,261)], f-k);
    return {f, p.x, p.y, lerp(ra, rb, (f-a)/(b-a))};
}
