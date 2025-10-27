#include <glm/glm.hpp>
#include <vector>
#include <array>
#include <cmath>

// Simple Perlin noise implementation
class PerlinNoise {
private:
    std::array<int, 512> permutation;
    
    static constexpr std::array<int, 256> p = {
        151,160,137,91,90,15,131,13,201,95,96,53,194,233,7,225,140,36,103,30,69,142,
        8,99,37,240,21,10,23,190,6,148,247,120,234,75,0,26,197,62,94,252,219,203,117,
        35,11,32,57,177,33,88,237,149,56,87,174,20,125,136,171,168,68,175,74,165,71,
        134,139,48,27,166,77,146,158,231,83,111,229,122,60,211,133,230,220,105,92,41,
        55,46,245,40,244,102,143,54,65,25,63,161,1,216,80,73,209,76,132,187,208,89,
        18,169,200,196,135,130,116,188,159,86,164,100,109,198,173,186,3,64,52,217,226,
        250,124,123,5,202,38,147,118,126,255,82,85,212,207,206,59,227,47,16,58,17,182,
        189,28,42,223,183,170,213,119,248,152,2,44,154,163,70,221,153,101,155,167,43,
        172,9,129,22,39,253,19,98,108,110,79,113,224,232,178,185,112,104,218,246,97,
        228,251,34,242,193,238,210,144,12,191,179,162,241,81,51,145,235,249,14,239,
        107,49,192,214,31,181,199,106,157,184,84,204,176,115,121,50,45,127,4,150,254,
        138,236,205,93,222,114,67,29,24,72,243,141,128,195,78,66,215,61,156,180
    };

    double fade(double t) const {
        return t * t * t * (t * (t * 6 - 15) + 10);
    }

    double lerp(double t, double a, double b) const {
        return a + t * (b - a);
    }

    double grad(int hash, double x, double y, double z) const {
        int h = hash & 15;
        double u = h < 8 ? x : y;
        double v = h < 4 ? y : h == 12 || h == 14 ? x : z;
        return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
    }

public:
    PerlinNoise(uint32_t seed = 0) {
        // Initialize permutation table with seed
        for (int i = 0; i < 256; i++) {
            permutation[i] = p[i];
            permutation[256 + i] = p[i];
        }
        
        // Shuffle based on seed
        std::srand(seed);
        for (int i = 0; i < 256; i++) {
            int j = std::rand() % 256;
            std::swap(permutation[i], permutation[j]);
            permutation[256 + i] = permutation[i];
        }
    }

    double noise(double x, double y, double z) const {
        int X = (int)std::floor(x) & 255;
        int Y = (int)std::floor(y) & 255;
        int Z = (int)std::floor(z) & 255;

        x -= std::floor(x);
        y -= std::floor(y);
        z -= std::floor(z);

        double u = fade(x);
        double v = fade(y);
        double w = fade(z);

        int A = permutation[X] + Y;
        int AA = permutation[A] + Z;
        int AB = permutation[A + 1] + Z;
        int B = permutation[X + 1] + Y;
        int BA = permutation[B] + Z;
        int BB = permutation[B + 1] + Z;

        return lerp(w, lerp(v, lerp(u, grad(permutation[AA], x, y, z),
                                       grad(permutation[BA], x - 1, y, z)),
                               lerp(u, grad(permutation[AB], x, y - 1, z),
                                       grad(permutation[BB], x - 1, y - 1, z))),
                       lerp(v, lerp(u, grad(permutation[AA + 1], x, y, z - 1),
                                       grad(permutation[BA + 1], x - 1, y, z - 1)),
                               lerp(u, grad(permutation[AB + 1], x, y - 1, z - 1),
                                       grad(permutation[BB + 1], x - 1, y - 1, z - 1))));
    }

    // 2D noise convenience function
    double noise(double x, double y) const {
        return noise(x, y, 0.0);
    }
};

// Fractional Brownian Motion implementation
class FBMNoise {
private:
    PerlinNoise perlin;
    int octaves;
    double persistence;
    double lacunarity;

public:
    FBMNoise(uint32_t seed = 0, int octaves = 6, double persistence = 0.5, double lacunarity = 2.0)
        : perlin(seed), octaves(octaves), persistence(persistence), lacunarity(lacunarity) {}

