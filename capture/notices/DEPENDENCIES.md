# Locked dependencies

The selected license for dual-licensed crates is MIT. The Unicode data license also applies to unicode-ident. Exact Cargo checksums are in [Cargo.lock](../Cargo.lock).

| Package | Version | Declared license | Text |
| --- | --- | --- | --- |
| proc-macro2 | 1.0.112 | MIT OR Apache-2.0 | [LICENSE-MIT](proc-macro2-LICENSE-MIT.txt) |
| quote | 1.0.47 | MIT OR Apache-2.0 | [LICENSE-MIT](proc-macro2-LICENSE-MIT.txt) |
| syn | 2.0.119 | MIT OR Apache-2.0 | [LICENSE-MIT](proc-macro2-LICENSE-MIT.txt) |
| unicode-ident | 1.0.27 | (MIT OR Apache-2.0) AND Unicode-3.0 | [LICENSE-MIT](proc-macro2-LICENSE-MIT.txt) · [LICENSE-UNICODE](unicode-ident-LICENSE-UNICODE.txt) |
| windows | 0.101.0 | MIT OR Apache-2.0 | [license-mit](windows-license-mit.txt) |
| windows-collections | 0.101.0 | MIT OR Apache-2.0 | [license-mit](windows-license-mit.txt) |
| windows-core | 0.101.0 | MIT OR Apache-2.0 | [license-mit](windows-license-mit.txt) |
| windows-future | 0.101.0 | MIT OR Apache-2.0 | [license-mit](windows-license-mit.txt) |
| windows-implement | 0.101.0 | MIT OR Apache-2.0 | [license-mit](windows-license-mit.txt) |
| windows-interface | 0.101.0 | MIT OR Apache-2.0 | [license-mit](windows-license-mit.txt) |
| windows-link | 0.101.0 | MIT OR Apache-2.0 | [license-mit](windows-license-mit.txt) |
| windows-numerics | 0.101.0 | MIT OR Apache-2.0 | [license-mit](windows-license-mit.txt) |
| windows-reference | 0.101.0 | MIT OR Apache-2.0 | [license-mit](windows-license-mit.txt) |
| windows-result | 0.101.0 | MIT OR Apache-2.0 | [license-mit](windows-license-mit.txt) |
| windows-strings | 0.101.0 | MIT OR Apache-2.0 | [license-mit](windows-license-mit.txt) |
| windows-threading | 0.101.0 | MIT OR Apache-2.0 | [license-mit](windows-license-mit.txt) |
| windows-time | 0.101.0 | MIT OR Apache-2.0 | [license-mit](windows-license-mit.txt) |

Toolchain used for the x64 helper was rustc 1.99.1 (58cf8f9c3 2026-10-13). Its [library notices and licenses](Rust-library.zip) are included intact. The archive covers the standard library and may include components absent from this helper.

See [Crust](Crust-MIT.txt) and the [unaltered upstream attribution](THIRD-PARTY.md). The retained NVIDIA header notice belongs to the upstream inventory. The direct NVENC bindings are excluded here. Windows supplies the graphics, media, COM and audio APIs. No FFmpeg binary is bundled.
