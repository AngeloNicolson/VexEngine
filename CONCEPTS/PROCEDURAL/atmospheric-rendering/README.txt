Atmospheric Rendering

OVERVIEW
Atmospheric rendering simulates the scattering of light through a planet's atmosphere to create realistic sky colors, sunsets, and atmospheric perspective. This involves complex physics-based calculations that create convincing day/night cycles and weather effects.

ATMOSPHERIC SCATTERING PHYSICS

Rayleigh Scattering:
- Caused by particles much smaller than light wavelength
- Inversely proportional to wavelength^4
- Blue light scatters more than red light
- Creates blue sky and red sunsets

Mie Scattering:
- Caused by particles similar to light wavelength (dust, water vapor)
- Less wavelength dependent
- Creates haze and forward scattering around sun
- Responsible for atmospheric glow

Extinction:
- Absorption and out-scattering of light
- Causes objects to fade with distance
- Creates atmospheric perspective
- Depends on particle density and wavelength

MATHEMATICAL MODEL

Scattering Coefficients:
// Rayleigh scattering coefficient (per wavelength)
vec3 betaR = vec3(5.8e-6, 13.5e-6, 33.1e-6); // RGB wavelengths

// Mie scattering coefficient  
float betaM = 21e-6;

// Scale heights (how quickly density falls off)
float HR = 8000.0;  // Rayleigh scale height (m)
float HM = 1200.0;  // Mie scale height (m)

Optical Depth Calculation:
float calculateOpticalDepth(vec3 start, vec3 end, float scaleHeight) {
  const int SAMPLES = 16;
  float stepSize = length(end - start) / float(SAMPLES);
  float opticalDepth = 0.0;
  
  for(int i = 0; i < SAMPLES; i++) {
    vec3 samplePoint = start + (end - start) * (float(i) + 0.5) / float(SAMPLES);
    float height = length(samplePoint) - planetRadius;
    float density = exp(-height / scaleHeight);
    opticalDepth += density * stepSize;
  }
  
  return opticalDepth;
}

SINGLE SCATTERING IMPLEMENTATION

Basic Atmospheric Shader:
vec3 calculateAtmosphericScattering(vec3 rayStart, vec3 rayDir, float rayLength, vec3 sunDir) {
  const int SAMPLES = 16;
  float stepSize = rayLength / float(SAMPLES);
  
  vec3 totalRayleigh = vec3(0.0);
  vec3 totalMie = vec3(0.0);
  
  float opticalDepthR = 0.0;
  float opticalDepthM = 0.0;
  
  for(int i = 0; i < SAMPLES; i++) {
    vec3 samplePoint = rayStart + rayDir * (float(i) + 0.5) * stepSize;
    float height = length(samplePoint) - planetRadius;
    
    // Density at sample point
    float densityR = exp(-height / HR);
    float densityM = exp(-height / HM);
    
    // Optical depth from ray start to sample point
    opticalDepthR += densityR * stepSize;
    opticalDepthM += densityM * stepSize;
    
    // Optical depth from sample point to sun
    float sunOpticalDepthR = calculateOpticalDepth(samplePoint, samplePoint + sunDir * 1e6, HR);
    float sunOpticalDepthM = calculateOpticalDepth(samplePoint, samplePoint + sunDir * 1e6, HM);
    
    // Total optical depth
    vec3 tau = betaR * (opticalDepthR + sunOpticalDepthR) + betaM * (opticalDepthM + sunOpticalDepthM);
    
    // Transmittance
    vec3 transmittance = exp(-tau);
    
    // In-scattering
    totalRayleigh += densityR * transmittance * stepSize;
    totalMie += densityM * transmittance * stepSize;
  }
  
  // Phase functions
  float mu = dot(rayDir, sunDir);
  float phaseR = 3.0 / (16.0 * PI) * (1.0 + mu * mu);
  float g = 0.76; // Mie phase function parameter
  float phaseM = 3.0 / (8.0 * PI) * ((1.0 - g * g) * (1.0 + mu * mu)) / 
                 ((2.0 + g * g) * pow(1.0 + g * g - 2.0 * g * mu, 1.5));
  
  return sunIntensity * (betaR * phaseR * totalRayleigh + betaM * phaseM * totalMie);
}

OPTIMIZATION TECHNIQUES