    double noise(double x, double y, double z = 0.0) const {
        double value = 0.0;
        double amplitude = 1.0;
        double frequency = 1.0;
        double maxValue = 0.0;

        for (int i = 0; i < octaves; i++) {
            value += perlin.noise(x * frequency, y * frequency, z * frequency) * amplitude;
            maxValue += amplitude;
            amplitude *= persistence;
            frequency *= lacunarity;
        }

        return value / maxValue; // Normalize to [-1, 1]
    }

    // Ridged noise for mountain ridges
    double ridgedNoise(double x, double y, double z = 0.0) const {
        double value = 0.0;
        double amplitude = 1.0;
        double frequency = 1.0;
        double maxValue = 0.0;

        for (int i = 0; i < octaves; i++) {
            double n = perlin.noise(x * frequency, y * frequency, z * frequency);
            n = 1.0 - std::abs(n); // Create ridges
            n = n * n; // Sharpen ridges
            value += n * amplitude;
            maxValue += amplitude;
            amplitude *= persistence;
            frequency *= lacunarity;
        }

        return value / maxValue;
    }

    // Billowy noise for clouds
    double billowyNoise(double x, double y, double z = 0.0) const {
        double value = 0.0;
        double amplitude = 1.0;
        double frequency = 1.0;
        double maxValue = 0.0;

        for (int i = 0; i < octaves; i++) {
            double n = perlin.noise(x * frequency, y * frequency, z * frequency);
            n = std::abs(n); // Take absolute value for billowy effect
            value += n * amplitude;
            maxValue += amplitude;
            amplitude *= persistence;
            frequency *= lacunarity;
        }

        return value / maxValue;
    }
};

// Simple Worley (Cellular) noise implementation
class WorleyNoise {
private:
    uint32_t seed;

    // Hash function for generating pseudo-random points
    glm::vec2 hash2(glm::vec2 p) const {
        p = glm::vec2(glm::dot(p, glm::vec2(127.1f, 311.7f)),
                      glm::dot(p, glm::vec2(269.5f, 183.3f)));
        return glm::fract(glm::sin(p) * 43758.5453f);
    }

public:
    WorleyNoise(uint32_t seed = 0) : seed(seed) {}

    double noise(double x, double y) const {
        glm::vec2 pos = glm::vec2(x, y);
        glm::vec2 cell = glm::floor(pos);
        glm::vec2 localPos = glm::fract(pos);

        double minDistance = 1.0;

        // Check 3x3 neighboring cells
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                glm::vec2 neighborCell = cell + glm::vec2(dx, dy);
                glm::vec2 point = hash2(neighborCell + seed);
                glm::vec2 diff = (glm::vec2(dx, dy) + point) - localPos;
                double distance = glm::length(diff);
                minDistance = std::min(minDistance, distance);
            }
        }

        return minDistance;
    }
};

// Domain warping for more natural patterns
class DomainWarpedNoise {
private:
    FBMNoise fbm1, fbm2, fbm3;

public:
    DomainWarpedNoise(uint32_t seed = 0) 
        : fbm1(seed, 4, 0.5, 2.0)
        , fbm2(seed + 1000, 4, 0.5, 2.0)
        , fbm3(seed + 2000, 6, 0.5, 2.0) {}

    double noise(double x, double y) const {
        // First level of warping
        double warp1X = fbm1.noise(x * 0.1, y * 0.1) * 20.0;
        double warp1Y = fbm2.noise(x * 0.1, y * 0.1) * 20.0;

        // Second level of warping
        double warp2X = fbm1.noise((x + warp1X) * 0.05, (y + warp1Y) * 0.05) * 40.0;
        double warp2Y = fbm2.noise((x + warp1X) * 0.05, (y + warp1Y) * 0.05) * 40.0;

        // Final noise evaluation
        return fbm3.noise(x + warp1X + warp2X, y + warp1Y + warp2Y);
    }
};

