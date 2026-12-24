"""Minimal desktop control helper: find/activate a window, screenshot, click, type, keys."""
import ctypes
import sys
import time

user32 = ctypes.windll.user32
kernel32 = ctypes.windll.kernel32

EnumWindowsProc = ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_void_p)


def find_windows(substr):
    found = []

    def cb(hwnd, _):
        if not user32.IsWindowVisible(hwnd):
            return True
        buf = ctypes.create_unicode_buffer(512)
        user32.GetWindowTextW(hwnd, buf, 512)
        title = buf.value
        if substr.lower() in title.lower():
            rect = ctypes.c_long * 4
            r = rect()
            user32.GetWindowRect(hwnd, ctypes.byref(r))
            found.append((hwnd, title, (r[0], r[1], r[2], r[3])))
        return True

    user32.EnumWindows(EnumWindowsProc(cb), 0)
    return found


def activate(hwnd):
    user32.ShowWindow(hwnd, 9)  # SW_RESTORE
    # SetForegroundWindow often needs the AttachThreadInput trick when called from a background process.
    fg = user32.GetForegroundWindow()
    cur = kernel32.GetCurrentThreadId()
    fg_tid = user32.GetWindowThreadProcessId(fg, None)
    attached = user32.AttachThreadInput(cur, fg_tid, True)
    try:
        user32.BringWindowToTop(hwnd)
        user32.SetForegroundWindow(hwnd)
        user32.SetActiveWindow(hwnd)
    finally:
        if attached:
            user32.AttachThreadInput(cur, fg_tid, False)
    time.sleep(0.6)


def screenshot(path):
    from PIL import ImageGrab
    img = ImageGrab.grab(all_screens=True)
    img.save(path)
    return img.size


def click(x, y):
    user32.SetCursorPos(int(x), int(y))
    time.sleep(0.15)
    user32.mouse_event(0x0002, 0, 0, 0, 0)  # LEFTDOWN
    time.sleep(0.08)
    user32.mouse_event(0x0004, 0, 0, 0, 0)  # LEFTUP
    time.sleep(0.3)


def set_clipboard_text(text):
    GMEM_MOVEABLE = 0x0002
    CF_UNICODETEXT = 13
    kernel32.GlobalAlloc.restype = ctypes.c_void_p
    kernel32.GlobalAlloc.argtypes = [ctypes.c_uint, ctypes.c_size_t]
    kernel32.GlobalLock.restype = ctypes.c_void_p
    kernel32.GlobalLock.argtypes = [ctypes.c_void_p]
    kernel32.GlobalUnlock.argtypes = [ctypes.c_void_p]
    kernel32.GlobalUnlock.restype = ctypes.c_bool
    user32.SetClipboardData.restype = ctypes.c_void_p
    user32.SetClipboardData.argtypes = [ctypes.c_uint, ctypes.c_void_p]
    buf = ctypes.create_unicode_buffer(text + "\0")
    size = ctypes.sizeof(buf)
    h = kernel32.GlobalAlloc(GMEM_MOVEABLE, size)
    ptr = kernel32.GlobalLock(h)
    ctypes.memmove(ptr, buf, size)
    kernel32.GlobalUnlock(h)
    if not user32.OpenClipboard(None):
        raise RuntimeError("OpenClipboard failed")
    user32.EmptyClipboard()
    user32.SetClipboardData(CF_UNICODETEXT, h)
    user32.CloseClipboard()


def paste_combo():
    user32.keybd_event(0x11, 0, 0, 0)
    user32.keybd_event(0x56, 0, 0, 0)
    time.sleep(0.05)
    user32.keybd_event(0x56, 0, 2, 0)
    user32.keybd_event(0x11, 0, 2, 0)
    time.sleep(0.4)


