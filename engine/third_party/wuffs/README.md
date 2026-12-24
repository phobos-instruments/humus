# Wuffs (vendored)

Wuffs **0.4.0-alpha.12**, dual-licensed MIT or Apache-2.0 - https://github.com/google/wuffs
(tag `v0.4.0-alpha.12`, commit `7f70dda95c77b10c087c0908790837b5e9c15713`).

`wuffs-v0.4.c` is `release/c/wuffs-v0.4.c` copied verbatim from that tag
(sha256 `458066457347bd6d9bc3c906aa8292bea4488577727569ddd9436fdd89d5f04d`);
`LICENSE`, `LICENSE-APACHE` and `LICENSE-MIT` are upstream's.

Wuffs is a memory-safe decoder: the language it is written in proves at compile
time that the code has no buffer overflows, integer overflows or null pointer
dereferences. Humus uses it to decode every picture laid on the patcher canvas,
including the ones inside a patch somebody else sent, so a hostile image cannot
reach a decoder that might be tricked. Only the PNG, GIF and JPEG decoders and
what they need are compiled (`WUFFS_CONFIG__MODULE__*` in
`engine/cmake/Vendored.cmake`). `wuffs-build.cpp` is the one translation unit
that compiles the implementation; `engine/src/core/annotations/PictureDecode.cpp`
is the only code that calls it.

Version 0.4 is still marked alpha upstream; it is the first with a JPEG
decoder. Its memory safety comes from the language, not from its maturity, so
an image it cannot read is refused, never misread.

To update: copy `release/c/wuffs-v0.4.c` (or a newer `wuffs-vX.Y.c`) from a
newer tag, update the version, commit and hash above, and run the
`picture-decode` tests.