// Planetary terrain generator
class PlanetaryTerrain {
private:
    FBMNoise continentalNoise;
    FBMNoise mountainNoise;
    FBMNoise detailNoise;
    WorleyNoise erosionNoise;
    DomainWarpedNoise warpedNoise;

public:
    PlanetaryTerrain(uint32_t seed) 
        : continentalNoise(seed, 3, 0.6, 2.0)
        , mountainNoise(seed + 100, 5, 0.5, 2.1)
        , detailNoise(seed + 200, 7, 0.4, 2.2)
        , erosionNoise(seed + 300)
        , warpedNoise(seed + 400) {}

    double getHeight(double x, double y) const {
        // Large scale continental shapes
        double continental = continentalNoise.noise(x * 0.001, y * 0.001) * 1000.0;
        
        // Mountain ridges
        double mountains = mountainNoise.ridgedNoise(x * 0.01, y * 0.01) * 500.0;
        
        // Local terrain detail
        double detail = detailNoise.noise(x * 0.1, y * 0.1) * 50.0;
        
        // Erosion patterns
        double erosion = erosionNoise.noise(x * 0.05, y * 0.05);
        erosion = smoothstep(0.3, 0.7, erosion); // Create erosion mask
        
        // Domain warped features for natural variation
        double warped = warpedNoise.noise(x * 0.02, y * 0.02) * 100.0;
        
        // Combine all height contributions
        double baseHeight = continental + mountains * erosion + detail + warped;
        
        // Ensure minimum height (sea level)
        return std::max(0.0, baseHeight);
    }

    // Get biome parameters
    struct BiomeData {
        double temperature;
        double moisture;
        double elevation;
    };

    BiomeData getBiomeData(double x, double y) const {
        BiomeData data;
        
        // Temperature based on latitude and noise
        double latitude = std::abs(y * 0.001); // Assume y represents latitude
        data.temperature = 1.0 - latitude * 1.5; // Cooler at poles
        data.temperature += continentalNoise.noise(x * 0.02, y * 0.02) * 0.3;
        data.temperature = std::clamp(data.temperature, -1.0, 1.0);
        
        // Moisture patterns
        data.moisture = mountainNoise.noise(x * 0.03, y * 0.03) * 0.5 + 0.5;
        data.moisture += detailNoise.noise(x * 0.1, y * 0.1) * 0.2;
        data.moisture = std::clamp(data.moisture, 0.0, 1.0);
        
        // Elevation affects temperature
        data.elevation = getHeight(x, y);
        data.temperature -= data.elevation * 0.0001; // Colder at altitude
        
        return data;
    }
};

// Usage example
int main() {
    uint32_t planetSeed = 12345;
    PlanetaryTerrain terrain(planetSeed);
    
    // Generate a heightmap
    const int size = 512;
    std::vector<std::vector<double>> heightmap(size, std::vector<double>(size));
    
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            // Convert pixel coordinates to world coordinates
            double worldX = (x - size / 2) * 10.0;
            double worldY = (y - size / 2) * 10.0;
            
            heightmap[y][x] = terrain.getHeight(worldX, worldY);
            
            // Get biome data for this location
            auto biome = terrain.getBiomeData(worldX, worldY);
            
            // Use biome data for texture selection, vegetation placement, etc.
        }
    }
    
    return 0;
}

/*
INTEGRATION NOTES:

For WildCore_Engine integration:
1. Use compute shaders for parallel noise generation
2. Generate terrain chunks on-demand using streaming system
3. Cache generated noise in textures for reuse
4. Use LOD system to reduce noise octaves for distant terrain
5. Integrate with ECS for chunk management
6. Use job system for background terrain generation

GPU Shader Implementation:
- Port noise functions to GLSL/HLSL
- Use texture lookups for permutation tables
- Optimize for GPU SIMD operations
- Consider using 3D textures for volume noise

Memory Optimization:
- Stream terrain data based on player position
- Use compression for stored heightmaps
- Implement hierarchical detail levels
- Cache frequently accessed noise results

Performance Considerations:
- Profile noise generation cost
- Balance quality vs. performance
- Use faster noise for real-time generation
- Consider pre-computed noise for static elements
*/