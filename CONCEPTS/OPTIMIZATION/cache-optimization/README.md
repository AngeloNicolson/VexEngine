# Cache Optimization - Simple Concepts

## The Problem
- **RAM**: Huge but slow (200-300 cycles)
- **Cache**: Tiny but fast (4 cycles)
- **CPU automatically copies data from RAM to Cache in chunks**

## How Cache Works

### Cache Lines
When CPU needs 1 byte, it actually loads 64 bytes (a "cache line")
```
You ask for: data[0]
CPU loads:   data[0] through data[15] (assuming 4-byte ints)
Result:      Next 15 accesses are FREE!
```

### The Parking Lot Analogy
- **RAM** = Giant parking lot (millions of spaces)
- **Cache** = Your driveway (8 spaces)
- **Problem**: Many cars need to share few spots

```
Memory addresses 0x0000, 0x1000, 0x2000... all fight for same cache spot
This is why random access is slow - constant evictions!
```

## Why Data-Oriented Design Works

### Bad (Random Access)
```cpp
GameObject* objects[1000];  // Pointers to random locations
for (auto obj : objects) {
    obj->pos.x += 1;  // Cache miss every time!
}
```
Each object at random address = cache miss = 200 cycles

### Good (Sequential Access)
```cpp
float positions_x[1000];  // All X positions together
for (int i = 0; i < 1000; i++) {
    positions_x[i] += 1;  // Cache hit!
}
```
Sequential memory = cache hits = 4 cycles

## The Key Insight

**We don't manage the cache - we arrange our data to be cache-friendly!**

1. **CPU loads cache automatically** (we can't control this)
2. **We control data layout** (struct of arrays vs array of structs)
3. **Sequential = Fast, Random = Slow**

## Real Performance Impact

```
Accessing data in L1 cache: 4 cycles
Accessing data in L2 cache: 12 cycles  
Accessing data in L3 cache: 40 cycles
Accessing data in RAM:      200-300 cycles

75x faster when data is in L1 cache!
```

## Simple Rules

1. **Keep data that's used together, stored together**
2. **Access memory sequentially when possible**
3. **Avoid pointer chasing (following pointers to random locations)**
4. **Process similar things in batches**

## In VexEngine

Your ECS does this automatically:
```cpp
// All transforms stored together
ComponentArray<Transform> transforms;

// System processes them sequentially
for (auto& transform : transforms) {
    // Cache friendly! Each iteration likely hits cache
}
```

That's it! Cache optimization is just about arranging data so the CPU's automatic caching works in your favor.