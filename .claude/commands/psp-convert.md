Convert a raw AI-generated image in `assets/raw/` to a PSP-ready PNG using `scripts/psp_convert.py`.

The user will describe what they want to convert. You should:

1. List the files in `assets/raw/` to find the right input image.
2. Confirm the target `--size` (WxH) and `--name` with the user if not obvious from context.
3. Run the script:
   ```
   python3 scripts/psp_convert.py assets/raw/<file> --size <W>x<H> --name <name> [--alpha] [--pot] [--defring] [--output-c]
   ```
   - Use `--alpha` for sprites (transparent background needed)
   - Use `--pot` for in-game textures (PSP hardware requires power-of-two)
   - Use `--defring` for sprites — always pair with `--alpha` to remove residual green fringing at edges
   - Use `--output-c` for in-game sprites that get baked into the EBOOT as a C array
   - Omit `--alpha`, `--pot`, `--defring`, `--output-c` for flat backgrounds (ICON0, PIC1, etc.)
4. Confirm the output path and size to the user.

$ARGUMENTS
