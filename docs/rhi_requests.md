# RHI requests from the renderengine PC target

Requests from `port/renderengine_pc` (the device core) to `port/rhi`. None blocks compiling or stage 1;
the core works around each one today (and logs an `SK8_STUB` where it does).

| # | Request | Why | Current workaround in the core |
|---|---|---|---|
| 1 | `Cmd::CopyTextureRegion` between formats of one copy family (B8G8R8A8 <-> B8G8R8X8, typeless casts) | Xbox resolves an A8R8G8B8 surface into X8R8G8B8 / LE_X8R8G8B8 textures; D3D12 `CopyTextureRegion` rejects different formats unless both are in one typeless group | Resolve between different host formats is skipped with a stub log |
| 2 | Sample-0 depth resolve on D3D12 (`ResolveMode::kSampleZero`) | `D3DRESOLVE_FRAGMENT0` on depth (design 4.2); D3D12 currently substitutes kMin | uses the RHI's kMin substitute |
| 3 | A shader resolve / blit helper (`Cmd::BlitTexture(dst, dstRect, src, srcRect, filter)` with an optional 256-entry LUT texture) | The final pass of design 4.5 (scale + gamma ramp) and format-converting resolves; both need a full-screen pass with a fixed internal shader | Present is a plain copy; the swap chain is created at render size and DXGI stretches it to the window; the gamma ramp is stored but not applied |
| 4 | `Device::ValidationErrorCount()` is already there; a way for a client to attach its own log callback after creation | the core logs through `DeviceDesc::log` only at creation | none needed yet |
