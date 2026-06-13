# Source/rt

Callback-reachable realtime audio code belongs here.

Rules:

- No allocation, locks, file I/O, logging, UI calls, networking, parser calls, or blocking waits in callback-reachable code.
- Prepare state outside the callback.
- Keep callbacks thin and delegate to the realtime kernel.
