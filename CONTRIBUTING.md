# Contributing

Thank you for helping. Everyone is welcome, whether you sing, mix or code.

## Without code

[Open an issue](../../issues/new/choose) and tell us:

- what you did, what you expected and what happened;
- your system, your DAW and its version, and the format you use (VST3, AU, CLAP, LV2 or app);
- your sample rate, your buffer size and the LNvox settings, if you know them.

A short dry recording that shows the problem helps a lot. Only share a voice you have the right to share: issues are public.

## With code

For anything larger than a small fix, open an issue first so we can agree on the idea.

- **Keep it simple.** A beginner must get a good result in under a minute. A new control needs a strong reason.
- **Audio thread.** No memory allocation, no lock and no file access while processing. The `realtime` test checks allocations.
- **Private by design.** No network access, ever.
- **Shared projects.** Projects must open in every version, older or newer. Never rename, remove, move or change a published parameter, not even its list of choices. Add new ones at the end, with a default that does not change the sound. The files in `tests/projects/` check this: do not edit them to make a test pass.
- **Latency.** LNvox has none. Keep it that way.
- **Interface.** English, dark, flat. No glow, gradient, shadow or decorative animation.
- **Tests.** Run `ctest` before opening a pull request, and add a test for what you change.
- **Sound.** Numbers do not replace ears. If you change the sound, attach a before and an after.

Some code comments and test messages are still in French. Translating them is a good first contribution.

By contributing, you agree that your work is published under the [GNU AGPL v3](LICENSE).
