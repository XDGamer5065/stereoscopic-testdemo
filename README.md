# 3DS Stereoscopic Test Demo

An experimental Nintendo 3DS homebrew app for testing the top-screen stereoscopic 3D effect.

The project uses the same devkitARM/libctru-style build setup as `color3ds`, while keeping `color3ds` itself completely untouched.

## What it tests

- Separate left-eye and right-eye top-screen framebuffers.
- Adjustable positive and negative parallax.
- A screen-plane reference marker.
- A rotating central object with visible depth.
- Several additional depth planes.
- A perspective-style grid for judging convergence.
- Live 3D-slider status.

## Controls

- **Left / Right:** Change depth in larger steps.
- **Up / Down:** Fine-tune depth.
- **A:** Reset depth to zero.
- **X:** Toggle the depth grid.
- **Y:** Toggle the help text.
- **START:** Exit.

## Building

Requires devkitPro/devkitARM with libctru. The included GitHub Actions workflow builds `StereoscopicTestDemo.3dsx` using the devkitARM container.

## Notes

This is intended as a visual stereoscopic test rather than a replacement for the 3DS system 3D calibration/settings UI. Start with a low depth value and adjust gradually.
