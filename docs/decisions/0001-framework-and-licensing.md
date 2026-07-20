# ADR 0001: Framework and licensing baseline

- Status: provisional, accepted for implementation
- Date: 2026-07-20

## Decision

Use iPlug2 as the plug-in framework, build Windows x64 VST3 and Standalone
targets first, and license project-owned code under MIT. Pin iPlug2 as a Git
submodule. Only an MIT-licensed VST3 SDK 3.8-or-newer may be used.

## Reasons

- iPlug2 provides VST3 side-chain bus support and a standalone target needed
  for visual UI verification.
- Its permissive zlib-like license does not introduce JUCE 8 revenue tiers or
  force the project into a commercial framework subscription.
- VST3 SDK 3.8 is MIT licensed and permits public source and binary releases
  when its copyright notice and license terms are preserved.
- MIT for project code keeps reuse conditions concise while preserving
  attribution and warranty disclaimers.

## Constraints

- Every release runs a dependency and notice audit.
- No dependency is copied without its original license.
- Do not use VST2 headers or SDK files.
- Do not use third-party product artwork, manual wording, presets, curve data,
  reverse-engineered code, or confusingly similar branding.
- The provisional product name can be replaced before the first public release
  after owner and trademark checks.

## Sources checked

- JUCE 8 EULA: <https://juce.com/legal/juce-8-licence/>
- iPlug2 repository and license: <https://github.com/iPlug2/iPlug2>
- VST3 licensing portal: <https://steinbergmedia.github.io/vst3_dev_portal/pages/VST%2B3%2BLicensing/Index.html>
- VST usage guidelines: <https://steinbergmedia.github.io/vst3_dev_portal/pages/VST%2B3%2BLicensing/Usage%2Bguidelines.html>

