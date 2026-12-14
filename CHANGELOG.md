# Changelog

## 0.1.0 - 2026-12-10

### Release

- Added the first named AGI research-preview release.
- Unified the application and CLI version at `0.1.0`.
- Added an explicit 0.1 scope and release gate.

### Reliability

- Teaching now reports success, duplicate, or storage failure instead of
  unconditional success.
- Smoke-test state cleanup now removes all current persistent stores.
- The taught-rule mirror remains `PROPOSED`; it is not an accepted or verified
  fact.

### Known limitations

- General intelligence, autonomous agency, and unrestricted self-improvement
  are not implemented.
- External desktop, browser, and hosted-model integrations are not shipped.
- Safety policy configuration is available, but runtime operation is not
  globally gated by it.
- Module registration and source presence do not imply supported capability.
