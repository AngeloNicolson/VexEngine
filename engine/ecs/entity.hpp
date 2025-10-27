#pragma once

#include <cstdint>

namespace WildCore_Engine
{
  namespace World
  {
    // Entity is just an ID
    using Entity = uint32_t;
    
    // Invalid entity constant
    constexpr Entity INVALID_ENTITY = 0;
    
    // Component type ID
    using ComponentType = uint8_t;
    
  } // namespace World
} // namespace WildCore_Engine