"""Run with Python Playwright and Chromium. Advance simulation between real pointer inputs."""
import os
from pathlib import Path
from playwright.sync_api import sync_playwright


def check(context, mobile, mode, order, route):
    page = context.new_page()
    errors = []
    page.on("pageerror", lambda e: errors.append(str(e)))
    page.goto((Path(__file__).resolve().parents[1]/"docs/Tideworks.html").as_uri())
    page.select_option("#mode", mode)
    page.click("#reset")
    record = False
    for index in order:
        hall = page.evaluate("deck === 1")
        record |= hall and index == 4
        a, b = page.evaluate("i=>posts[i].slice(0,2)", index)
        r = page.locator("canvas").bounding_box()
        pointer = page.touchscreen.tap if mobile else page.mouse.click
        pointer(r["x"]+(a-1400)*r["width"]/4200, r["y"]+(.5+b/2400)*r["height"])
        page.evaluate("()=>{for(let j=0;j<2200&&path.length;j++)tick(1/60);draw()}")
        assert page.evaluate("active") == index
        before = page.evaluate("state")
        page.click("#act")
        if page.evaluate("!!brake"):
            page.evaluate("""()=>{while(brake){
               while(!brake.ready) tick(1/60);
               document.getElementById('act').click()
            }}""")
        if hall and index == 2 and not before & 8:
            assert page.evaluate("state") == before
            assert 'Vent' in page.locator('#msg').inner_text()
    assert page.evaluate("done") and page.evaluate("visited") == route
    assert bool(page.evaluate("state & 64")) == record
    assert not errors, errors
    print(route, "touch" if mobile else "mouse", round(page.evaluate("distance")/100, 1), "m")
    page.close()


with sync_playwright() as p:
    browser = p.chromium.launch(executable_path=os.getenv("CHROMIUM"))
    for mobile in (False, True):
        context = browser.new_context(viewport={"width":390,"height":850} if mobile else
                                      {"width":1350,"height":940}, has_touch=mobile)
        for mode, order, route in (("0",[0,5],"North I"), ("0",[1,2,5],"South II"),
                                   ("0",[2,1,2,4,5],"South II"), ("1",[3,5],"Centre III")):
            check(context, mobile, mode, order, route)
        check(context, mobile, "full", [1,3,4,5, 0,5, 0,1,2,3,4,5], "North I")
        check(context, mobile, "full", [0,1,2,3,4,5, 3,4,5, 0,3,4,5], "Centre III")
        check(context, mobile, "full", [1,3,4,5, 2,1,6,2,5, 3,4,5], "South II")
        context.close()
    browser.close()