def main():
    cmd = sys.argv[1]
    if cmd == "windows":
        for hwnd, title, rect in find_windows(sys.argv[2] if len(sys.argv) > 2 else "gemini"):
            print(hwnd, repr(title), rect)
    elif cmd == "activate":
        wins = find_windows(sys.argv[2])
        if not wins:
            print("NOT FOUND", sys.argv[2]); sys.exit(1)
        # exact title match wins, else largest window area
        exact = [w for w in wins if w[1].strip().lower() == sys.argv[2].strip().lower()]
        pool = exact or wins
        hwnd, title, rect = max(pool, key=lambda w: (w[2][2] - w[2][0]) * (w[2][3] - w[2][1]))
        activate(hwnd)
        print("activated", hwnd, repr(title), rect)
    elif cmd == "shot":
        size = screenshot(sys.argv[2])
        print("saved", sys.argv[2], size)
    elif cmd == "shotwin":
        # Capture only the given window, and only when it is the foreground window (never grab
        # the user's other windows if they switched away while we were waiting).
        wins = find_windows(sys.argv[2])
        if not wins:
            print("NOT FOUND", sys.argv[2]); sys.exit(1)
        hwnd, title, rect = max(wins, key=lambda w: (w[2][2] - w[2][0]) * (w[2][3] - w[2][1]))
        fg = user32.GetForegroundWindow()
        if fg != hwnd:
            print("NOT_FOREGROUND", hwnd, fg); sys.exit(2)
        from PIL import ImageGrab
        img = ImageGrab.grab(bbox=rect, all_screens=True)
        img.save(sys.argv[3])
        print("saved", sys.argv[3], img.size, rect)
    elif cmd == "hold":
        vk = {"enter": 0x0D, "esc": 0x1B, "tab": 0x09, "space": 0x20, "backspace": 0x08, "grave": 0xC0, "up": 0x26, "down": 0x28, "left": 0x25, "right": 0x27}
        key = sys.argv[2].lower()
        code = vk.get(key, ord(key.upper()) if len(key) == 1 else None)
        if code is None:
            print("unknown key", key); sys.exit(1)
        ms = int(sys.argv[3]) if len(sys.argv) > 3 else 300
        user32.keybd_event(code, 0, 0, 0)
        time.sleep(ms / 1000.0)
        user32.keybd_event(code, 0, 2, 0)
        print("held", key, ms, "ms")
    elif cmd == "moverel":
        dx, dy = int(float(sys.argv[2])), int(float(sys.argv[3]))
        user32.mouse_event(0x0001, dx, dy, 0, 0)  # MOUSEEVENTF_MOVE
        time.sleep(0.15)
        print("moved", dx, dy)
    elif cmd == "click":
        click(float(sys.argv[2]), float(sys.argv[3]))
        print("clicked", sys.argv[2], sys.argv[3])
    elif cmd == "rclick":
        x, y = int(float(sys.argv[2])), int(float(sys.argv[3]))
        user32.SetCursorPos(x, y)
        time.sleep(0.15)
        user32.mouse_event(0x0008, 0, 0, 0, 0)  # RIGHTDOWN
        time.sleep(0.08)
        user32.mouse_event(0x0010, 0, 0, 0, 0)  # RIGHTUP
        time.sleep(0.4)
        print("rclicked", x, y)
    elif cmd == "key":
        # e.g. key ctrl+v  /  key enter  /  key esc
        combo = sys.argv[2].lower()
        vk = {"enter": 0x0D, "esc": 0x1B, "tab": 0x09, "space": 0x20, "backspace": 0x08, "grave": 0xC0, "up": 0x26, "down": 0x28, "left": 0x25, "right": 0x27}
        mods = {"ctrl": 0x11, "alt": 0x12, "shift": 0x10, "win": 0x5B}
        parts = combo.split("+")
        down = []
        for p in parts[:-1]:
            user32.keybd_event(mods[p], 0, 0, 0); down.append(mods[p])
        last = parts[-1]
        code = vk.get(last, ord(last.upper()) if len(last) == 1 else None)
        if code is None:
            print("unknown key", last); sys.exit(1)
        user32.keybd_event(code, 0, 0, 0)
        time.sleep(0.05)
        user32.keybd_event(code, 0, 2, 0)  # KEYUP
        for m in reversed(down):
            user32.keybd_event(m, 0, 2, 0)
        time.sleep(0.3)
        print("key sent", combo)
    elif cmd == "paste":
        # text comes from a file (avoids shell quoting issues with long prompts)
        with open(sys.argv[2], encoding="utf-8") as f:
            text = f.read()
        set_clipboard_text(text)
        time.sleep(0.4)
        paste_combo()
        time.sleep(0.1)
        print("pasted", len(text), "chars")


if __name__ == "__main__":
    main()
