# guided-board

What: We will build a physical checkers board that lights suggested moves on the squares using an addressable-LED matrix. The micro:bit v2 (nRF52833) will run all application logic in C and scan the board for piece locations via a magnetic reed switch matrix. A simple LED-light recommender will suggest legal moves plus one “best” move; in checkers, we will import some checkers engine in our code.

Why: It’s fun, that’s it. It exercises a ton of CE346 topics: GPIO scanning, interrupts, timers, SPI LEDs, and writing a device driver. It also is fun for beginners learning the game by giving immediate, glanceable guidance without a phone or laptop on the side.
