#!/usr/bin/env python3
"""
Test script for the C game implementations.
Verifies that ls20, ft09, and vc33 games can be loaded and run.
"""

import numpy as np
import arcengine_c as arc

def test_game(game_id: str) -> bool:
    """Test a specific game."""
    print(f"\n{'='*60}")
    print(f"Testing game: {game_id}")
    print(f"{'='*60}")
    
    try:
        # Create environment with game
        envs = arc.create_envs(1, game_id=game_id)
        print(f"[PASS] Created environment for {game_id}")
        
        # Reset
        obs = arc.reset(envs)
        print(f"[PASS] Reset environment, obs shape: {obs.shape}")
        
        # Verify observation is not all zeros
        unique_values = np.unique(obs)
        print(f"[INFO] Unique pixel values: {unique_values[:10]}...")
        
        if len(unique_values) > 1:
            print(f"[PASS] Observation contains multiple values (not blank)")
        else:
            print(f"[WARN] Observation might be blank (only one value)")
        
        # Run a few steps with different actions
        actions = [1, 2, 3, 4]  # Movement actions
        if game_id in ["ft09", "vc33"]:
            actions = [6]  # Click action
        
        for action in actions[:4]:
            if action == 6:
                # Click action needs x, y coordinates
                obs, rewards, terminals, truncateds = arc.step(
                    envs, 
                    np.array([action], dtype=np.int32),
                    np.array([32], dtype=np.int32),  # x
                    np.array([32], dtype=np.int32)   # y
                )
            else:
                obs, rewards, terminals, truncateds = arc.step(
                    envs,
                    np.array([action], dtype=np.int32)
                )
            
            print(f"[PASS] Step with action {action}: reward={rewards[0]:.2f}, "
                  f"terminal={terminals[0]}, truncated={truncateds[0]}")
        
        # Check that observations change (game is actually running)
        obs1 = arc.reset(envs)
        arc.step(envs, np.array([1], dtype=np.int32))
        obs2, _, _, _ = arc.step(envs, np.array([2], dtype=np.int32))
        
        if not np.array_equal(obs1, obs2):
            print(f"[PASS] Observations change between steps")
        else:
            print(f"[WARN] Observations unchanged (may be blocked or at edge)")
        
        # Clean up
        arc.free_envs(envs)
        print(f"[PASS] Freed environment")
        
        return True
        
    except Exception as e:
        print(f"[FAIL] Error: {e}")
        import traceback
        traceback.print_exc()
        return False


def test_vectorized_envs():
    """Test creating multiple environments."""
    print(f"\n{'='*60}")
    print("Testing vectorized environments")
    print(f"{'='*60}")
    
    try:
        # Create multiple environments
        num_envs = 4
        envs = arc.create_envs(num_envs, game_id="ls20")
        print(f"[PASS] Created {num_envs} environments")
        
        # Reset all
        obs = arc.reset(envs)
        print(f"[PASS] Reset all, obs shape: {obs.shape}")
        assert obs.shape == (num_envs, 64, 64), f"Wrong shape: {obs.shape}"
        
        # Step all
        actions = np.array([1, 2, 3, 4], dtype=np.int32)
        obs, rewards, terminals, truncateds = arc.step(envs, actions)
        print(f"[PASS] Stepped all environments")
        print(f"       Rewards: {rewards}")
        print(f"       Terminals: {terminals}")
        
        arc.free_envs(envs)
        print(f"[PASS] Vectorized test passed")
        return True
        
    except Exception as e:
        print(f"[FAIL] Error: {e}")
        import traceback
        traceback.print_exc()
        return False


def visualize_game(game_id: str):
    """Visualize initial state of a game."""
    print(f"\n{'='*60}")
    print(f"Visualizing: {game_id}")
    print(f"{'='*60}")
    
    envs = arc.create_envs(1, game_id=game_id)
    obs = arc.reset(envs)
    
    # Color map for ASCII visualization
    colors = " 0123456789ABCDEF"
    
    # Print top portion of the frame
    frame = obs[0]
    print("\nInitial frame (top 32 rows, sampled):")
    for y in range(0, 32, 2):
        row = ""
        for x in range(0, 64, 2):
            val = frame[y, x]
            if val < 0:
                row += "."
            elif val < len(colors):
                row += colors[val]
            else:
                row += "?"
        print(row)
    
    arc.free_envs(envs)


def main():
    print("=" * 60)
    print("ARC-AGI C Game Implementation Tests")
    print("=" * 60)
    
    # Test each game
    results = {}
    for game_id in ["ls20", "ft09", "vc33"]:
        results[game_id] = test_game(game_id)
    
    # Test vectorized environments
    results["vectorized"] = test_vectorized_envs()
    
    # Visualize each game
    for game_id in ["ls20", "ft09", "vc33"]:
        visualize_game(game_id)
    
    # Summary
    print(f"\n{'='*60}")
    print("Test Summary")
    print(f"{'='*60}")
    
    all_passed = True
    for name, passed in results.items():
        status = "PASS" if passed else "FAIL"
        print(f"  {name}: {status}")
        if not passed:
            all_passed = False
    
    print(f"\n{'='*60}")
    if all_passed:
        print("All tests PASSED!")
    else:
        print("Some tests FAILED!")
    print(f"{'='*60}")
    
    return 0 if all_passed else 1


if __name__ == "__main__":
    exit(main())
