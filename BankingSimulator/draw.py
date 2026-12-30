"""
skribbl.io autodraw bot

Setup (VS Code terminal):
    py -m pip install playwright ddgs opencv-python numpy requests
    py -m playwright install chromium

Run:
    py skribbl_autodraw.py <invite link>
Or run without a link and paste it when asked. Ctrl+C to stop.
"""

import sys
import time

import cv2
import numpy as np
import requests
from ddgs import DDGS
from playwright.sync_api import sync_playwright

URL = "https://skribbl.io"
NAME = "Vatssal"
CANVAS = "#game-canvas canvas"
WORD_CHOICES = "#game-canvas .words .word"
MAX_DRAW_SECONDS = 100
MAX_STROKES = 100


def current_word(page):
    """Return the word only when it's our turn to draw, else None."""
    desc = page.locator("#game-word .description")
    word = page.locator("#game-word .word")
    if not desc.is_visible() or "draw" not in desc.inner_text().lower():
        return None
    text = word.inner_text().strip()
    return text if text and "_" not in text else None


def pick_word(page):
    """Click the shortest offered word (usually the easiest)."""
    choices = [c for c in page.locator(WORD_CHOICES).all() if c.is_visible()]
    if not choices:
        return None
    choice = min(choices, key=lambda c: len(c.inner_text()))
    word = choice.inner_text().strip()
    choice.click()
    return word


def state(page):
    """What the bot can see right now, for debugging."""
    def texts(selector):
        return [t.strip() for t in page.locator(selector).all_inner_texts()]
    return (f"url={page.url} desc={texts('#game-word .description')} "
            f"word={texts('#game-word .word')} choices={texts(WORD_CHOICES)}")


def fetch_image(word):
    results = DDGS().images(f"{word} simple outline drawing clipart", max_results=8)
    for r in results:
        try:
            res = requests.get(r["image"], timeout=4, headers={"User-Agent": "Mozilla/5.0"})
            data = np.frombuffer(res.content, np.uint8)
            img = cv2.imdecode(data, cv2.IMREAD_UNCHANGED)
            if img is None:
                continue
            if img.ndim == 3 and img.shape[2] == 4:  # transparent -> white
                alpha = img[:, :, 3:] / 255.0
                img = (img[:, :, :3] * alpha + 255 * (1 - alpha)).astype(np.uint8)
            if img.ndim == 3:
                img = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
            return img
        except Exception:
            continue
    return None


def to_strokes(img):
    """Turn an image into a list of polylines on a 400x300 grid."""
    h, w = img.shape
    scale = min(380 / w, 280 / h)
    img = cv2.resize(img, (max(1, int(w * scale)), max(1, int(h * scale))))
    edges = cv2.Canny(cv2.GaussianBlur(img, (3, 3), 0), 60, 160)
    edges = cv2.dilate(edges, np.ones((2, 2), np.uint8))
    contours, _ = cv2.findContours(edges, cv2.RETR_LIST, cv2.CHAIN_APPROX_SIMPLE)
    contours = sorted(contours, key=lambda c: cv2.arcLength(c, False), reverse=True)

    off_x = (400 - img.shape[1]) / 2
    off_y = (300 - img.shape[0]) / 2
    strokes = []
    for c in contours[:MAX_STROKES]:
        if cv2.arcLength(c, False) < 8:
            continue
        pts = cv2.approxPolyDP(c, 1.2, True).reshape(-1, 2)
        line = [(x + off_x, y + off_y) for x, y in pts]
        strokes.append(line + line[:1])
    return strokes


def draw(page, strokes):
    box = page.locator(CANVAS).bounding_box()
    if not box:
        print("Canvas not found.")
        return
    print(f"Drawing {len(strokes)} strokes")
    sx, sy = box["width"] / 400, box["height"] / 300
    start = time.time()

    for line in strokes:
        if time.time() - start > MAX_DRAW_SECONDS:
            return
        page.mouse.move(box["x"] + line[0][0] * sx, box["y"] + line[0][1] * sy)
        page.mouse.down()
        for x, y in line[1:]:
            page.mouse.move(box["x"] + x * sx, box["y"] + y * sy, steps=2)
            page.wait_for_timeout(5)
        page.mouse.up()


def join(page, link):
    """Open the invite link, enter a name and press Play."""
    page.goto(link, wait_until="load")
    page.wait_for_timeout(3000)  # let the game read the room code
    print(f"Joining: {page.url}")
    page.locator("input.input-name").fill(NAME)
    page.locator("button.button-play").click()


def main():
    link = sys.argv[1] if len(sys.argv) > 1 else input("Invite link (blank = home page): ")
    link = link.strip().strip("\"'")
    if not link:
        link = URL
    elif "?" not in link:  # bare room code
        link = f"{URL}/?{link}"
    else:
        link = f"{URL}/?{link.split('?', 1)[1]}"
    print(f"Room link: {link}")
    with sync_playwright() as p:
        try:
            browser = p.chromium.launch(headless=False)
        except Exception:
            browser = p.chromium.launch(headless=False, channel="chrome")
        page = browser.new_page(viewport={"width": 1400, "height": 900})
        if link == URL:
            page.goto(URL)
        else:
            try:
                join(page, link)
            except Exception as e:
                print(f"Auto-join failed, press Play yourself: {e}")
        page.set_default_timeout(3000)
        print("The bot takes over on your turn.")
        last_state = None
        last_word = None

        while not page.is_closed():
            try:
                now = state(page)
                if now != last_state:
                    last_state = now
                    print(now)
                picked = pick_word(page)
                word = picked or current_word(page)
                if word and (picked or word != last_word):
                    last_word = word
                    print(f"Word: {word}")
                    page.wait_for_timeout(1500)  # let the word overlay close
                    img = fetch_image(word)
                    if img is None:
                        print("No image found.")
                    else:
                        draw(page, to_strokes(img))
                page.wait_for_timeout(500)
            except KeyboardInterrupt:
                break
            except Exception as e:
                print(f"Error: {e}")
                time.sleep(1)


if __name__ == "__main__":
    main()