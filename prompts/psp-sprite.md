# PSP Sprite Prompt — ChatGPT

Fill in the variables below, then paste the full prompt (everything under "PROMPT") into ChatGPT.
Set image output to **Square (1024×1024)** in ChatGPT settings before generating.

---

## Variables

DIMENSIONS: 32x32  ← target PSP size (script handles the downscale)
DESCRIPTION: <what the sprite is>
VIEW: top-down bird's eye  ← usually top-down for game sprites, change if needed
PALETTE: <main colors>  ← optional

---

## PROMPT

Generate a pixel art sprite with these exact technical constraints:

- Output size: 1024×1024 pixels
- Style: retro pixel art, 16-bit arcade aesthetic, chunky and readable
- Pixels: hard-edged, no anti-aliasing, no gradients, no blur, no soft shadows
- Background: solid pure #00FF00 green (hex: 00FF00) — the entire background, no exceptions
- The sprite must be centered in the canvas and fill roughly 80% of the frame
- Design for extreme downscale: the sprite must read clearly as a silhouette at 32×32 pixels

View: top-down bird's eye view, orthographic (no perspective distortion)

Subject: [paste DESCRIPTION here]
Color palette: [paste PALETTE here, or delete this line]

Do not add any watermarks, signatures, or text overlays.
Do not use soft lighting, glows, or lens effects.
Every pixel must be a deliberate solid color.
Strong contrast between the sprite and background regions.
