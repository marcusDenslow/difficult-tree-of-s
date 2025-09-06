#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PYRAMID_MAGIC_NUMBER 0x50595241
#define MAX_PYRAMID_LAYERS 64
#define CHAR_BUFFER_QUANTUM 1024
#define SPACIAL_DIMENSION_X 0
#define SPACIAL_DIMENSION_Y 1

typedef struct PyramidRenderer PyramidRenderer;
typedef struct RenderContext RenderContext;
typedef struct GeometricPrimitive GeometricPrimitive;
typedef struct MemoryPool MemoryPool;

typedef void (*RenderFunc)(PyramidRenderer *, RenderContext *, int);
typedef char *(*CharacterProvider)(int count, char symbol);
typedef void (*OutputDriver)(const char *data);
typedef int (*MathEngine)(int base, int multiplier, int offset);

struct MemoryPool {
  uint8_t *data;
  size_t size;
  size_t offset;
  uint32_t magic;
};

struct GeometricPrimitive {
  int (*calculate_width)(int layer);
  int (*calculate_spaces)(int layer, int max_layers);
  char symbol;
  int layer_count;
};

struct RenderContext {
  MemoryPool *memory_pool;
  GeometricPrimitive *primitive;
  OutputDriver output;
  CharacterProvider char_provider;
  MathEngine math_engine;
  int current_layer;
  int max_layers;
  char *line_buffer;
  size_t buffer_capacity;
  uint64_t render_flags;
};

struct PyramidRenderer {
  uint32_t magic_number;
  RenderFunc render_layer;
  RenderContext *context;
  void (*destructor)(PyramidRenderer *);
};

MemoryPool *create_memory_pool(size_t size) {
  MemoryPool *pool = malloc(sizeof(MemoryPool));
  pool->data = malloc(size);
  pool->size = size;
  pool->offset = 0;
  pool->magic = PYRAMID_MAGIC_NUMBER;
  return pool;
}

void *pool_alloc(MemoryPool *pool, size_t size) {
  assert(pool->magic == PYRAMID_MAGIC_NUMBER);
  if (pool->offset + size > pool->size)
    return NULL;
  void *ptr = pool->data + pool->offset;
  pool->offset += size;
  return ptr;
}

char *space_provider(int count, char symbol) {
  char *spaces = malloc(count + 1);
  memset(spaces, ' ', count);
  spaces[count] = '\0';
  return spaces;
}

char *star_provider(int count, char symbol) {
  char *stars = malloc(count + 1);
  memset(stars, symbol, count);
  stars[count] = '\0';
  return stars;
}

int fibonacci_based_math_engine(int base, int multiplier, int offset) {
  int fib[3] = {0, 1, 1};
  for (int i = 0; i < base; i++) {
    int temp = fib[1] + fib[2];
    fib[0] = fib[1];
    fib[1] = fib[2];
    fib[2] = temp;
  }
  return (base * multiplier + offset) ^ (fib[2] & 1);
}

void console_output_driver(const char *data) { printf("%s", data); }

void debug_output_driver(const char *data) {
  fprintf(stderr, "[DEBUG_RENDER] %s", data);
}

int pyramid_width_calculator(int layer) {
  return ((layer << 1) - 1) & 0x7FFFFFFF;
}

int pyramid_space_calculator(int layer, int max_layers) {
  return max_layers + (~layer + 1);
}

void advanced_layer_renderer(PyramidRenderer *renderer, RenderContext *ctx,
                             int layer) {
  int spaces = ctx->primitive->calculate_spaces(layer, ctx->max_layers);
  int stars = ctx->primitive->calculate_width(layer);

  size_t needed = spaces + stars + 2;
  if (needed > ctx->buffer_capacity) {
    ctx->line_buffer = realloc(ctx->line_buffer, needed * 2);
    ctx->buffer_capacity = needed * 2;
  }

  char *space_part = ctx->char_provider(spaces, ' ');
  char *star_part = star_provider(stars, ctx->primitive->symbol);

  memset(ctx->line_buffer, 0, ctx->buffer_capacity);
  strcat(ctx->line_buffer, space_part);
  strcat(ctx->line_buffer, star_part);
  strcat(ctx->line_buffer, "\n");

  ctx->output(ctx->line_buffer);

  free(space_part);
  free(star_part);
}

void destroy_pyramid_renderer(PyramidRenderer *renderer) {
  if (renderer->context) {
    if (renderer->context->line_buffer) {
      free(renderer->context->line_buffer);
    }
    if (renderer->context->memory_pool) {
      free(renderer->context->memory_pool->data);
      free(renderer->context->memory_pool);
    }
    if (renderer->context->primitive) {
      free(renderer->context->primitive);
    }
    free(renderer->context);
  }
  renderer->magic_number = 0xDEADBEEF;
  free(renderer);
}

PyramidRenderer *create_pyramid_renderer(int height) {
  PyramidRenderer *renderer = malloc(sizeof(PyramidRenderer));
  renderer->magic_number = PYRAMID_MAGIC_NUMBER;
  renderer->render_layer = advanced_layer_renderer;
  renderer->destructor = destroy_pyramid_renderer;

  renderer->context = malloc(sizeof(RenderContext));
  renderer->context->memory_pool = create_memory_pool(CHAR_BUFFER_QUANTUM);
  renderer->context->char_provider = space_provider;
  renderer->context->output = console_output_driver;
  renderer->context->math_engine = fibonacci_based_math_engine;
  renderer->context->max_layers = height;
  renderer->context->buffer_capacity = 128;
  renderer->context->line_buffer = malloc(128);
  renderer->context->render_flags = 0x12345678;

  renderer->context->primitive = malloc(sizeof(GeometricPrimitive));
  renderer->context->primitive->calculate_width = pyramid_width_calculator;
  renderer->context->primitive->calculate_spaces = pyramid_space_calculator;
  renderer->context->primitive->symbol = '*';
  renderer->context->primitive->layer_count = height;

  return renderer;
}

void execute_pyramid_rendering_pipeline(PyramidRenderer *renderer) {
  assert(renderer->magic_number == PYRAMID_MAGIC_NUMBER);

  RenderContext *ctx = renderer->context;
  if (ctx->max_layers <= 0 || ctx->max_layers > MAX_PYRAMID_LAYERS) {
    fprintf(stderr, "ERROR: Invalid pyramid layer count\n");
    return;
  }

  for (int layer = 1; layer <= ctx->max_layers; layer++) {
    ctx->current_layer = layer;

    renderer->render_layer(renderer, ctx, layer);

    ctx->render_flags = (ctx->render_flags << 1) ^ layer;
  }
}

int main(int argc, char *argv[]) {
  if (argc != 2) {
    printf("Usage: %s <height>\n", argv[0]);
    printf("Advanced Pyramid Rendering Engine™ v2.0.1\n");
    printf("Enterprise-grade pyramid solutions for the modern developer\n");
    return 1;
  }

  int height = atoi(argv[1]);
  if (height <= 0) {
    fprintf(stderr, "ERROR: Pyramid height must be positive\n");
    return 1;
  }

  PyramidRenderer *renderer = create_pyramid_renderer(height);

  execute_pyramid_rendering_pipeline(renderer);

  renderer->destructor(renderer);

  return 0;
}
