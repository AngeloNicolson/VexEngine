Noise Generation for Procedural Content

OVERVIEW
Noise functions are the foundation of procedural generation, creating pseudo-random but coherent patterns for terrain, textures, clouds, and other natural phenomena. Understanding different noise types and their properties is crucial for realistic procedural planets.

TYPES OF NOISE

Perlin Noise:
- Developed by Ken Perlin for computer graphics
- Gradient-based noise with smooth interpolation
- Good for terrain heightmaps and natural textures
- Can create artifacts at tile boundaries

Simplex Noise:
- Improved version of Perlin noise
- Better computational complexity (O(n) vs O(n²))
- Fewer directional artifacts
- Better quality gradients

Worley Noise (Cellular):
- Based on distance to nearest feature points
- Creates cellular/organic patterns
- Excellent for creating rock formations, cell structures
- Good for biome boundaries and cracked surfaces

Fractional Brownian Motion (fBm):
- Combines multiple octaves of noise
- Each octave has double frequency, half amplitude
- Creates natural-looking detail at multiple scales
- Essential for realistic terrain generation

NOISE PROPERTIES

Frequency:
- Controls the "zoom level" of noise pattern
- Higher frequency = more detail, smaller features
- Lower frequency = broader, larger patterns

Amplitude:
- Controls the intensity/height of noise values
- Higher amplitude = more dramatic variations
- Usually decreased for each octave in fBm

Persistence:
- Controls how much each octave contributes
- Values between 0.0-1.0
- Higher persistence = more detail retention across octaves

Lacunarity:
- Controls frequency scaling between octaves
- Usually around 2.0 (each octave doubles frequency)
- Non-integer values create more complex patterns

PLANETARY TERRAIN APPLICATIONS

Continental Generation:
// Large-scale landmass shapes
float continentalNoise = simplexNoise(position * 0.001) * 1000.0;

Mountain Ranges:
// Ridged noise for mountain spines
float ridgedNoise = 1.0 - abs(simplexNoise(position * 0.01));
float mountains = pow(ridgedNoise, 2.0) * 500.0;

Local Terrain Detail:
// High-frequency detail
float detailNoise = 0.0;
float amplitude = 1.0;
float frequency = 0.1;
for(int i = 0; i < 6; i++) {
  detailNoise += simplexNoise(position * frequency) * amplitude;
  frequency *= 2.0;
  amplitude *= 0.5;
}

Erosion Simulation:
// Hydraulic erosion patterns
float erosionMask = worleyNoise(position * 0.05);
float erodedHeight = baseHeight * (0.7 + 0.3 * erosionMask);

BIOME GENERATION

Temperature Maps:
- Use gradients based on latitude
- Add noise for natural variation
- Combine multiple scales for realism

float temperature = 1.0 - abs(latitude) * 2.0; // Base gradient
temperature += simplexNoise(position * 0.02) * 0.3; // Variation
temperature += simplexNoise(position * 0.1) * 0.1;  // Detail

Moisture Maps:
- Distance from water bodies
- Prevailing wind patterns
- Noise for natural variation

float moisture = distanceToWater * -0.5 + 0.5;
moisture += simplexNoise(position * 0.03) * 0.4;
moisture = clamp(moisture, 0.0, 1.0);

Biome Blending:
- Use Voronoi diagrams for biome cells
- Smooth transitions between biomes
- Natural biome boundary variation

ATMOSPHERIC EFFECTS

Cloud Generation:
// Multi-layer cloud system
float cloudLayer1 = simplexNoise(position * 0.008 + time * 0.01) * 0.5 + 0.5;
float cloudLayer2 = simplexNoise(position * 0.015 + time * 0.02) * 0.3;
float clouds = cloudLayer1 * cloudLayer2;

Weather Patterns:
// Large-scale weather systems
float weatherCell = worleyNoise(position * 0.001 + time * 0.005);
float stormIntensity = smoothstep(0.3, 0.7, weatherCell);

Wind Patterns:
// Simplified atmospheric circulation
float windStrength = simplexNoise(position * 0.005 + time * 0.01);
vec2 windDirection = normalize(vec2(
  simplexNoise(position * 0.003),
  simplexNoise(position * 0.003 + 1000.0)
));

IMPLEMENTATION OPTIMIZATIONS

GPU Noise Generation:
- Compute shaders for parallel noise evaluation
- Texture-based noise for repeated calculations
- Precomputed gradient tables for performance

Memory Optimization:
- Tile-based generation for infinite worlds
- Level-of-detail for distant terrain
- Streaming of noise-generated content

Deterministic Generation:
- Seed-based noise for consistent results
- Coordinate-based seeding for infinite worlds
- Save only seeds, regenerate content on demand

NOISE DOMAIN WARPING

Basic Domain Warping:
vec2 warpedPos = position + vec2(
  simplexNoise(position * 0.1) * 10.0,
  simplexNoise(position * 0.1 + 1000.0) * 10.0
);
float warpedNoise = simplexNoise(warpedPos);

Multi-Layer Warping:
// Create more complex, natural-looking patterns
vec2 warp1 = vec2(
  simplexNoise(position * 0.05),
  simplexNoise(position * 0.05 + 1000.0)
) * 20.0;

vec2 warp2 = vec2(
  simplexNoise(position * 0.02 + warp1),
  simplexNoise(position * 0.02 + warp1 + 2000.0)
) * 40.0;

float finalNoise = simplexNoise(position + warp1 + warp2);

QUALITY CONSIDERATIONS

Seeding Strategy:
- Use position-based seeding for consistency
- Combine multiple seed sources for variation
- Ensure thread-safe noise generation

Interpolation Quality:
- Use smooth interpolation functions (smoothstep)
- Avoid linear interpolation for visible results
- Consider hermite interpolation for better quality

Frequency Selection:
- Avoid integer frequencies to prevent patterns
- Use prime numbers or irrational ratios
- Test frequency combinations for artifacts

DEBUGGING TECHNIQUES

Visualization:
- Render individual noise octaves separately
- Color-code different noise contributions
- Animate noise parameters to see effects

Parameter Tuning:
- Provide real-time parameter adjustment
- Save/load parameter presets
- Document parameter ranges and effects

Performance Profiling:
- Measure noise generation cost per pixel
- Profile different noise implementations
- Balance quality vs. performance

COMMON APPLICATIONS

Planetary Surfaces:
1. Continental layout (very low frequency)
2. Mountain ranges (low-medium frequency)
3. Local terrain (medium frequency)
4. Surface detail (high frequency)

Vegetation Placement:
- Density maps using noise
- Species distribution patterns
- Natural clustering and variation

Resource Distribution:
- Ore deposits using Worley noise
- Resource quality gradients
- Realistic scarcity patterns

Environmental Effects:
- Weather system generation
- Seasonal variation patterns
- Dynamic ecosystem changes

INTEGRATION WITH ENGINE

ECS Components:
struct NoiseComponent {
  float frequency;
  float amplitude;
  int octaves;
  float persistence;
  float lacunarity;
  uint32_t seed;
};

Streaming Integration:
- Generate noise on-demand as chunks load
- Cache computed noise for performance
- Use threading for background generation

LOD Integration:
- Lower octave counts for distant terrain
- Adaptive quality based on camera distance
- Smooth transitions between detail levels