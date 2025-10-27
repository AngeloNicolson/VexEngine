CC = g++
CFLAGS = -std=c++17 -O2 -Wall -Wextra
LDFLAGS = -lglfw -lvulkan -ldl -lpthread -lX11 -lXxf86vm -lXrandr -lXi

.PHONY: all clean triangle quad lighting textures instancing device_extensions help

all: help

triangle:
	$(CC) $(CFLAGS) triangle.cpp -o triangle $(LDFLAGS)
	@echo "Built: ./triangle - Basic triangle rendering"

quad:
	$(CC) $(CFLAGS) quad.cpp -o quad $(LDFLAGS)
	@echo "Built: ./quad - Textured quad rendering"

lighting:
	$(CC) $(CFLAGS) lighting.cpp -o lighting $(LDFLAGS)
	@echo "Built: ./lighting - Basic lighting models"

textures:
	$(CC) $(CFLAGS) textures.cpp -o textures $(LDFLAGS)
	@echo "Built: ./textures - Texture loading and mapping"

instancing:
	$(CC) $(CFLAGS) instancing.cpp -o instancing $(LDFLAGS)
	@echo "Built: ./instancing - Instanced rendering demo"

device_extensions:
	$(CC) $(CFLAGS) vulkan_device_extensions.cpp -o device_extensions $(LDFLAGS)
	@echo "Built: ./device_extensions - Enumerate Vulkan device extensions"

clean:
	rm -f triangle quad lighting textures instancing device_extensions

help:
	@echo "Vulkan Playground - Individual Concept Files"
	@echo "==========================================="
	@echo "Available targets:"
	@echo "  triangle         - Basic triangle with vertex buffers"
	@echo "  quad             - Textured quad rendering"
	@echo "  lighting         - Phong/Lambert lighting models"
	@echo "  textures         - Texture loading and UV mapping"
	@echo "  instancing       - Efficient instanced rendering"
	@echo "  device_extensions - Enumerate Vulkan device extensions"
	@echo "  clean            - Remove all built executables"
	@echo ""
	@echo "Usage: make device_extensions && ./device_extensions"