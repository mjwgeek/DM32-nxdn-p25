# Classic UI — public experimental downloads

[Download the codec-free firmware BIN and matching JSON manifest](./DM32_Classic_public_firmware_and_manifest.zip).

The ZIP includes both files, SHA256SUMS, and installation instructions. It is compiled from the public Classic UI contribution (PR #188) with original replacement artwork, **not the private hardware-tested prototype**. It retains all standard digital voice modes, with Satellite, Monitor Scan and CW disabled. The M17 caller display fix is separate (issue #187); it is not included in this Classic-only download.

Use a compatible local-BIN flasher, load the JSON first and the BIN second, and save a backup. Do not flash a codec-merged BIN through a codec-free picker. Select Factory Classic under Menu → Settings → Display → Visual style.

The official stack check and focused simulator tests passed. Hardware testing of this public binary and full CI remain pending. No proprietary factory artwork or AMBE codec is redistributed.

ZIP SHA-256: `232e3eaf2b2a5bb7abb5f4aa4b3993d32be6167423bb2461bc84457470366cd3`.

[Source/build instructions](../docs/classic-ui.md) · [Upstream PR](https://github.com/donttellmeimcute/DM32-nxdn-p25/pull/188) · [M17 fix issue](https://github.com/donttellmeimcute/DM32-nxdn-p25/issues/187).
