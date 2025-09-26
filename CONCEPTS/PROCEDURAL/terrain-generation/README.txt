Planetary Terrain Generation

OVERVIEW
Planetary terrain generation involves creating believable 3D landscapes on spherical surfaces at multiple scales - from continental features down to individual rocks. This requires specialized techniques for handling spherical geometry, level-of-detail, and seamless transitions.

SPHERICAL TERRAIN CHALLENGES

Coordinate Systems:
- Cartesian coordinates cause distortion at poles
- Spherical coordinates have singularities
- Cube mapping provides uniform distribution
- Geodesic subdivisions offer good coverage

Texture Mapping:
- Cylindrical projection distorts at poles
- Cube mapping creates seams at edges
- Icosahedral mapping reduces distortion
- Seamless noise generation across boundaries

Level of Detail:
- Adaptive subdivision based on camera distance
- Consistent triangle density across planet
- Smooth transitions between LOD levels
- Memory management for large datasets

TERRAIN REPRESENTATION METHODS

Heightfields:
- 2D height data displaced along surface normal
- Simple to generate and render
- Limited to single height per position
- Good for most planetary surfaces

Voxel-Based:
- 3D volume data with density values
- Supports overhangs and caves
- Higher memory requirements
- Complex collision detection

Mesh-Based:
- Direct 3D triangle mesh generation
- Flexible geometry representation
- Complex generation algorithms
- Efficient rendering pipeline

SPHERICAL SUBDIVISION STRATEGIES

Icosahedral Subdivision:
1. Start with icosahedron (20 triangular faces)
2. Subdivide each triangle into 4 smaller triangles
3. Project vertices onto sphere surface
4. Repeat subdivision for desired detail level

Advantages:
- Uniform triangle distribution
- No polar distortion
- Natural hierarchical structure

Cube Sphere:
1. Start with cube (6 square faces)
2. Subdivide each face into smaller quads
3. Project vertices onto sphere surface
4. Convert quads to triangles for rendering

Advantages:
- Simple coordinate mapping
- Easy texture addressing
- Natural LOD hierarchy

ADAPTIVE LEVEL OF DETAIL

Quadtree-Based LOD:
struct TerrainNode {
  BoundingBox bounds;
  float distanceToCamera;
  int lodLevel;
  std::array<std::unique_ptr<TerrainNode>, 4> children;
  Mesh mesh;
  bool isLeaf;
};

bool shouldSubdivide(const TerrainNode& node, const Camera& camera) {
  float distance = glm::length(camera.position - node.bounds.center);
  float threshold = node.bounds.size * lodScale;
  return distance < threshold && node.lodLevel < maxLodLevel;
}

Geomorphing:
- Smooth transitions between LOD levels
- Interpolate vertex positions during transitions
- Prevents popping artifacts
- Requires careful vertex ordering

Distance-Based Subdivision:
float getSubdivisionDistance(int lodLevel) {
  return baseLodDistance * std::pow(0.5f, lodLevel);
}

void updateLOD(TerrainNode& node, const Camera& camera) {
  float distance = getDistanceToNode(node, camera);
  float threshold = getSubdivisionDistance(node.lodLevel);
  
  if(distance < threshold && node.isLeaf && node.lodLevel < maxLod) {
    subdivideNode(node);
  } else if(distance > threshold * 2.0f && !node.isLeaf) {
    collapseNode(node);
  }
}

HEIGHTFIELD GENERATION

Spherical Noise Sampling:
// Convert sphere coordinates to noise space
glm::vec3 sphereToNoiseCoords(glm::vec3 spherePos, float radius) {
  // Option 1: Direct 3D sampling (avoids distortion)
  return spherePos * noiseScale;
  
  // Option 2: Cylindrical mapping
  float theta = atan2(spherePos.z, spherePos.x);
  float phi = acos(spherePos.y / radius);
  return glm::vec3(theta, phi, 0.0f) * noiseScale;
}

Multi-Scale Height Generation:
float generateHeight(glm::vec3 spherePos, uint32_t seed) {
  glm::vec3 noisePos = sphereToNoiseCoords(spherePos, planetRadius);
  
  // Continental scale (1000+ km features)
  float continental = fbmNoise(noisePos * 0.001f, 3) * 2000.0f;
  
  // Regional scale (100km features)  
  float regional = ridgedNoise(noisePos * 0.01f, 4) * 800.0f;
  
  // Local scale (1-10km features)
  float local = fbmNoise(noisePos * 0.1f, 5) * 200.0f;
  
  // Detail scale (100m features)
  float detail = fbmNoise(noisePos * 1.0f, 3) * 20.0f;
  
  return continental + regional + local + detail;
}

