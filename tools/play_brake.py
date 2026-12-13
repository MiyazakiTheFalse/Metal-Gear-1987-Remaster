"""Verify the live timing window with browser events, without stepping the clock."""
import os
from pathlib import Path
from playwright.sync_api import sync_playwright

with sync_playwright() as playwright:
    browser = playwright.chromium.launch(executable_path=os.getenv("CHROMIUM"))
    for mobile in [True, False]:
        page = browser.new_page(viewport={"width": 390 if mobile else 1200, "height": 844}, has_touch=mobile)
        page.goto((Path(__file__).resolve().parents[1]/'docs/Tideworks.html').as_uri())
        # The ordinary route tests cover navigation. Start at the manual brake.
        page.evaluate("""()=>{
          state=ADMIT|PANEL|HANDOFF|2|4|128|DESK;
          enter(2); x=3490;y=820;refresh();
        }""")
        def press():
            if mobile:
                page.tap('#act')
            else:
                page.keyboard.press('e')
        press()
        assert page.evaluate('!!brake')
        for step in range(3):
            page.wait_for_function('brake.ready && brake.phase < 1 && brake.position < brake.targets[brake.step]')
            press()
            if step < 2:
                assert page.evaluate('brake.step') == step + 1
                if step == 1:
                    page.wait_for_function('brake.position > .84')
                    press()
                    assert page.evaluate('misses === 1 && brake.step === 2 && !(state & RELEASE)')
        assert page.evaluate('!brake && (state & RELEASE) && catches===3')
        print('Touch' if mobile else 'Keyboard', 'live brake and missed catch recovery passed')
        page.close()
    browser.close()