Precomputed Atmosphere:
// Precompute scattering in lookup tables
void precomputeAtmosphere() {
  // 4D texture: view height, sun zenith, view zenith, sun azimuth
  for(int h = 0; h < heightSamples; h++) {
    for(int sunZenith = 0; sunZenith < sunZenithSamples; sunZenith++) {
      for(int viewZenith = 0; viewZenith < viewZenithSamples; viewZenith++) {
        for(int sunAzimuth = 0; sunAzimuth < sunAzimuthSamples; sunAzimuth++) {
          vec3 scattering = calculateScattering(h, sunZenith, viewZenith, sunAzimuth);
          atmosphereTexture[h][sunZenith][viewZenith][sunAzimuth] = scattering;
        }
      }
    }
  }
}

Approximation Methods:
// Simplified atmospheric scattering for real-time use
vec3 fastAtmosphereColor(vec3 rayDir, vec3 sunDir) {
  float sunDot = dot(rayDir, sunDir);
  
  // Simple gradient based on ray direction
  float horizon = 1.0 - abs(rayDir.y);
  vec3 skyColor = mix(zenithColor, horizonColor, horizon);
  
  // Sun contribution
  float sunInfluence = pow(max(0.0, sunDot), 32.0);
  skyColor += sunColor * sunInfluence;
  
  // Atmospheric perspective
  float height = rayDir.y * 0.5 + 0.5;
  skyColor = mix(skyColor, fogColor, 1.0 - height);
  
  return skyColor;
}

AERIAL PERSPECTIVE

Distance Fog:
vec3 applyAerialPerspective(vec3 objectColor, vec3 worldPos, vec3 cameraPos) {
  float distance = length(worldPos - cameraPos);
  float fogAmount = 1.0 - exp(-distance * fogDensity);
  
  // Sample atmospheric color in direction of object
  vec3 rayDir = normalize(worldPos - cameraPos);
  vec3 atmosphereColor = sampleAtmosphere(rayDir, sunDirection);
  
  return mix(objectColor, atmosphereColor, fogAmount);
}

Height-Based Fog:
float calculateHeightFog(vec3 rayStart, vec3 rayEnd) {
  float heightStart = rayStart.y;
  float heightEnd = rayEnd.y;
  
  if(heightStart == heightEnd) {
    return exp(-heightStart * fogFalloff) * length(rayEnd - rayStart);
  }
  
  float deltaHeight = heightEnd - heightStart;
  float rayLength = length(rayEnd - rayStart);
  
  return (exp(-heightStart * fogFalloff) - exp(-heightEnd * fogFalloff)) * 
         rayLength / (deltaHeight * fogFalloff);
}

CLOUD RENDERING

Volumetric Clouds:
vec4 renderVolumetricClouds(vec3 rayStart, vec3 rayDir, float maxDistance) {
  const int CLOUD_SAMPLES = 32;
  float stepSize = maxDistance / float(CLOUD_SAMPLES);
  
  vec4 cloudColor = vec4(0.0);
  float transmittance = 1.0;
  
  for(int i = 0; i < CLOUD_SAMPLES; i++) {
    vec3 samplePos = rayStart + rayDir * float(i) * stepSize;
    
    // Sample cloud density from 3D noise
    float density = sampleCloudDensity(samplePos);
    if(density <= 0.0) continue;
    
    // Calculate lighting
    vec3 lightColor = calculateCloudLighting(samplePos, sunDirection);
    
    // Beer's law for light extinction
    float extinction = density * extinctionCoeff;
    float sampleTransmittance = exp(-extinction * stepSize);
    
    // Accumulate color
    vec3 luminance = lightColor * density * stepSize;
    cloudColor.rgb += luminance * transmittance;
    
    // Update transmittance
    transmittance *= sampleTransmittance;
    cloudColor.a = 1.0 - transmittance;
    
    // Early exit if fully opaque
    if(transmittance < 0.01) break;
  }
  
  return cloudColor;
}

Cloud Lighting:
vec3 calculateCloudLighting(vec3 position, vec3 sunDir) {
  // Sample towards sun for direct lighting
  float sunSamples = 8.0;
  float lightTransmittance = 1.0;
  
  for(int i = 0; i < int(sunSamples); i++) {
    vec3 samplePos = position + sunDir * float(i) * lightStepSize;
    float density = sampleCloudDensity(samplePos);
    lightTransmittance *= exp(-density * extinctionCoeff * lightStepSize);
  }
  
  // Combine direct and ambient lighting
  vec3 directLight = sunColor * lightTransmittance;
  vec3 ambientLight = skyColor * ambientStrength;
  
  return directLight + ambientLight;
}

DYNAMIC WEATHER SYSTEMS

Weather Patterns:
struct WeatherData {
  float cloudCoverage;     // 0-1
  float cloudDensity;      // 0-1  
  float precipitation;     // 0-1
  float windSpeed;         // m/s
  vec2 windDirection;      // normalized
  float temperature;       // Celsius
  float humidity;          // 0-1
};

