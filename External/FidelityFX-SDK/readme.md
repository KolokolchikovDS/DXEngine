# FidelityFX-SDK (vendored, files only)

AMD FSR SDK ("Redstone"), MIT license, see docs/license.md and 3rdpartynotice.md.

- Upstream: https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK
- Pinned commit: 60f4ea81909200d8542eca14dccb2628b763a9a3 (FSR SDK 2.3.0, 2026-06-24)
- Scope: full tree as upstream (Kits, Samples, Tools, docs). Sample media is NOT
  included (upstream pulls it via UpdateMedia.bat, which we do not run).
- Build wiring: NONE yet. Upstream ships no library CMake target for the Kits
  (samples build through their own setup); wire per-effect targets on demand
  when an effect is integrated (first candidate: upscalers).
- NOTE: the classic effects (CACAO, CAS, LPM, ...) are NOT part of this SDK;
  CACAO lives separately in External/FidelityFX-CACAO.
