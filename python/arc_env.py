#!/usr/bin/env python3
"""
PufferLib Ocean wrapper for ARC-AGI games.

This module provides a PufferLib-compatible environment interface
that uses the C arcengine backend for maximum performance.
"""

import numpy as np
import gymnasium
from typing import Optional, Tuple, Dict, Any, List

try:
    import arcengine_c
    HAS_C_BACKEND = True
except ImportError:
    HAS_C_BACKEND = False
    print("Warning: C backend not available. Build with: python setup.py build_ext --inplace")


class ArcOceanEnv:
    """
    PufferLib Ocean-style environment for ARC-AGI games.
    
    This environment uses the C backend for maximum performance,
    targeting 1M+ steps/second with vectorization.
    """
    
    # Observation and action spaces
    single_observation_space = gymnasium.spaces.Box(
        low=-1, high=15, shape=(64, 64), dtype=np.int8
    )
    single_action_space = gymnasium.spaces.Discrete(8)  # 8 actions (0-7)
    
    def __init__(
        self, 
        num_envs: int = 1,
        max_steps: int = 1000,
        buf: Optional[np.ndarray] = None,
        seed: int = 0,
    ):
        """
        Initialize the ARC Ocean environment.
        
        Args:
            num_envs: Number of parallel environments
            max_steps: Maximum steps per episode
            buf: Optional pre-allocated buffer (for PufferLib)
            seed: Random seed
        """
        self.num_envs = num_envs
        self.num_agents = num_envs  # For PufferLib compatibility
        self.max_steps = max_steps
        self.seed = seed
        
        if not HAS_C_BACKEND:
            raise RuntimeError("C backend not available. Build with: python setup.py build_ext --inplace")
        
        # Create vectorized environments
        self._env_ptr = arcengine_c.create_envs(num_envs)
        
        # Setup spaces for vectorized interface
        self.observation_space = gymnasium.spaces.Box(
            low=-1, high=15, shape=(num_envs, 64, 64), dtype=np.int8
        )
        self.action_space = gymnasium.spaces.MultiDiscrete([8] * num_envs)
        
        # Allocate buffers (or use provided)
        if buf is not None:
            self._observations = buf[:num_envs * 64 * 64].reshape(num_envs, 64, 64)
        else:
            self._observations = np.zeros((num_envs, 64, 64), dtype=np.int8)
        
        self._rewards = np.zeros(num_envs, dtype=np.float32)
        self._terminals = np.zeros(num_envs, dtype=bool)
        self._truncateds = np.zeros(num_envs, dtype=bool)
        
    def __del__(self):
        """Cleanup C resources."""
        if hasattr(self, '_env_ptr') and self._env_ptr is not None:
            arcengine_c.free_envs(self._env_ptr)
    
    def reset(self, seed: Optional[int] = None) -> Tuple[np.ndarray, List[Dict]]:
        """
        Reset all environments.
        
        Args:
            seed: Optional random seed
            
        Returns:
            observations: Shape (num_envs, 64, 64)
            infos: List of info dicts
        """
        if seed is not None:
            self.seed = seed
        
        seeds = np.arange(self.seed, self.seed + self.num_envs, dtype=np.int32)
        obs = arcengine_c.reset(self._env_ptr, seeds)
        
        self._observations[:] = obs
        self._rewards[:] = 0
        self._terminals[:] = False
        self._truncateds[:] = False
        
        infos = [{}] * self.num_envs
        return self._observations, infos
    
    def step(self, actions: np.ndarray) -> Tuple[np.ndarray, np.ndarray, np.ndarray, np.ndarray, List[Dict]]:
        """
        Step all environments.
        
        Args:
            actions: Shape (num_envs,) with action indices 0-7
            
        Returns:
            observations: Shape (num_envs, 64, 64)
            rewards: Shape (num_envs,)
            terminals: Shape (num_envs,)
            truncateds: Shape (num_envs,)
            infos: List of info dicts
        """
        actions = np.asarray(actions, dtype=np.int32)
        
        # For ACTION_6 (complex action), we'd need x,y coordinates
        # For now, default to no coordinates (simple actions)
        obs, rewards, terminals, truncateds = arcengine_c.step(self._env_ptr, actions)
        
        self._observations[:] = obs
        self._rewards[:] = rewards
        self._terminals[:] = terminals.astype(bool)
        self._truncateds[:] = truncateds.astype(bool)
        
        infos = [{}] * self.num_envs
        return self._observations, self._rewards, self._terminals, self._truncateds, infos
    
    def close(self):
        """Close environments and free resources."""
        if hasattr(self, '_env_ptr') and self._env_ptr is not None:
            arcengine_c.free_envs(self._env_ptr)
            self._env_ptr = None
    
    @property
    def observations(self) -> np.ndarray:
        """Get current observations (for PufferLib)."""
        return self._observations
    
    @property
    def rewards(self) -> np.ndarray:
        """Get current rewards (for PufferLib)."""
        return self._rewards
    
    @property
    def terminals(self) -> np.ndarray:
        """Get terminal flags (for PufferLib)."""
        return self._terminals
    
    @property
    def truncations(self) -> np.ndarray:
        """Get truncation flags (for PufferLib)."""
        return self._truncateds


# PufferLib-compatible make function
def make(num_envs: int = 1, **kwargs) -> ArcOceanEnv:
    """Create ARC Ocean environment."""
    return ArcOceanEnv(num_envs=num_envs, **kwargs)


# Benchmark function
def benchmark(num_envs: int = 16, num_steps: int = 10000):
    """
    Benchmark the C arcengine performance.
    
    Args:
        num_envs: Number of parallel environments
        num_steps: Number of steps to run
        
    Returns:
        dict: Benchmark results
    """
    import time
    
    print(f"Benchmarking with {num_envs} environments, {num_steps} steps...")
    
    env = ArcOceanEnv(num_envs=num_envs)
    env.reset()
    
    # Random actions
    rng = np.random.default_rng(42)
    
    start = time.perf_counter()
    
    for _ in range(num_steps):
        actions = rng.integers(1, 6, size=num_envs, dtype=np.int32)  # Actions 1-5 (simple)
        env.step(actions)
    
    elapsed = time.perf_counter() - start
    
    total_steps = num_envs * num_steps
    steps_per_sec = total_steps / elapsed
    
    env.close()
    
    results = {
        "num_envs": num_envs,
        "num_steps": num_steps,
        "total_steps": total_steps,
        "elapsed_sec": elapsed,
        "steps_per_sec": steps_per_sec,
        "steps_per_sec_per_env": steps_per_sec / num_envs,
    }
    
    print(f"Total steps: {total_steps:,}")
    print(f"Elapsed: {elapsed:.2f}s")
    print(f"Steps/sec: {steps_per_sec:,.0f}")
    print(f"Steps/sec/env: {steps_per_sec/num_envs:,.0f}")
    
    return results


if __name__ == "__main__":
    # Run benchmark if executed directly
    benchmark(num_envs=16, num_steps=10000)
