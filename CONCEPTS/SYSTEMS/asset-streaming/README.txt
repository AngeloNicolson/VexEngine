Asset Streaming Systems

OVERVIEW
Asset streaming dynamically loads and unloads game assets (textures, meshes, audio, etc.) based on player location and predicted needs. This enables large game worlds that exceed available RAM while maintaining smooth gameplay performance.

WHY STREAMING IS NECESSARY

Memory Constraints:
- Modern games have terabytes of assets
- Consoles/PCs have gigabytes of RAM
- Cannot load entire game world at once
- Need to balance quality vs. memory usage

Performance Requirements:
- Assets must load without gameplay hitches
- Loading should be invisible to player
- Minimize pop-in and loading artifacts
- Maintain consistent frame rates

STREAMING STRATEGIES

Distance-Based Streaming:
- Load assets within radius of player
- Higher detail near player, lower detail farther away
- Simple but may load unnecessary assets

Sector-Based Streaming:
- Divide world into sectors/regions
- Load assets for current and adjacent sectors
- Better memory utilization than distance-based

Predictive Streaming:
- Analyze player movement patterns
- Pre-load assets in likely travel direction
- Use AI/heuristics to predict asset needs

Portal-Based Streaming:
- Use visibility portals to determine needed assets
- Only load assets in visible areas
- Complex to implement but very efficient

LEVEL OF DETAIL (LOD) INTEGRATION

LOD Hierarchy:
Level 0: Highest detail (nearby objects)
Level 1: Medium detail (middle distance)
Level 2: Low detail (far distance)
Level 3: Billboard/impostor (very far)

Streaming LOD Levels:
- Stream in higher LOD as player approaches
- Stream out lower LOD when no longer needed
- Hysteresis prevents constant loading/unloading

Temporal LOD:
- Different update frequencies for different distances
- Far objects updated less frequently
- Reduces CPU overhead for distant content

MEMORY MANAGEMENT

Memory Pools:
- Separate pools for different asset types
- Texture pool, mesh pool, audio pool
- Fixed-size allocations prevent fragmentation

Reference Counting:
- Track asset usage across systems
- Automatically unload when ref count reaches zero
- Handle shared assets between multiple objects

Least Recently Used (LRU) Eviction:
class AssetCache {
private:
  struct AssetNode {
    AssetHandle handle;
    std::shared_ptr<Asset> asset;
    std::list<AssetNode>::iterator lruIterator;
  };
  
  std::unordered_map<AssetHandle, AssetNode> assets;
  std::list<AssetNode> lruList;
  size_t maxMemory;
  size_t currentMemory;

public:
  std::shared_ptr<Asset> getAsset(AssetHandle handle) {
    auto it = assets.find(handle);
    if(it != assets.end()) {
      // Move to front of LRU list
      lruList.splice(lruList.begin(), lruList, it->second.lruIterator);
      return it->second.asset;
    }
    
    // Load asset and add to cache
    auto asset = loadAsset(handle);
    addToCache(handle, asset);
    return asset;
  }
  
private:
  void evictLRU() {
    while(currentMemory > maxMemory && !lruList.empty()) {
      auto& oldest = lruList.back();
      currentMemory -= oldest.asset->getMemorySize();
      assets.erase(oldest.handle);
      lruList.pop_back();
    }
  }
};

ASYNC LOADING ARCHITECTURE

I/O Thread Pool:
- Dedicated threads for file operations
- Queue-based job system for load requests
- Priority queues for urgent vs. background loading

Decompression Pipeline:
1. Read compressed data from disk (I/O thread)
2. Decompress data (Worker thread)
3. Process/convert data (Worker thread) 
4. Upload to GPU (Main thread)

Streaming States:
enum class AssetState {
  Unloaded,     // Not in memory
  Loading,      // Currently being loaded
  Loaded,       // Available for use
  Unloading     // Being removed from memory
};

Load Request Management:
struct LoadRequest {
  AssetHandle handle;
  Priority priority;
  float distance;      // For sorting
  bool urgent;         // Must complete this frame
  std::function<void(Asset*)> callback;
};

