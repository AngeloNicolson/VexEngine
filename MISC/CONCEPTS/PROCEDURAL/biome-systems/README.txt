Biome Systems for Procedural Planets

OVERVIEW
Biome systems determine the distribution of different environment types across a planet based on climate factors like temperature, moisture, elevation, and other environmental variables. This creates realistic ecological zones and drives vegetation, terrain texture, and weather patterns.

BIOME CLASSIFICATION

Whittaker Biome Model:
Based on temperature and precipitation patterns:

Temperature vs Precipitation Matrix:
                  Cold    Temperate    Hot
Dry (0-200mm)     Tundra   Desert      Desert
Moderate (200-    Taiga    Grassland   Savanna  
1000mm)
Wet (1000mm+)     Taiga    Forest      Rainforest

Extended Biome Types:
- Arctic Tundra: Permafrost, minimal vegetation
- Boreal Forest (Taiga): Coniferous trees, cold climate
- Temperate Forest: Deciduous trees, moderate climate  
- Temperate Grassland: Prairie, steppe environments
- Desert: Arid, sparse vegetation, extreme temperatures
- Tropical Rainforest: Dense vegetation, high biodiversity
- Tropical Savanna: Grassland with scattered trees
- Mediterranean: Mild wet winters, dry summers
- Montane: High-altitude environments
- Wetland: Marshes, swamps, bogs

CLIMATE GENERATION

Temperature Distribution:
float calculateTemperature(vec3 worldPos, float planetRadius) {
  // Latitude-based temperature gradient
  float latitude = asin(worldPos.y / planetRadius); // -PI/2 to PI/2
  float baseTemp = cos(latitude) * 30.0 - 10.0; // -10°C to 20°C base range
  
  // Elevation effect (temperature drops with altitude)  
  float elevation = length(worldPos) - planetRadius;
  float elevationEffect = -elevation * 0.0065; // 6.5°C per 1000m
  
  // Seasonal variation
  float seasonalVar = sin(dayOfYear * 2.0 * PI / 365.0) * 10.0 * cos(latitude);
  
  // Local climate variation (noise)
  float climateNoise = fbmNoise(worldPos * 0.001, 3) * 5.0;
  
  return baseTemp + elevationEffect + seasonalVar + climateNoise;
}

Precipitation Patterns:
float calculatePrecipitation(vec3 worldPos, vec3 windPattern) {
  // Distance from water bodies (oceans, lakes)
  float waterDistance = getDistanceToWater(worldPos);
  float baseRainfall = exp(-waterDistance * 0.0001) * 2000.0; // mm/year
  
  // Orographic effect (mountains create rain shadows)
  float elevation = getElevation(worldPos);
  float orographicEffect = 0.0;
  
  // Calculate if position is on windward or leeward side
  vec3 toMountain = getNearestMountainDirection(worldPos);
  float windAlignment = dot(windPattern, toMountain);
  
  if(windAlignment > 0.0) {
    // Windward side - increased precipitation
    orographicEffect = elevation * 0.5;
  } else {
    // Leeward side - rain shadow effect
    orographicEffect = -elevation * 0.3;
  }
  
  // Large-scale weather patterns
  float weatherNoise = fbmNoise(worldPos * 0.005 + vec3(time * 0.1, 0, 0), 4);
  float weatherEffect = weatherNoise * 500.0;
  
  return max(0.0, baseRainfall + orographicEffect + weatherEffect);
}

BIOME MAPPING

Biome Classification Function:
enum BiomeType {
  ARCTIC_TUNDRA,
  BOREAL_FOREST,  
  TEMPERATE_FOREST,
  TEMPERATE_GRASSLAND,
  HOT_DESERT,
  COLD_DESERT,
  TROPICAL_RAINFOREST,
  TROPICAL_SAVANNA,
  MEDITERRANEAN,
  MONTANE,
  WETLAND,
  OCEAN
};

