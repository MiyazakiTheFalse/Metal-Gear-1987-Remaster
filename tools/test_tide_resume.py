"""Run directly with Python Playwright and CHROMIUM set to a browser executable."""
import os
from pathlib import Path


def verify(browser, width):
    page = browser.new_page(viewport={"width": width, "height": 844}, has_touch=True)
    errors = []
    page.on("pageerror", lambda e: errors.append(str(e)))
    page.goto((Path(__file__).resolve().parents[1] / "docs/Tideworks.html").as_uri())
    buttons = page.locator("#stations button")
    assert page.evaluate("document.body.scrollWidth <= innerWidth")
    assert page.locator("#resume").is_hidden()
    buttons.nth(5).tap()
    assert page.evaluate("!path.length && !state")
    assert "blocked" in page.inner_text("#msg")

    def advance(*order):
        for i in order:
            buttons.nth(i).tap()
            page.evaluate("()=>{for(let j=0;j<2200&&path.length;j++)tick(1/60);draw()}")
            assert page.evaluate("active") == i
            page.tap("#act")
            if page.evaluate("!!brake"):
                page.tap("#leave")
                assert not page.evaluate("!!brake")
                page.tap("#act")
                page.tap("#assist")
                assert page.evaluate("assisted && !brake")

    def restore(index):
        before = page.evaluate("state")
        page.reload()
        page.tap("#resume")
        assert page.evaluate("deck") == index
        assert page.evaluate("state") == before
        assert page.evaluate("clear(x,y) && !distance && !elapsed")

    advance(0,1,2,3,4)
    restore(0)
    advance(5,3,4)
    restore(1)
    advance(5,0,3)
    restore(2)
    advance(4,5)
    assert page.evaluate("done && !readRoute()")
    for invalid in ['[5]', '[1,1]', '[1,3,4,5,3]', 'null', 'invalid']:
        page.evaluate("v=>localStorage.setItem(saveKey,v)", invalid)
        assert not page.evaluate("readRoute()")
    assert not errors, errors
    print(width, "station controls, three reloads, completion and invalid save checks passed")
    page.close()


if __name__ == "__main__":
    from playwright.sync_api import sync_playwright
    with sync_playwright() as p:
        browser = p.chromium.launch(executable_path=os.getenv("CHROMIUM"))
        for size in [360, 1280]:
            verify(browser, size)
        browser.close()
