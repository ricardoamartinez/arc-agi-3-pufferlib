# ARC-AGI-3 C Engine

High-performance C implementation of the ARC-AGI-3 game engine, achieving **28-262x speedup** over Python.

## 🚀 Performance

| Game | Python | C (render) | C (no render) | Speedup |
|------|--------|------------|---------------|---------|
| ls20 | 267 sps | 7,491 sps | 108,087 sps | **28x** |
| ft09 | 1,263 sps | 53,527 sps | 942,945 sps | **42x** |
| vc33 | 197 sps | 51,624 sps | 948,503 sps | **262x** |

**GPU Rendering (PyTorch CUDA):**
| Envs | Steps/sec | Speedup vs CPU |
|------|-----------|----------------|
| 16 | 362,204 | 6.8x |
| 64 | 1,494,658 | 27.9x |
| 256 | 5,808,461 | 108.5x |
| 1024 | **12,965,565** | **242x** |

**Key Finding:** Rendering = 93-94% of CPU execution time. Use `step_fast()` for RL training!

## 📁 Project Structure

```
arcengine-c/
├── src/                    # C source code
│   ├── arcengine.c/h       # Core engine (step, reset, render)
│   ├── binding.c           # Python C extension bindings
│   ├── game_loader.c/h     # Dynamic game loading
│   └── games/              # Converted game implementations
│       ├── ls20.c/h        # Light Switch game
│       ├── ft09.c/h        # Fruit Tetris game
│       └── vc33.c/h        # Vortex Collector game
├── python/
│   ├── arc_env.py          # Python wrapper for C engine
│   └── arc_agi/            # Original Python engine (reference)
├── tools/
│   └── generate_c_levels.py # Python→C converter
├── benchmarks/
│   └── benchmark.py        # Performance benchmark suite
├── examples/
│   └── test_games.py       # Example usage
└── setup.py                # Build script
```

## 🛠️ Building

```bash
# Install dependencies
pip install numpy

# Build the C extension
python setup.py build_ext --inplace
```

## 📖 Usage

```python
import arcengine_c
import numpy as np

# Create environments
env = arcengine_c.create_envs(16, "ls20")  # 16 parallel envs
arcengine_c.reset(env)

# Step with actions
actions = np.zeros(16, dtype=np.int32)
obs, rewards, dones, info = arcengine_c.step(env, actions)

# For RL training (skip rendering - 10x faster!)
obs, rewards, dones, info = arcengine_c.step_fast(env, actions)

# Clean up
arcengine_c.free_envs(env)
```

## 🎮 Supported Games

- **ls20** (Light Switch): 400+ levels, toggle puzzle
- **ft09** (Fruit Tetris): 100 levels, falling block game
- **vc33** (Vortex Collector): 100 levels, collection game

## 🔧 Python→C Conversion

The `tools/generate_c_levels.py` script converts Python game definitions to optimized C code:

```bash
python tools/generate_c_levels.py
```

This extracts sprites, levels, and game logic from the Python engine and generates C source files.

## 📊 Benchmarks

Run the full CPU + GPU benchmark:

```bash
python benchmarks/benchmark.py
```

## 🏗️ Architecture

```
┌─────────────────────────────────────────────────────┐
│                   Python API                         │
│              (arcengine_c module)                    │
├─────────────────────────────────────────────────────┤
│                   binding.c                          │
│         (Python C Extension Interface)               │
├─────────────────────────────────────────────────────┤
│                  arcengine.c                         │
│    (Core: step, reset, render, camera)               │
├─────────────────────────────────────────────────────┤
│                 game_loader.c                        │
│         (Dynamic game dispatch)                      │
├─────────────────────────────────────────────────────┤
│  ls20.c  │  ft09.c  │  vc33.c  │  (more games...)   │
│  Game-specific logic & levels                        │
└─────────────────────────────────────────────────────┘
```

## 📜 License

MIT License - See original ARC-AGI-3 toolkit for attribution.

## 🙏 Credits

- Original Python engine from ARC-AGI-3 competition
- C port optimizations for high-speed RL training
