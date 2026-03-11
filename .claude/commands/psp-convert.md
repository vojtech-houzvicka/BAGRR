Convert a raw AI-generated image in `assets/raw/` to a PSP-ready PNG using `scripts/psp_convert.py`.

The user will describe what they want to convert. You should:

1. List the files in `assets/raw/` to find the right input image.
2. Confirm the target `--size` (WxH) and `--name` with the user if not obvious from context.
3. Run the script:
   ```
   python3 scripts/psp_convert.py assets/raw/<file> --size <W>x<H> --name <name> [--alpha] [--pot]
   ```
   - Use `--alpha` for sprites (transparent background needed)
   - Use `--pot` for in-game textures (PSP hardware requires power-of-two)
   - Omit both for flat backgrounds (ICON0, PIC1, etc.)
4. Confirm the output path and size to the user.

$ARGUMENTS
