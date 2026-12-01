# PUSHK Legacy Unpacker (2025–2026 Demo)

Decoder-only demo that restores files compressed by the **2025–2026 PUSHK pipeline**.
It exists to prove that the format is reversible and to document what the results looked
like, not to serve as a library or a finished product.

## Verified result

|            | Original             | Restored    |
| ---------- | -------------------- | ----------- |
| File       | `backobjs.cells`     | `final.bin` |
| Size       | **16 384 bytes**     | **16 384 bytes** |
| MD5        | `66d2c7887b401109f466de65cf83c4f5` | `66d2c7887b401109f466de65cf83c4f5` |
| Status     | —                    | **byte-identical** |

Head of the restored file:

```
00000000: 0000 0000 0000 0000 9191 9191 9191 914c  ...............L
00000010: 957c 7c7c 7c7c 7c95 0303 0303 0303 0303  .||||||.........
00000020: 0404 0404 0404 0404 0505 0505 0505 0505  ................
00000030: 0606 0606 0606 0606 0707 0707 0707 0707  ................
```

Reproduce:

```bash
cd build
./unpackv81 ../data/backobjs_huff.bin ../data/backobjs_rdrop.bin
md5sum final.bin        # 66d2c7887b401109f466de65cf83c4f5
```

Input side of this run: a 1085-byte legacy stream plus a 399-byte Resolution-Drop table,
1484 bytes in total. Concatenated, the two files are identical to the published
`compression_results/test_run_01/backobjs.cells.pushk` except for the container magic
(`PUSH` here, `PSHK` in the current format), so the fixture is the original benchmark
artifact.

## Results — `test_run_01`, `backobjs.cells`

16 384-byte structured graphics block versus general-purpose archivers:

| File                       | Size (bytes) | % of original | Compression | Δ vs PUSHK |
| -------------------------- | -----------: | ------------: | ----------: | ---------: |
| `backobjs.cells`           |       16 384 |      100.00 % |      0.00 % |   +14 900 |
| `backobjs.cells.bz2`       |        3 688 |       22.51 % |     77.49 % |    +2 204 |
| `backobjs.cells.arj`       |        3 419 |       20.87 % |     79.13 % |    +1 935 |
| `backobjs.cells.zip`       |        3 350 |       20.45 % |     79.55 % |    +1 866 |
| `backobjs.cells.gz`        |        3 205 |       19.56 % |     80.44 % |    +1 721 |
| `backobjs.cells.rar`       |        2 323 |       14.18 % |     85.82 % |      +839 |
| `backobjs.cells.xz`        |        1 848 |       11.28 % |     88.72 % |      +364 |
| `backobjs.cells.lzma`      |        1 803 |       11.00 % |     89.00 % |      +319 |
| `backobjs.cells.7z`        |        1 569 |        9.58 % |     90.42 % |       +85 |
| **`backobjs.cells.pushk`** |    **1 484** |    **9.06 %** | **90.94 %** |      **0** |

* PUSHK shrinks the block from 16 384 to 1 484 bytes — **90.94 %** removed.
* It beats the best general-purpose result (7-Zip, 1 569 bytes) by **85 bytes**, or 5.4 %.
* It is 319 bytes ahead of LZMA (1 803) and 2 204 bytes ahead of bzip2 (3 688).
* Data-dependent by nature: the gain comes from the internal structure of the block, not
  from a better entropy coder.

## Video walkthrough

Packing demonstrated end-to-end, together with the log files it produces:

▶ [**Архиватор PUSHK. Часть 2 — результат компрессии графики, обзор процесса и лог-файлы**](https://youtu.be/4v4pQUTFzKs) (YouTube, Russian)

The video shows the encoder side; this repository ships the matching decoder.

## How it works

* **Structure dictionary (“global keys”).** Recurring byte patterns of several shapes —
  single bytes, monochrome runs, multibyte sequences and arithmetic progressions — are
  extracted once and referenced by index instead of being repeated in the stream.
* **Block coding with local alphabets.** The payload is split into blocks; each block
  keeps a short list of local key references and its own Huffman tree, described by a
  compact tree code. Per-block trees win over one global tree (documented in
  `test_run_02`: 333 bytes against 352).
* **Resolution Drop.** Low-value fine-grained corrections are removed from the main
  stream, stored in a separate compact table and re-applied on decode — layer by layer,
  from coarse to fine. This carries most of the gain on tile and gradient data.
* **Tile re-layout.** The block arrives as a 256 × 8 grid of 8-byte cells (cell-major)
  and is transposed back into linear row-major order before it is written out.

## Key components

### Decode flow

```
unpackv81 <stream> <rdrop-table>
   │
   ├─ read_hdr() ................. 16-byte container header, magic and size check
   ├─ read_global_keys() ......... structure dictionary: 4 kinds of reusable patterns
   ├─ per block
   │    ├─ read_tcode() .......... compact tree shape (2 bits per node)
   │    ├─ autoenumerate() ....... expand the tree, number its nodes
   │    ├─ read_localidxs() ...... block-local key references
   │    ├─ read_bstrm() .......... Huffman-coded symbol stream → raw bytes
   │    └─ fill_singlekey_blk() .. fast path: one key repeated N times
   ├─ de-tile .................... 256 × 8 cell grid → linear row-major order
   └─ Reso::Recover() / Apply() .. Resolution-Drop corrections from the side table
```

### Modules

| Component | File | ≈ LOC | Responsibility |
| --- | --- | ---: | --- |
| Entry point | `src/appunpackv81.cpp` | 25 | argument check, top-level error reporting |
| Container and block decoder | `mods/unpackv81.hpp` | 405 | header, key database, block loop, tree walk, de-tile |
| Tree code | `mods/unpack81tcode.hpp` | 53 | packs one 2-bit node kind per entry, exposes root index and symbol count |
| Resolution Drop | `mods/unpack81reso.hpp` | 100 | decodes the layer table, re-applies per-cell corrections |
| Bit reader | `mods/unpack81bitptr.hpp` | 37 | MSB-first `GBit` / `G2Bits` / `GByte` / `GWord` |
| Diagnostics | `mods/unpack81dbg.*` | 132 | hexdumps, key list, TCode string, layer tables |
| Buffers and files | `misc/memblk/vhmemblk.hpp`, `misc/fsystem/vhfile.hpp` | 117 | malloc-backed block with load/save, thin `FILE*` wrapper |

### Notes

* `VHUnpackv81` exposes a single entry point, `unpack(stream, table)`, and keeps no hidden
  statics — but it hard-codes `final.bin` as the output name and shells out to create
  `unpacklogs/`, so reuse means touching two places.
* `unpackv81.hpp` mixes format logic with console dumping: there is no separation between
  decoding and diagnostics.
* `misc/memblk/memref.hpp` and `vhmemgfxblk.hpp` are leftovers from the graphics codebase
  and are not referenced by any translation unit.

## Build and run

```bash
mkdir -p /tmp/ramdisk            # target of the post-build data copy
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

cd build
./unpackv81 ../data/backobjs_huff.bin ../data/backobjs_rdrop.bin
```

`final.bin` and `unpacklogs/` are written to the current directory. With `pack81treesvg`
on `PATH`, `unpacklogs/` also receives one SVG per block.

## Tree visualizations (optional)

With the companion tool [`pack81treesvg`](https://github.com/vigatron/vhpack81treesvg)
on `PATH`, the decoder renders the Huffman tree of every block to SVG:

```
unpacklogs/
├── tcode_B0_067E00.svg ... tcode_B10_0AE4D150.svg   one tree per block
└── svglog_0.txt        ... svglog_10.txt            console log per block
```

The shipped fixture yields **11 blocks → 11 SVGs** (26–40 KB each, 372 KB in total). The
logs carry node counts, the SCode dump and the AUTOENUM link trace. Without the tool the
decode is unchanged — the run just leaves `svglog_*.txt` empty.

Note: the repository is named `vhpack81treesvg`, while the built executable — and the
name the decoder invokes — is `pack81treesvg`.

## Scope

* **Decoder only.** The encoder is not released; v1 sources are announced for December 2026.
* **Legacy streams only.** The demo accepts the 2025–2026 `PUSH` container; the current
  `PSHK` container is rejected.
* **One geometry.** 16 KB blocks of 256 × 64-byte cells, hard-coded — the benchmark
  fixture is the only shipped sample.
* **Demonstration quality.** Verbose console output, no tests, no CI.

## Related

* [`../../README.md`](../../README.md) — project overview and scope correction
* [`../../compression_results/test_run_01/README.md`](../../compression_results/test_run_01/README.md) — full benchmark behind the table above
* [`../../compression_results/test_run_02_rdrop/README.md`](../../compression_results/test_run_02_rdrop/README.md) — Resolution Drop mode on a 399-byte input
* [`vigatron/vhpack81treesvg`](https://github.com/vigatron/vhpack81treesvg) — Huffman/TCode → SVG visualizer used for the tree dumps

Part of the **PUSHK Archiver** project (MIT).