BiomeType classifyBiome(float temperature, float precipitation, float elevation) {
  // Ocean check
  if(elevation < 0.0) return OCEAN;
  
  // High altitude is always montane
  if(elevation > 2000.0) return MONTANE;
  
  // Wetland areas (near water + high precipitation)
  if(precipitation > 1500.0 && elevation < 50.0) return WETLAND;
  
  // Temperature-precipitation classification
  if(temperature < -5.0) {
    return ARCTIC_TUNDRA;
  } else if(temperature < 5.0) {
    if(precipitation < 300.0) return COLD_DESERT;
    else return BOREAL_FOREST;
  } else if(temperature < 20.0) {
    if(precipitation < 200.0) return COLD_DESERT;
    else if(precipitation < 800.0) return TEMPERATE_GRASSLAND;
    else return TEMPERATE_FOREST;
  } else { // Hot climate
    if(precipitation < 250.0) return HOT_DESERT;
    else if(precipitation < 1000.0) return TROPICAL_SAVANNA;
    else return TROPICAL_RAINFOREST;
  }
}

BIOME BLENDING

Smooth Transitions:
struct BiomeInfluence {
  BiomeType type;
  float weight;
};

std::vector<BiomeInfluence> calculateBiomeInfluences(vec3 worldPos) {
  const float blendRadius = 5000.0; // 5km blend zone
  std::vector<BiomeInfluence> influences;
  
  // Sample biome at center position
  BiomeType centerBiome = getBiomeAt(worldPos);
  
  // Sample surrounding positions
  const int sampleCount = 8;
  for(int i = 0; i < sampleCount; i++) {
    float angle = float(i) * 2.0 * PI / float(sampleCount);
    vec3 offset = vec3(cos(angle), 0, sin(angle)) * blendRadius;
    BiomeType neighborBiome = getBiomeAt(worldPos + offset);
    
    if(neighborBiome != centerBiome) {
      float weight = 1.0 / float(sampleCount);
      influences.push_back({neighborBiome, weight});
    }
  }
  
  // Add center biome with remaining weight
  float remainingWeight = 1.0;
  for(const auto& influence : influences) {
    remainingWeight -= influence.weight;
  }
  influences.push_back({centerBiome, remainingWeight});
  
  return influences;
}

VEGETATION DISTRIBUTION

Tree Density:
float calculateTreeDensity(BiomeType biome, vec3 worldPos) {
  float baseDensity = 0.0;
  
  switch(biome) {
    case TROPICAL_RAINFOREST: baseDensity = 0.95; break;
    case TEMPERATE_FOREST:    baseDensity = 0.8;  break;
    case BOREAL_FOREST:       baseDensity = 0.7;  break;
    case TROPICAL_SAVANNA:    baseDensity = 0.2;  break;
    case MEDITERRANEAN:       baseDensity = 0.4;  break;
    default:                  baseDensity = 0.0;  break;
  }
  
  // Local variation using noise
  float variation = fbmNoise(worldPos * 0.01, 3) * 0.3;
  
  // Slope effect (fewer trees on steep slopes)
  float slope = calculateSlope(worldPos);
  float slopeEffect = smoothstep(30.0, 60.0, slope); // degrees
  
  return clamp(baseDensity + variation - slopeEffect, 0.0, 1.0);
}

Species Selection:
struct VegetationSpec {
  string species;
  float minTemperature;
  float maxTemperature;
  float minPrecipitation;
  float maxPrecipitation;
  float preferredElevation;
  float size;
  vec3 color;
};