MESH GENERATION

Vertex Generation:
struct Vertex {
  glm::vec3 position;
  glm::vec3 normal;
  glm::vec2 texCoords;
  glm::vec3 tangent;
};

Vertex generateVertex(glm::vec2 uv, float planetRadius, uint32_t seed) {
  // Convert UV to sphere position
  glm::vec3 spherePos = uvToSphere(uv, planetRadius);
  
  // Get height from noise
  float height = generateHeight(spherePos, seed);
  
  // Displace along normal
  glm::vec3 normal = glm::normalize(spherePos);
  glm::vec3 position = spherePos + normal * height;
  
  // Calculate tangent for normal mapping
  glm::vec3 tangent = calculateTangent(uv);
  
  return {position, normal, uv, tangent};
}

Normal Calculation:
glm::vec3 calculateNormal(glm::vec3 position, uint32_t seed, float epsilon = 1.0f) {
  // Sample height at neighboring points
  float heightCenter = generateHeight(position, seed);
  float heightX = generateHeight(position + glm::vec3(epsilon, 0, 0), seed);
  float heightY = generateHeight(position + glm::vec3(0, epsilon, 0), seed);
  float heightZ = generateHeight(position + glm::vec3(0, 0, epsilon), seed);
  
  // Calculate gradient
  glm::vec3 gradient = glm::vec3(
    heightX - heightCenter,
    heightY - heightCenter, 
    heightZ - heightCenter
  ) / epsilon;
  
  // Normal is perpendicular to gradient
  return glm::normalize(-gradient);
}

SEAMLESS BOUNDARIES

Edge Matching:
// Ensure vertices match across chunk boundaries
glm::vec3 getSharedVertex(ChunkID chunk, glm::ivec2 localPos) {
  // Check if vertex is on chunk boundary
  if(isOnBoundary(localPos)) {
    // Use consistent coordinate system for shared vertices
    glm::ivec2 globalPos = chunkToGlobal(chunk, localPos);
    return generateVertexAtGlobal(globalPos);
  }
  return generateVertexAtLocal(chunk, localPos);
}

Crack Prevention:
// Force vertices to match across LOD boundaries
void fixLODCracks(Mesh& highDetailMesh, const Mesh& lowDetailMesh) {
  for(auto& vertex : highDetailMesh.vertices) {
    if(isOnLODBoundary(vertex)) {
      // Project vertex onto lower LOD surface
      vertex.position = projectToLowerLOD(vertex.position, lowDetailMesh);
    }
  }
}

CULLING AND OPTIMIZATION

Frustum Culling:
bool isChunkVisible(const TerrainChunk& chunk, const Camera& camera) {
  // Test chunk bounding sphere against camera frustum
  return camera.frustum.intersects(chunk.boundingSphere);
}

Occlusion Culling:
bool isChunkOccluded(const TerrainChunk& chunk, const Camera& camera) {
  // Test if chunk is hidden behind planet horizon
  glm::vec3 toPlanetCenter = planetCenter - camera.position;
  glm::vec3 toChunk = chunk.center - camera.position;
  
  float planetRadius = getPlanetRadius();
  float distanceToCenter = glm::length(toPlanetCenter);
  
  // If camera is inside planet, no occlusion
  if(distanceToCenter < planetRadius) return false;
  
  // Calculate horizon angle
  float horizonAngle = asin(planetRadius / distanceToCenter);
  float chunkAngle = acos(glm::dot(toPlanetCenter, toChunk) / 
                         (glm::length(toPlanetCenter) * glm::length(toChunk)));
  
  return chunkAngle > horizonAngle;
}

PERFORMANCE OPTIMIZATIONS

Chunk Streaming:
class TerrainStreamer {
private:
  std::unordered_map<ChunkID, TerrainChunk> activeChunks;
  std::queue<ChunkID> loadQueue;
  std::thread generationThread;

public:
  void update(const Camera& camera) {
    // Determine required chunks based on camera position
    std::set<ChunkID> requiredChunks = getRequiredChunks(camera);
    
    // Queue chunks for loading
    for(const auto& chunkId : requiredChunks) {
      if(activeChunks.find(chunkId) == activeChunks.end()) {
        loadQueue.push(chunkId);
      }
    }
    
    // Unload distant chunks
    unloadDistantChunks(camera);
  }
  
private:
  void generateChunk(ChunkID id) {
    // Generate terrain mesh on background thread
    TerrainChunk chunk = generateTerrainChunk(id);
    
    // Upload to GPU on main thread
    scheduleGPUUpload(std::move(chunk));
  }
};

