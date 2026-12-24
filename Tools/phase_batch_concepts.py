import os, sys, time
sys.path.insert(0, r"C:\Users\inos8\AppData\Local\Temp\opencode")
from desktop_ctl import find_windows, activate, click, screenshot, set_clipboard_text, paste_combo, user32

SHOT_DIR = r"C:\Users\inos8\AppData\Local\Temp\opencode\batch_concepts"
os.makedirs(SHOT_DIR, exist_ok=True)
DEST_DIR = r"C:\Dev\FPS_Unreal\AssetsGenerated\Ship\References"
os.makedirs(DEST_DIR, exist_ok=True)

ITEMS = [
    ("ref_exterior_battle.webp",
     "Grounded historical 16th-century merchant galleon ship after a brutal naval battle, three-quarter side view, splintered wooden hull with cannonball holes and scorch marks, snapped broken mainmast and torn hanging rigging, shredded canvas sails, single wooden rowboat lashed to the main deck, heavy weathered oak planking, tarnished brass fittings, muted earthy color palette, realistic game environment concept art, Kingdom Come Deliverance aesthetic, overcast lighting, hyper-detailed wood grain and battle damage, wide horizontal 16:9 composition"),
    ("ref_cutaway_decks.webp",
     "Architectural cutaway cross-section side view of a 16th-century 3-deck merchant galleon, grounded historical realism. Top weather deck with broken masts, helm, and one lifeboat; captain's stern cabin with heavy hinged wooden door and leaded glass windows. Middle gun deck with 18 bronze cannons on wooden carriages, officer quarters, brick galley kitchen with iron cauldron, and crew hammocks. Bottom dark cargo hold with wooden crates, barrels, and iron-barred slave quarters. Gritty realistic style, clean blueprint layout on neutral dark background, orthographic side elevation, wide horizontal 16:9 composition"),
    ("ref_gundeck_interior.webp",
     "Interior game environment concept art of a 16th-century galleon gun deck, low-ceilinged dark oak beams, 9 bronze cannons along each side behind open gunports, thick hemp recoil ropes, brick-built ship galley kitchen with copper pots and hanging salted meat, canvas hammocks slung between timber ribs, dim natural light shafts through gunports and smoky tallow lanterns, gritty historical realism, Kingdom Come Deliverance visual style, photorealistic materials, wide horizontal 16:9 composition"),
    ("ref_hold_pen_cargo.webp",
     "Grounded historical 16th century galleon lower hold concept art, timber-barred prisoner pen with iron shackles and straw pallets on one side, stacked cargo crates and water barrels on oak dunnage on the other, heavy curved hull ribs, single oil lantern, Kingdom Come Deliverance realism, wide horizontal 16:9 composition"),
    ("ref_captain_cabin_door.webp",
     "16th century ship captain cabin interior, heavy oak planked door slightly ajar on wrought iron strap hinges, high threshold coaming, chart table, leaded stern windows, Kingdom Come Deliverance grounded realism, eye level view, no fantasy, wide horizontal 16:9 composition"),
    ("ref_cannon_technical.webp",
     "Technical 3D reference sheet of 16th century naval cannon on wooden truck carriage, front side and top orthographic views, iron trunnion straps, breech ring, coiled hemp recoil ropes, weathered dark bronze and oak, clean neutral studio background, wide horizontal 16:9 composition"),
]

def gemini_rect():
    wins = [w for w in find_windows("gemini") if w[1].strip().lower() == "gemini"]
    assert wins, "Gemini window not found"
    activate(wins[0][0]); time.sleep(0.5)
    wins = [w for w in find_windows("gemini") if w[1].strip().lower() == "gemini"]
    return wins[0][2]

def key(vk):
    user32.keybd_event(vk, 0, 0, 0); time.sleep(0.05); user32.keybd_event(vk, 0, 2, 0); time.sleep(0.3)

def enable_image_mode(rect):
    L, T, R, B = rect
    cx = (L + R) // 2
    click(cx - 265, B - 90)
    time.sleep(0.9)
    click(L + 0.401 * (R - L), T + 0.716 * (B - T))
    time.sleep(1.2)

results = []
image_mode = False
for i, (fname, prompt) in enumerate(ITEMS, 1):
    dest = os.path.join(DEST_DIR, fname)
    print(f"\n=== [{i}/6] {fname} === dest={dest}", flush=True)
    try:
        rect = gemini_rect()
        L, T, R, B = rect
        cx = (L + R) // 2
        print("rect", rect, "image_mode", image_mode, flush=True)
        if not image_mode:
            enable_image_mode(rect)
            image_mode = True
            rect = gemini_rect(); L, T, R, B = rect; cx = (L + R) // 2
            screenshot(os.path.join(SHOT_DIR, f"mode_on_{i}.png"))
        click(cx - 200, B - 185)
        time.sleep(0.4)
        set_clipboard_text(prompt)
        paste_combo()
        time.sleep(0.6)
        screenshot(os.path.join(SHOT_DIR, f"prompt_{i}.png"))
        key(0x0D)
        print("sent, waiting generation...", flush=True)
        time.sleep(34)
        screenshot(os.path.join(SHOT_DIR, f"gen_{i}.png"))
        rect = gemini_rect(); L, T, R, B = rect
        click(L + 0.725 * (R - L), T + 0.253 * (B - T))  # "..." on image -> viewer
        time.sleep(1.4)
        vx = L + 0.501 * (R - L); vy = T + 0.508 * (B - T)
        user32.SetCursorPos(int(vx), int(vy)); time.sleep(0.15)
        user32.mouse_event(0x0008, 0, 0, 0, 0); time.sleep(0.08); user32.mouse_event(0x0010, 0, 0, 0, 0)
        time.sleep(0.8)
        click(vx + 150, vy + 48)  # "Save image as..." in context menu
        time.sleep(1.5)
        screenshot(os.path.join(SHOT_DIR, f"dialog_{i}.png"))
        set_clipboard_text(dest)
        paste_combo()
        time.sleep(0.4)
        key(0x0D)
        time.sleep(2.0)
        ok = os.path.exists(dest)
        print(f"RESULT {fname}: exists={ok} size={os.path.getsize(dest) if ok else 0}", flush=True)
        results.append((fname, ok))
        key(0x1B)
        time.sleep(0.8)
    except Exception as e:
        print(f"ERROR {fname}: {type(e).__name__}: {e}", flush=True)
        results.append((fname, False))
        try:
            screenshot(os.path.join(SHOT_DIR, f"error_{i}.png"))
        except Exception:
            pass

print("\n=== SUMMARY ===")
for fname, ok in results:
    print(fname, "OK" if ok else "FAIL")
print("BATCH_DONE")