VegetationSpec getTreeSpecies(BiomeType biome, float temperature, float precipitation) {
  static std::vector<VegetationSpec> specs = {
    // Coniferous trees
    {"Spruce", -20, 10, 300, 2000, 1000, 25.0, vec3(0.2, 0.4, 0.2)},
    {"Pine",   -15, 15, 200, 1500, 800,  30.0, vec3(0.3, 0.5, 0.3)},
    {"Fir",    -10, 5,  400, 2500, 1200, 40.0, vec3(0.1, 0.3, 0.1)},
    
    // Deciduous trees  
    {"Oak",    0,   25, 600, 1200, 200,  25.0, vec3(0.4, 0.6, 0.2)},
    {"Maple",  -5,  20, 800, 1500, 300,  30.0, vec3(0.5, 0.7, 0.3)},
    {"Birch",  -10, 15, 400, 1000, 500,  20.0, vec3(0.6, 0.8, 0.4)},
    
    // Tropical trees
    {"Mahogany", 20, 35, 1500, 3000, 100, 50.0, vec3(0.2, 0.5, 0.2)},
    {"Cecropia", 22, 32, 2000, 4000, 50,  15.0, vec3(0.4, 0.7, 0.3)},
    
    // Desert plants
    {"Cactus",   15, 45, 50,  300,  200,  5.0,  vec3(0.3, 0.6, 0.3)},
    {"Joshua",   10, 40, 100, 400,  300,  8.0,  vec3(0.4, 0.6, 0.2)}
  };
  
  for(const auto& spec : specs) {
    if(temperature >= spec.minTemperature && temperature <= spec.maxTemperature &&
       precipitation >= spec.minPrecipitation && precipitation <= spec.maxPrecipitation) {
      return spec;
    }
  }
  
  // Default fallback
  return {"Generic", -50, 50, 0, 5000, 0, 10.0, vec3(0.3, 0.5, 0.3)};
}

PROCEDURAL PLACEMENT

Poisson Disk Sampling:
std::vector<vec3> generateVegetationPositions(vec3 center, float radius, float minDistance) {
  std::vector<vec3> points;
  std::vector<vec3> activeList;
  
  // Grid for fast neighbor lookup
  float gridSize = minDistance / sqrt(2.0);
  int gridWidth = int(2.0 * radius / gridSize) + 1;
  std::vector<std::vector<int>> grid(gridWidth * gridWidth, std::vector<int>());
  
  // Add initial point
  vec3 firstPoint = center + vec3(
    (random() - 0.5) * 2.0 * radius,
    0,
    (random() - 0.5) * 2.0 * radius
  );
  
  points.push_back(firstPoint);
  activeList.push_back(firstPoint);
  
  int gridX = int((firstPoint.x - center.x + radius) / gridSize);
  int gridZ = int((firstPoint.z - center.z + radius) / gridSize);
  grid[gridZ * gridWidth + gridX].push_back(0);
  
  while(!activeList.empty()) {
    int activeIndex = rand() % activeList.size();
    vec3 activePoint = activeList[activeIndex];
    bool found = false;
    
    // Try to place new points around active point
    for(int i = 0; i < 30; i++) {
      float angle = random() * 2.0 * PI;
      float distance = minDistance + random() * minDistance;
      
      vec3 newPoint = activePoint + vec3(
        cos(angle) * distance,
        0,
        sin(angle) * distance
      );
      
      // Check if point is in valid region and has valid spacing
      if(length(newPoint - center) <= radius && isValidPlacement(newPoint, points, grid, gridSize, gridWidth, center, radius, minDistance)) {
        points.push_back(newPoint);
        activeList.push_back(newPoint);
        
        int newGridX = int((newPoint.x - center.x + radius) / gridSize);
        int newGridZ = int((newPoint.z - center.z + radius) / gridSize);
        grid[newGridZ * gridWidth + newGridX].push_back(points.size() - 1);
        
        found = true;
        break;
      }
    }
    
    if(!found) {
      activeList.erase(activeList.begin() + activeIndex);
    }
  }
  
  return points;
}

TEXTURE ASSIGNMENT

Terrain Texturing:
struct TextureSet {
  uint32_t diffuseTexture;
  uint32_t normalTexture;
  uint32_t roughnessTexture;
  float tileScale;
};

