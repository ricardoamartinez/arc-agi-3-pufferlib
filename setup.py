"""
Build script for ARC-AGI-3 C Engine
"""
from setuptools import setup, Extension
import numpy as np
import os
import glob

# Get all game source files
game_sources = glob.glob("src/games/*.c")

# Define the extension module
arcengine_c = Extension(
    "arcengine_c",
    sources=[
        "src/arcengine.c",
        "src/binding.c",
        "src/game_loader.c",
    ] + game_sources,
    include_dirs=[
        np.get_include(),
        "src",
        "src/games",
    ],
    extra_compile_args=["-O3"] if os.name != "nt" else ["/O2"],
    define_macros=[("NPY_NO_DEPRECATED_API", "NPY_1_7_API_VERSION")],
)

setup(
    name="arcengine_c",
    version="1.0.0",
    description="High-performance C engine for ARC-AGI-3 games",
    author="ARC-AGI-3 Team",
    ext_modules=[arcengine_c],
    install_requires=["numpy"],
    python_requires=">=3.8",
)
