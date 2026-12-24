#!/usr/bin/env python3
r"""Generate FPS concept art / textures with Google Gemini (Nano Banana).

IMPORTANT about quota (checked 2026-12-23 in this workspace):
- A Gemini subscription (gemini.google.com) does NOT grant API quota.
- Image models (gemini-nano-banana-3, gemini-3.1-flash-lite-image) returned
  "Free Tier limit: 0 ... per day" via the API key configured in OpenCode.
  Fix: in Google AI Studio enable billing for the project that owns the API key
  (https://aistudio.google.com/apikey -> create key; billing in Google Cloud Console),
  or use the AI Studio web UI in the browser after signing in.

Setup:
    pip install -U google-genai pillow
    # PowerShell (current session):
    $env:GEMINI_API_KEY = "<your AI Studio API key>"
    # ...or persist for your user:
    setx GEMINI_API_KEY "<your AI Studio API key>"

Usage:
    python Tools\gemini_assets.py                 # all prompts below
    python Tools\gemini_assets.py concept warehouse   # one prompt by key
    python Tools\gemini_assets.py --model gemini-3.1-flash-lite-image
"""
import argparse
import os
import sys
from pathlib import Path

PROMPTS = {
    "concept_warehouse": (
        "FPS first-person shooter game concept art, view from inside an abandoned industrial "
        "warehouse level in Unreal Engine, player holding a modern tactical rifle in lower right "
        "foreground, concrete pillars, crates, dramatic god rays through broken windows, dust "
        "particles, moody teal and orange lighting, photorealistic game environment concept, no text, no UI",
        "16:9",
    ),
    "texture_concrete": (
        "Seamless tileable PBR base color texture of worn weathered concrete wall, subtle stains "
        "and cracks, flat even lighting, top-down orthographic, no perspective, no objects, no text",
        "1:1",
    ),
    "texture_crate": (
        "Seamless tileable game texture of a weathered wooden military supply crate lid, planks, "
        "metal corner brackets, worn paint, flat even lighting, top-down orthographic, no perspective, no text",
        "1:1",
    ),
    "texture_floor": (
        "Seamless tileable PBR base color texture of dark industrial metal floor plates with rivets, "
        "scratches and oil stains, flat even lighting, top-down orthographic, no perspective, no text",
        "1:1",
    ),
    "poster": (
        "In-game propaganda poster artwork for a dystopian FPS, bold soldier silhouette, red black "
        "and off-white graphic poster style, screen-print texture, no readable text",
        "3:4",
    ),
}

def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("keys", nargs="*", help="prompt keys to generate (default: all). Available: " + ", ".join(PROMPTS))
    ap.add_argument("--model", default=os.environ.get("GEMINI_IMAGE_MODEL", "gemini-nano-banana-3"))
    ap.add_argument("--out", default=str(Path(__file__).resolve().parent.parent / "AssetsGenerated"))
    args = ap.parse_args()

    api_key = os.environ.get("GEMINI_API_KEY") or os.environ.get("GOOGLE_API_KEY")
    if not api_key:
        print(
            "ERROR: no API key. Set GEMINI_API_KEY (AI Studio -> API keys).\n"
            "A Gemini web subscription alone is not an API key/quota.",
            file=sys.stderr,
        )
        return 2

    try:
        from google import genai
        from google.genai import types
    except ImportError:
        print("ERROR: pip install -U google-genai pillow", file=sys.stderr)
        return 2

    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)
    client = genai.Client(api_key=api_key)

    keys = args.keys or list(PROMPTS)
    failures = 0
    for key in keys:
        if key not in PROMPTS:
            print(f"skip unknown prompt: {key}")
            failures += 1
            continue
        prompt, aspect = PROMPTS[key]
        print(f"[{key}] model={args.model} aspect={aspect} ...")
        try:
            resp = client.models.generate_content(
                model=args.model,
                contents=[prompt],
                config=types.GenerateContentConfig(
                    response_modalities=["IMAGE"],
                    image_config=types.ImageConfig(aspect_ratio=aspect),
                ),
            )
            saved = False
            for part in resp.parts or []:
                if getattr(part, "inline_data", None) is not None and part.inline_data.data:
                    path = out_dir / f"{key}.png"
                    path.write_bytes(part.inline_data.data)
                    print(f"  saved -> {path}")
                    saved = True
                elif getattr(part, "text", None):
                    print(f"  text: {part.text[:200]}")
            if not saved:
                failures += 1
                print("  ERROR: model returned no image (quota/billing?)")
        except Exception as e:  # quota errors land here; print verbatim for diagnosis
            failures += 1
            print(f"  ERROR: {type(e).__name__}: {e}")
    return 1 if failures else 0

if __name__ == "__main__":
    raise SystemExit(main())
