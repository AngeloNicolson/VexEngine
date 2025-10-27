#include <vector>
#include <unordered_map>
#include <typeindex>
#include <memory>
#include <bitset>
#include <glm/glm.hpp>

// Entity is just an ID
using Entity = uint32_t;
const Entity INVALID_ENTITY = 0;

// Component base for type identification
struct Component {};

// Example components (pure data)
struct Transform : Component {
    glm::vec3 position{0.0f};
    glm::vec3 rotation{0.0f}; 
    glm::vec3 scale{1.0f};
};

struct Velocity : Component {
    glm::vec3 velocity{0.0f};
};

struct Health : Component {
    float current = 100.0f;
    float max = 100.0f;
};

struct Mesh : Component {
    uint32_t meshId = 0;
    uint32_t materialId = 0;
};

// Component storage using sparse arrays for cache efficiency
template<typename T>
class ComponentArray {
private:
    std::vector<T> components;
    std::unordered_map<Entity, size_t> entityToIndex;
    std::unordered_map<size_t, Entity> indexToEntity;
    size_t size = 0;

public:
    void insertData(Entity entity, T component) {
        if (entityToIndex.find(entity) != entityToIndex.end()) {
            // Component already exists, update it
            components[entityToIndex[entity]] = component;
            return;
        }

        // Add new component
        size_t newIndex = size;
        entityToIndex[entity] = newIndex;
        indexToEntity[newIndex] = entity;
        
        if (newIndex >= components.size()) {
            components.resize(components.size() + 100); // Grow in chunks
        }
        
        components[newIndex] = component;
        ++size;
    }

    void removeData(Entity entity) {
        if (entityToIndex.find(entity) == entityToIndex.end()) {
            return; // Component doesn't exist
        }

        // Move last element to deleted spot to maintain contiguity
        size_t indexOfRemovedEntity = entityToIndex[entity];
        size_t indexOfLastElement = size - 1;
        components[indexOfRemovedEntity] = components[indexOfLastElement];

        // Update mappings for moved component
        Entity entityOfLastElement = indexToEntity[indexOfLastElement];
        entityToIndex[entityOfLastElement] = indexOfRemovedEntity;
        indexToEntity[indexOfRemovedEntity] = entityOfLastElement;

        // Remove old mappings
        entityToIndex.erase(entity);
        indexToEntity.erase(indexOfLastElement);
        --size;
    }

    T& getData(Entity entity) {
        return components[entityToIndex[entity]];
    }

    bool hasData(Entity entity) const {
        return entityToIndex.find(entity) != entityToIndex.end();
    }

    // Get raw array for system iteration (DOD benefit)
    T* getRawArray() { return components.data(); }
    size_t getSize() const { return size; }
    
    // Iterator access for range-based loops
    auto begin() { return components.begin(); }
    auto end() { return components.begin() + size; }
};

// Component manager handles all component types
class ComponentManager {
private:
    std::unordered_map<std::type_index, std::shared_ptr<void>> componentArrays;

    template<typename T>
    std::shared_ptr<ComponentArray<T>> getComponentArray() {
        std::type_index typeName = std::type_index(typeid(T));
        
        if (componentArrays.find(typeName) == componentArrays.end()) {
            componentArrays[typeName] = std::make_shared<ComponentArray<T>>();
        }

        return std::static_pointer_cast<ComponentArray<T>>(componentArrays[typeName]);
    }

public:
    template<typename T>
    void addComponent(Entity entity, T component) {
        getComponentArray<T>()->insertData(entity, component);
    }

    template<typename T>
    void removeComponent(Entity entity) {
        getComponentArray<T>()->removeData(entity);
    }

    template<typename T>
    T& getComponent(Entity entity) {
        return getComponentArray<T>()->getData(entity);
    }

    template<typename T>
    bool hasComponent(Entity entity) {
        return getComponentArray<T>()->hasData(entity);
    }

    template<typename T>
    ComponentArray<T>* getArray() {
        return getComponentArray<T>().get();
    }
};

// System base class
class System {
public:
    virtual ~System() = default;
    virtual void update(float deltaTime, ComponentManager& components) = 0;
};

// Example systems
class MovementSystem : public System {
public:
    void update(float deltaTime, ComponentManager& components) override {
        auto* transforms = components.getArray<Transform>();
        auto* velocities = components.getArray<Velocity>();

        // This is where DOD shines - we can iterate efficiently
        // In a more advanced implementation, we'd have entity queries
        // For now, we iterate all transforms and check for velocity
        
        for (size_t i = 0; i < transforms->getSize(); ++i) {
            // In real implementation, we'd have better entity iteration
            // This is simplified for demonstration
        }
        
        // Simplified: assume we have a way to get entities with both components
        // In practice, you'd use archetype iteration or query systems
    }
};

class RenderSystem : public System {
public:
    void update(float deltaTime, ComponentManager& components) override {
        auto* transforms = components.getArray<Transform>();
        auto* meshes = components.getArray<Mesh>();
        
        // Render all objects that have both Transform and Mesh
        // This would integrate with your existing Vulkan renderer
        
        // DOD benefit: can batch similar meshes, sort by material, etc.
        // Can also use SIMD for matrix calculations on transform array
    }
};

// Entity manager handles entity creation/destruction
class EntityManager {
private:
    Entity nextId = 1; // Start from 1, 0 is invalid
    
public:
    Entity createEntity() {
        return nextId++;
    }
    
    void destroyEntity(Entity entity, ComponentManager& components) {
        // Remove all components associated with this entity
        // In real implementation, you'd track which components each entity has
        components.removeComponent<Transform>(entity);
        components.removeComponent<Velocity>(entity);
        components.removeComponent<Health>(entity);
        components.removeComponent<Mesh>(entity);
    }
};

// Usage example
int main() {
    EntityManager entities;
    ComponentManager components;
    
    // Create entities
    Entity player = entities.createEntity();
    Entity enemy = entities.createEntity();
    
    // Add components
    components.addComponent(player, Transform{{0, 0, 0}, {0, 0, 0}, {1, 1, 1}});
    components.addComponent(player, Velocity{{1, 0, 0}});
    components.addComponent(player, Health{100, 100});
    
    components.addComponent(enemy, Transform{{10, 0, 0}, {0, 0, 0}, {1, 1, 1}});
    components.addComponent(enemy, Health{50, 50});
    
    // Create systems
    MovementSystem movementSystem;
    RenderSystem renderSystem;
    
    // Game loop
    float deltaTime = 0.016f; // 60 FPS
    
    movementSystem.update(deltaTime, components);
    renderSystem.update(deltaTime, components);
    
    return 0;
}

/*
ADVANCED OPTIMIZATIONS for production use:

1. Archetype-based storage:
   - Group entities by component signature
   - Store components in structure-of-arrays format
   - Enable SIMD processing

2. Query system:
   - Use bitsets for fast component matching
   - Cache query results between frames
   - Support exclude/optional component queries

3. Memory pooling:
   - Pre-allocate component arrays
   - Use object pools for frequent creation/destruction
   - Implement custom allocators

4. Multi-threading:
   - Systems can run in parallel if they don't conflict
   - Use job system for component processing
   - Lock-free data structures where possible

This implementation demonstrates the core concepts but would need
significant optimization for production use in a game engine.
*/