class StreamingManager {
private:
  std::priority_queue<LoadRequest> loadQueue;
  std::vector<std::thread> ioThreads;
  
public:
  void requestAsset(AssetHandle handle, Priority priority) {
    LoadRequest request{handle, priority, calculateDistance(handle)};
    loadQueue.push(request);
  }
  
  void processLoadQueue() {
    // Process highest priority requests first
    while(!loadQueue.empty() && canStartNewLoad()) {
      auto request = loadQueue.top();
      loadQueue.pop();
      
      if(shouldCancelLoad(request)) continue;
      
      startAsyncLoad(request);
    }
  }
};

TEXTURE STREAMING

Mip-Level Streaming:
- Load low-resolution mips first
- Stream in higher resolution as needed
- Reduces initial load time and memory usage

Texture Atlasing:
- Combine small textures into larger atlases
- Reduces number of individual load operations
- Better GPU memory utilization

Virtual Texturing:
- Divide textures into tiles
- Load only visible tiles
- Requires specialized hardware/software support

MESH STREAMING

Progressive Meshes:
- Base mesh with incremental detail additions
- Stream in additional geometry for close objects
- Seamless transitions between detail levels

Mesh Compression:
- Compress vertex data for storage/transmission
- Decompress during loading process
- Balance between compression ratio and decode speed

Instancing Considerations:
- Shared meshes across multiple instances
- Reference counting prevents premature unloading
- LOD selection per instance but shared mesh data

AUDIO STREAMING

Compressed Audio Formats:
- Stream compressed audio (MP3, OGG, etc.)
- Decompress in real-time during playback
- Buffer ahead to prevent audio dropouts

Audio Distance Culling:
- Don't load audio beyond hearing range
- Use 3D audio distance attenuation
- Prioritize important sounds over ambient

Music Streaming:
- Seamless transitions between music tracks
- Crossfading to hide loading
- Predictive loading based on game state

PERFORMANCE OPTIMIZATION

I/O Bandwidth Management:
- Limit concurrent disk reads
- Batch small reads into larger operations
- Use asynchronous I/O APIs (io_uring on Linux)

Memory Bandwidth:
- Stream to GPU memory asynchronously
- Use staging buffers for large uploads
- Spread uploads across multiple frames

Cache Optimization:
- Keep frequently accessed assets in memory
- Use temporal locality for caching decisions
- Consider asset dependencies in eviction

DEBUGGING AND PROFILING

Streaming Metrics:
- Assets loaded/unloaded per frame
- Memory usage by asset type
- I/O bandwidth utilization
- Queue depths and wait times

Visualization Tools:
- Asset dependency graphs
- Memory usage over time
- Streaming radius visualization
- LOD transition debugging

Performance Profiling:
- I/O thread utilization
- Main thread stalls waiting for assets
- GPU memory fragmentation
- Asset processing pipeline bottlenecks

COMMON ISSUES

Pop-In Artifacts:
- Objects suddenly appearing when loaded
- Solution: Fade-in animations, predictive loading

Loading Hitches:
- Frame rate drops during asset loading
- Solution: Spread work across multiple frames

Memory Fragmentation:
- Inefficient memory usage over time
- Solution: Memory compaction, fixed-size pools

Asset Dependencies:
- Circular dependencies prevent unloading
- Solution: Careful dependency management, weak references

INTEGRATION WITH ENGINE SYSTEMS

Rendering Integration:
- Placeholder assets while loading
- LOD selection based on streaming state
- Culling systems work with streaming manager

Physics Integration:
- Collision meshes follow same streaming rules
- Simplified collision for distant objects
- Physics simulation LOD

Gameplay Integration:
- Scripts handle missing asset cases gracefully
- Gameplay systems adapt to available detail level
- Save/load systems coordinate with streaming

PLATFORM CONSIDERATIONS

Console Specifics:
- Fast SSD loading on modern consoles
- DirectStorage API for efficient GPU loading
- Memory layout optimization for specific hardware

Mobile Considerations:
- Limited RAM requires aggressive streaming
- Flash storage performance characteristics
- Battery life impact of continuous loading

PC Considerations:
- Wide variety of storage performance
- Graceful degradation for slow storage
- User-configurable quality settings