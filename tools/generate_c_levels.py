"""
Auto-generate C level data from Python game files.
Outputs complete level creation functions for all games.
"""

import sys
import os
import re
import ast
import numpy as np

# Add the toolkit to path
sys.path.insert(0, r"C:\Users\RockinRain\Documents\arc-agi-3-toolkit")

def extract_sprite_data(game_module):
    """Extract all sprite definitions from a game module."""
    sprites = {}
    for name, sprite in game_module.sprites.items():
        pixels = np.array(sprite.pixels)
        sprites[name] = {
            'pixels': pixels.tolist(),
            'width': pixels.shape[1] if len(pixels.shape) > 1 else 1,
            'height': pixels.shape[0],
            'name': sprite.name,
            'visible': sprite.is_visible,
            'collidable': sprite.is_collidable,
            'tags': list(sprite.tags) if sprite.tags else [],
            'layer': sprite.layer,
        }
    return sprites

def extract_level_data(game_module):
    """Extract all level definitions from a game module."""
    levels_data = []
    for level in game_module.levels:
        level_info = {
            'name': level.name,
            'grid_width': level.grid_size[0],
            'grid_height': level.grid_size[1],
            'data': level._data if hasattr(level, '_data') else {},
            'sprites': []
        }
        
        for sprite in level._sprites:
            sprite_info = {
                'name': sprite.name,
                'x': sprite.x,
                'y': sprite.y,
                'rotation': sprite.rotation,
                'scale': sprite.scale,
                'layer': sprite.layer,
                'visible': sprite.is_visible,
                'collidable': sprite.is_collidable,
                'tags': list(sprite.tags) if sprite.tags else [],
            }
            level_info['sprites'].append(sprite_info)
        
        levels_data.append(level_info)
    return levels_data

def pixels_to_c_array(pixels, name):
    """Convert pixel array to C static array."""
    flat = []
    for row in pixels:
        if isinstance(row, list):
            flat.extend(row)
        else:
            flat.append(row)
    
    # Format as C array
    lines = [f"static const int8_t {name}[] = {{"]
    for i in range(0, len(flat), 16):
        chunk = flat[i:i+16]
        lines.append("    " + ", ".join(str(x) for x in chunk) + ",")
    lines.append("};")
    return "\n".join(lines)

def generate_sprite_defs(sprites, game_prefix):
    """Generate C sprite pixel data definitions."""
    output = []
    output.append(f"/* {game_prefix.upper()} Sprite Pixel Data */\n")
    
    for name, sprite in sprites.items():
        c_name = f"SPRITE_{game_prefix.upper()}_{name.upper()}"
        output.append(f"/* {name} ({sprite['width']}x{sprite['height']}) */")
        output.append(pixels_to_c_array(sprite['pixels'], c_name))
        output.append(f"#define {c_name}_W {sprite['width']}")
        output.append(f"#define {c_name}_H {sprite['height']}")
        output.append("")
    
    return "\n".join(output)

def generate_level_func(level_data, level_idx, game_prefix, sprites_info):
    """Generate C function to create a level."""
    output = []
    output.append(f"static void {game_prefix}_create_level_{level_idx + 1}(Level* level) {{")
    output.append("    level_init(level);")
    output.append(f"    level->grid_width = {level_data['grid_width']};")
    output.append(f"    level->grid_height = {level_data['grid_height']};")
    output.append(f'    strncpy(level->name, "{level_data["name"]}", ARC_NAME_LEN - 1);')
    output.append("")
    output.append("    Sprite sprite;")
    output.append("")
    
    for sprite in level_data['sprites']:
        sname = sprite['name']
        c_sprite = f"SPRITE_{game_prefix.upper()}_{sname.upper()}"
        
        # Get sprite dimensions from sprites_info
        if sname in sprites_info:
            w = sprites_info[sname]['width']
            h = sprites_info[sname]['height']
            tags = sprites_info[sname]['tags']
        else:
            w, h = 1, 1
            tags = []
        
        output.append(f"    /* {sname} at ({sprite['x']}, {sprite['y']}) */")
        output.append(f"    create_sprite_from_data(&sprite, {c_sprite}, {w}, {h}, \"{sname}\");")
        
        for tag in tags:
            output.append(f'    sprite_add_tag(&sprite, "{tag}");')
        
        output.append(f"    sprite_set_position(&sprite, {sprite['x']}, {sprite['y']});")
        
        if sprite['rotation'] != 0:
            output.append(f"    sprite_set_rotation(&sprite, {sprite['rotation']});")
        if sprite['scale'] != 1:
            output.append(f"    sprite_set_scale(&sprite, {sprite['scale']});")
        if sprite['layer'] != 0:
            output.append(f"    sprite_set_layer(&sprite, {sprite['layer']});")
        if not sprite['visible']:
            output.append(f"    sprite_set_interaction(&sprite, INTERACTION_INVISIBLE);")
        
        output.append("    level_add_sprite(level, &sprite);")
        output.append("")
    
    output.append("}")
    return "\n".join(output)

def generate_game_c(game_id, game_path):
    """Generate complete C code for a game."""
    # Import the game module
    import importlib.util
    spec = importlib.util.spec_from_file_location(game_id, game_path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    
    sprites = extract_sprite_data(module)
    levels = extract_level_data(module)
    
    output = []
    output.append(f"/* AUTO-GENERATED {game_id.upper()} LEVEL DATA */")
    output.append(f"/* Source: {game_path} */")
    output.append(f"/* Levels: {len(levels)} */")
    output.append(f"/* Sprites: {len(sprites)} */")
    output.append("")
    
    # Sprite pixel data
    output.append(generate_sprite_defs(sprites, game_id))
    output.append("")
    
    # Level creation functions
    for i, level in enumerate(levels):
        output.append(f"/* Level {i+1}: {level['name']} - {len(level['sprites'])} sprites */")
        output.append(generate_level_func(level, i, game_id, sprites))
        output.append("")
    
    # Init function that adds all levels
    output.append(f"static void {game_id}_init_all_levels(ARCGame* game) {{")
    output.append("    Level* level = (Level*)malloc(sizeof(Level));")
    output.append("    if (!level) return;")
    output.append("")
    for i in range(len(levels)):
        output.append(f"    {game_id}_create_level_{i+1}(level);")
        output.append("    game_add_level(game, level);")
        output.append("")
    output.append("    free(level);")
    output.append("}")
    
    return "\n".join(output)

def main():
    games = {
        'ls20': r"C:\Users\RockinRain\Documents\arc-agi-3-toolkit\environment_files\ls20\cb3b57cc\ls20.py",
        'ft09': r"C:\Users\RockinRain\Documents\arc-agi-3-toolkit\environment_files\ft09\9ab2447a\ft09.py",
        'vc33': r"C:\Users\RockinRain\Documents\arc-agi-3-toolkit\environment_files\vc33\9851e02b\vc33.py",
    }
    
    output_dir = r"C:\Users\RockinRain\Documents\arc-agi-3-toolkit\ocean\games"
    os.makedirs(output_dir, exist_ok=True)
    
    for game_id, game_path in games.items():
        print(f"Generating {game_id}...")
        try:
            c_code = generate_game_c(game_id, game_path)
            output_path = os.path.join(output_dir, f"{game_id}_levels.c")
            with open(output_path, 'w') as f:
                f.write(c_code)
            print(f"  -> {output_path}")
        except Exception as e:
            print(f"  ERROR: {e}")
            import traceback
            traceback.print_exc()

if __name__ == "__main__":
    main()
