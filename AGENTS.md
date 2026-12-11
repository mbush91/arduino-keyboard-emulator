# AGENTS.md

- Always read and maintain this document along with README.md.
- Development is completely agentic. Document assumptions and decisions.
- Always be concise.
- Use GitHub Actions and PRs as the development environment. Validate tests and code builds before merging.
- Target genuine Uno R3 ATmega16U2 directly using LUFA; do not assume Keyboard.h or native USB on the ATmega328P.
- Keep the timing and mapping logic host-testable. Run make test and make firmware for changes.
- Do not claim physical hardware validation without testing a real board.
- Archive the validated main-branch HEX and checksum as GitHub release assets; PR builds must not publish releases.
- Each cycle ends with Enter, then Ctrl+Tab, with normal keystroke spacing and a neutral release before the repeat pause.
- First entry waits a fixed 60 seconds after initial USB configuration on processor boot; subsequent cycles use the configured interval and jitter. Preserve pending waits across USB interruptions while powered; abort partial entries and schedule a full repeat pause.
