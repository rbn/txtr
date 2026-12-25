"""Run against make web output with Python Playwright and Chromium."""
import os
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from threading import Thread

from playwright.sync_api import expect, sync_playwright


def exercise(page, url):
    errors = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    page.goto(url)
    rows = page.locator(".xterm-rows > div")
    first = rows.nth(1)
    status = rows.nth(6)
    press = page.keyboard.press

    expect(rows.nth(2)).to_contain_text("Hello, txtr!")
    page.locator("#terminal").click()
    press("i")
    page.keyboard.type("abc")
    press("Backspace")
    press("Escape")
    expect(first).to_contain_text("ab")
    press("u")
    expect(first).not_to_contain_text("ab")
    press("r")
    expect(first).to_contain_text("ab")
    press("S")
    expect(rows.nth(8)).to_contain_text("Save successful")
    press("h")
    press("i")
    press("Enter")
    expect(status).to_contain_text("line count: 5")
    press("Backspace")
    expect(status).to_contain_text("line count: 4")
    press("Escape")
    press("D")
    expect(first).to_contain_text("Hello, txtr!")
    press("R")
    expect(first).to_contain_text("ab")
    press("q")
    expect(page.locator("#state")).to_contain_text("closed")
    page.locator("#reset").click()
    expect(rows.nth(2)).to_contain_text("Hello, txtr!")
    expect(first).not_to_contain_text("ab")
    assert not errors, errors


if __name__ == "__main__":
    handler = partial(SimpleHTTPRequestHandler, directory=Path(__file__).parent / "dist")
    with ThreadingHTTPServer(("127.0.0.1", 0), handler) as server, sync_playwright() as pw:
        Thread(target=server.serve_forever, daemon=True).start()
        browser = pw.chromium.launch(executable_path=os.getenv("CHROMIUM"))
        try:
            exercise(browser.new_page(), f"http://127.0.0.1:{server.server_port}/")
        finally:
            browser.close()
            server.shutdown()