GPU-Based Generation:
// Generate vertices in compute shader
layout(local_size_x = 8, local_size_y = 8) in;

layout(std430, binding = 0) buffer VertexBuffer {
  Vertex vertices[];
};

uniform mat4 chunkTransform;
uniform uint seed;
uniform float planetRadius;

void main() {
  ivec2 coord = ivec2(gl_GlobalInvocationID.xy);
  vec2 uv = vec2(coord) / vec2(chunkSize);
  
  // Generate vertex position
  vec3 spherePos = uvToSphere(uv, planetRadius);
  float height = generateHeight(spherePos, seed);
  vec3 position = spherePos + normalize(spherePos) * height;
  
  // Transform to chunk space
  position = (chunkTransform * vec4(position, 1.0)).xyz;
  
  // Store vertex
  uint index = coord.y * chunkSize + coord.x;
  vertices[index].position = position;
  vertices[index].normal = calculateNormal(spherePos, seed);
  vertices[index].texCoords = uv;
}

COLLISION DETECTION

Simplified Collision Mesh:
// Use lower detail mesh for physics
class TerrainCollision {
private:
  std::unordered_map<ChunkID, CollisionMesh> collisionMeshes;
  
public:
  float getHeightAt(glm::vec3 worldPos) {
    ChunkID chunk = worldPosToChunk(worldPos);
    if(auto it = collisionMeshes.find(chunk); it != collisionMeshes.end()) {
      return it->second.interpolateHeight(worldPos);
    }
    
    // Generate height on-demand if chunk not loaded
    return generateHeight(worldPos, planetSeed);
  }
  
  glm::vec3 getNormalAt(glm::vec3 worldPos) {
    return calculateNormal(worldPos, planetSeed);
  }
};

INTEGRATION WITH ENGINE SYSTEMS

ECS Components:
struct TerrainChunkComponent {
  ChunkID id;
  int lodLevel;
  BoundingBox bounds;
  Mesh renderMesh;
  CollisionMesh physicsMesh;
  bool needsRegeneration;
};

struct PlanetComponent {
  float radius;
  uint32_t seed;
  int maxLodLevel;
  float lodScale;
  glm::vec3 center;
};

Rendering System:
class TerrainRenderSystem : public System {
public:
  void update(ComponentManager& components, const Camera& camera) override {
    auto chunks = components.getArray<TerrainChunkComponent>();
    
    for(auto& chunk : *chunks) {
      if(isVisible(chunk, camera)) {
        renderChunk(chunk);
      }
    }
  }
};

DEBUGGING AND VISUALIZATION

Wireframe Rendering:
// Show triangle structure and LOD boundaries
void renderWireframe(const TerrainChunk& chunk) {
  glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
  renderMesh(chunk.mesh);
  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

LOD Visualization:
// Color-code chunks by LOD level
vec3 getLODColor(int lodLevel) {
  vec3 colors[] = {
    vec3(1, 0, 0), // Red - highest detail
    vec3(1, 1, 0), // Yellow
    vec3(0, 1, 0), // Green  
    vec3(0, 1, 1), // Cyan
    vec3(0, 0, 1)  // Blue - lowest detail
  };
  return colors[min(lodLevel, 4)];
}

Performance Profiling:
struct TerrainStats {
  int chunksGenerated;
  int chunksRendered;
  float generationTime;
  float renderTime;
  size_t memoryUsage;
};

COMMON ISSUES AND SOLUTIONS

T-Junctions:
- Occur at LOD boundaries
- Solution: Constrain vertices to match lower LOD
- Use consistent vertex ordering across chunks

Popping:
- Sudden appearance/disappearance of detail
- Solution: Geomorphing between LOD levels
- Fade in new detail over multiple frames

Memory Usage:
- High-detail planets consume lots of RAM
- Solution: Stream chunks based on distance
- Use compressed mesh formats

Generation Speed:
- Complex noise can be slow to evaluate
- Solution: GPU-based generation
- Cache results where possible