WeatherData generateWeather(vec3 worldPos, float time) {
  WeatherData weather;
  
  // Large-scale weather patterns
  float weatherScale = 0.001;
  vec3 weatherPos = worldPos * weatherScale + vec3(time * 0.1, 0, 0);
  
  // Cloud coverage based on large-scale noise
  weather.cloudCoverage = fbmNoise(weatherPos, 3) * 0.5 + 0.5;
  
  // Cloud density varies with coverage
  weather.cloudDensity = weather.cloudCoverage * 0.8 + 0.2;
  
  // Precipitation likelihood
  weather.precipitation = smoothstep(0.6, 0.9, weather.cloudCoverage);
  
  // Wind patterns
  vec2 windNoise = vec2(
    fbmNoise(weatherPos + vec3(100, 0, 0), 2),
    fbmNoise(weatherPos + vec3(0, 100, 0), 2)
  );
  weather.windDirection = normalize(windNoise);
  weather.windSpeed = length(windNoise) * 20.0; // 0-20 m/s
  
  return weather;
}

TIME OF DAY VARIATIONS

Sun Position:
vec3 calculateSunDirection(float timeOfDay, float latitude, float dayOfYear) {
  // Convert time of day to hour angle
  float hourAngle = (timeOfDay - 12.0) * 15.0 * PI / 180.0; // degrees to radians
  
  // Solar declination (Earth's tilt)
  float declination = 23.45 * sin(2.0 * PI * (dayOfYear - 81.0) / 365.0) * PI / 180.0;
  
  // Calculate sun position
  float latRad = latitude * PI / 180.0;
  
  float sunElevation = asin(sin(latRad) * sin(declination) + 
                           cos(latRad) * cos(declination) * cos(hourAngle));
  
  float sunAzimuth = atan(sin(hourAngle) / (cos(hourAngle) * sin(latRad) - 
                         tan(declination) * cos(latRad)));
  
  // Convert to Cartesian coordinates
  vec3 sunDir;
  sunDir.x = cos(sunElevation) * sin(sunAzimuth);
  sunDir.y = sin(sunElevation);
  sunDir.z = cos(sunElevation) * cos(sunAzimuth);
  
  return normalize(sunDir);
}

Atmospheric Color Changes:
vec3 getSunColor(float sunElevation) {
  // Sun becomes redder at low elevations due to atmospheric scattering
  float elevation = max(0.0, sunElevation);
  
  vec3 noonColor = vec3(1.0, 1.0, 0.9);      // Slightly warm white
  vec3 sunsetColor = vec3(1.0, 0.3, 0.1);    // Orange-red
  
  float t = smoothstep(0.0, 30.0 * PI / 180.0, elevation); // 0-30 degrees
  return mix(sunsetColor, noonColor, t);
}

INTEGRATION WITH PLANET RENDERING

Atmospheric Layers:
1. Ground level: Dense atmosphere, strong scattering
2. Troposphere: Weather, clouds, most atmospheric effects  
3. Stratosphere: Thin atmosphere, minimal scattering
4. Space: No atmosphere, stars visible

Transition Zones:
float getAtmosphereDensity(float altitude) {
  if(altitude < 0.0) return 1.0; // Below sea level
  
  // Exponential falloff
  return exp(-altitude / scaleHeight);
}

Space Transition:
vec3 renderSpaceTransition(vec3 rayDir, float cameraAltitude) {
  float atmosphereThickness = 100000.0; // 100km
  float spaceBlend = smoothstep(50000.0, atmosphereThickness, cameraAltitude);
  
  vec3 atmosphereColor = calculateAtmosphericScattering(rayDir);
  vec3 spaceColor = vec3(0.0); // Pure black space
  
  return mix(atmosphereColor, spaceColor, spaceBlend);
}

PERFORMANCE CONSIDERATIONS

LOD for Atmosphere:
- Use simpler models for distant viewing
- Reduce sampling for real-time requirements  
- Precompute expensive calculations

GPU Optimization:
- Use compute shaders for volumetric effects
- Temporal upsampling for expensive effects
- Screen-space optimizations where possible

Memory Management:
- Stream atmospheric data based on view distance
- Use compressed formats for lookup tables
- Cache computed atmospheric states

DEBUGGING TOOLS

Atmospheric Visualization:
- Render optical depth as heatmap
- Visualize scattering coefficients
- Show phase function contributions

Performance Metrics:
- Track atmospheric rendering cost
- Monitor memory usage of atmosphere textures
- Profile different quality settings

Parameter Tuning:
- Real-time adjustment of scattering parameters
- Visual comparison tools
- Reference image matching