TextureSet getBiomeTextures(BiomeType biome) {
  static std::unordered_map<BiomeType, TextureSet> textureMap = {
    {TROPICAL_RAINFOREST, {TEX_JUNGLE_FLOOR, TEX_JUNGLE_NORMAL, TEX_JUNGLE_ROUGH, 10.0}},
    {TEMPERATE_FOREST,    {TEX_FOREST_FLOOR, TEX_FOREST_NORMAL, TEX_FOREST_ROUGH, 15.0}},
    {TEMPERATE_GRASSLAND, {TEX_GRASS, TEX_GRASS_NORMAL, TEX_GRASS_ROUGH, 5.0}},
    {HOT_DESERT,          {TEX_SAND, TEX_SAND_NORMAL, TEX_SAND_ROUGH, 20.0}},
    {ARCTIC_TUNDRA,       {TEX_SNOW, TEX_SNOW_NORMAL, TEX_SNOW_ROUGH, 8.0}},
    {MONTANE,             {TEX_ROCK, TEX_ROCK_NORMAL, TEX_ROCK_ROUGH, 25.0}}
  };
  
  return textureMap[biome];
}

Texture Blending:
vec3 sampleBlendedTexture(vec3 worldPos, std::vector<BiomeInfluence> influences) {
  vec3 finalColor = vec3(0.0);
  
  for(const auto& influence : influences) {
    TextureSet texSet = getBiomeTextures(influence.type);
    vec2 uv = worldPos.xz / texSet.tileScale;
    
    vec3 biomeColor = sampleTexture(texSet.diffuseTexture, uv);
    finalColor += biomeColor * influence.weight;
  }
  
  return finalColor;
}

WILDLIFE AND ECOSYSTEM SIMULATION

Animal Distribution:
struct AnimalSpec {
  string species;
  BiomeType preferredBiome;
  float populationDensity;
  float territorySize;
  bool migratory;
};

std::vector<AnimalSpec> getAnimalSpecies(BiomeType biome) {
  switch(biome) {
    case TROPICAL_RAINFOREST:
      return {
        {"Jaguar", biome, 0.01, 100.0, false},
        {"Toucan", biome, 0.1, 10.0, false},
        {"Monkey", biome, 0.05, 25.0, false}
      };
      
    case TEMPERATE_FOREST:
      return {
        {"Bear", biome, 0.005, 200.0, false},
        {"Deer", biome, 0.02, 50.0, true},
        {"Wolf", biome, 0.008, 150.0, false}
      };
      
    case ARCTIC_TUNDRA:
      return {
        {"Polar Bear", biome, 0.001, 500.0, true},
        {"Caribou", biome, 0.03, 30.0, true},
        {"Arctic Fox", biome, 0.01, 80.0, false}
      };
      
    default:
      return {};
  }
}

SEASONAL CHANGES

Seasonal Biome Variations:
BiomeState calculateSeasonalState(BiomeType biome, float dayOfYear, float latitude) {
  BiomeState state;
  
  // Calculate season based on day of year and hemisphere
  float seasonPhase = (dayOfYear / 365.0) * 2.0 * PI;
  if(latitude < 0.0) seasonPhase += PI; // Southern hemisphere
  
  float seasonIntensity = abs(latitude) / (PI/2.0); // Stronger seasons away from equator
  
  switch(biome) {
    case TEMPERATE_FOREST:
      state.foliageColor = mix(
        vec3(0.2, 0.6, 0.2), // Summer green
        vec3(0.8, 0.4, 0.1), // Autumn orange  
        0.5 + 0.5 * sin(seasonPhase) * seasonIntensity
      );
      state.leafDensity = 0.7 + 0.3 * sin(seasonPhase) * seasonIntensity;
      break;
      
    case BOREAL_FOREST:
      state.snowCover = max(0.0, 0.5 - 0.5 * sin(seasonPhase) * seasonIntensity);
      break;
      
    case TEMPERATE_GRASSLAND:
      state.grassHeight = 0.3 + 0.4 * sin(seasonPhase + PI/2) * seasonIntensity;
      state.grassColor = mix(
        vec3(0.4, 0.6, 0.2), // Green
        vec3(0.6, 0.5, 0.3), // Brown
        0.5 - 0.5 * sin(seasonPhase) * seasonIntensity
      );
      break;
  }
  
  return state;
}

INTEGRATION WITH ENGINE

ECS Components:
struct BiomeComponent {
  BiomeType primaryBiome;
  std::vector<BiomeInfluence> influences;
  float temperature;
  float precipitation;
  float biodiversity;
};

struct VegetationComponent {
  std::vector<vec3> treePositions;
  std::vector<VegetationSpec> treeSpecies;
  float density;
  uint32_t seed;
};

struct ClimateComponent {
  float temperature;
  float precipitation;
  vec2 windDirection;
  float windSpeed;
  float humidity;
};

Biome System:
class BiomeSystem : public System {
public:
  void update(ComponentManager& components) override {
    auto chunks = components.getArray<TerrainChunkComponent>();
    
    for(auto& chunk : *chunks) {
      if(chunk.needsBiomeUpdate) {
        updateChunkBiome(chunk);
        generateVegetation(chunk);
        chunk.needsBiomeUpdate = false;
      }
    }
  }
  
private:
  void updateChunkBiome(TerrainChunkComponent& chunk) {
    // Calculate climate for chunk center
    ClimateComponent climate = calculateClimate(chunk.centerPosition);
    
    // Classify biome
    BiomeType biome = classifyBiome(climate.temperature, climate.precipitation, chunk.elevation);
    
    // Store biome data
    chunk.biome = {biome, {}, climate.temperature, climate.precipitation, 0.5f};
  }
};

DEBUGGING AND VISUALIZATION

Biome Visualization:
vec3 getBiomeDebugColor(BiomeType biome) {
  switch(biome) {
    case ARCTIC_TUNDRA:       return vec3(0.8, 0.9, 1.0);  // Light blue
    case BOREAL_FOREST:       return vec3(0.1, 0.3, 0.1);  // Dark green
    case TEMPERATE_FOREST:    return vec3(0.2, 0.6, 0.2);  // Green
    case TEMPERATE_GRASSLAND: return vec3(0.4, 0.8, 0.3);  // Light green
    case HOT_DESERT:          return vec3(0.9, 0.8, 0.4);  // Yellow
    case COLD_DESERT:         return vec3(0.7, 0.6, 0.5);  // Gray
    case TROPICAL_RAINFOREST: return vec3(0.0, 0.4, 0.0);  // Very dark green
    case TROPICAL_SAVANNA:    return vec3(0.6, 0.7, 0.2);  // Yellow-green
    case MEDITERRANEAN:       return vec3(0.5, 0.6, 0.3);  // Olive
    case MONTANE:             return vec3(0.6, 0.5, 0.4);  // Brown
    case WETLAND:             return vec3(0.3, 0.5, 0.7);  // Blue-green
    case OCEAN:               return vec3(0.1, 0.3, 0.8);  // Blue
    default:                  return vec3(1.0, 0.0, 1.0);  // Magenta (error)
  }
}

Climate Visualization:
void renderClimateMap(ClimateType type) {
  for(int y = 0; y < mapHeight; y++) {
    for(int x = 0; x < mapWidth; x++) {
      vec3 worldPos = screenToWorld(x, y);
      float value = 0.0;
      
      switch(type) {
        case TEMPERATURE:   value = calculateTemperature(worldPos); break;
        case PRECIPITATION: value = calculatePrecipitation(worldPos); break;
        case ELEVATION:     value = getElevation(worldPos); break;
      }
      
      vec3 color = valueToColor(value, type);
      setPixel(x, y, color);
    }
  }
}