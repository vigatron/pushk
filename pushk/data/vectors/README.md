# BF16 test vectors (`data/vectors/`)

Short BF16 weight fragments used as benchmark and regression input for the PUSHK
pipeline and for `pushk2pre4bf16`.

## Contents

| File | Bytes | BF16 values | Source model |
|---|--:|--:|---|
| `qwen3.5-0.8b-vec-1024.bf16` | 2 048 | 1 024 | Qwen3.5-0.8B |
| `qwen3.5-2b-vec-2048.bf16` | 4 096 | 2 048 | Qwen3.5-2B |
| `qwen3.5-4b-vec-2560.bf16` | 5 120 | 2 560 | Qwen3.5-4B |
| `qwen3.5-9b-vec-4096.bf16` | 8 192 | 4 096 | Qwen3.5-9B |

Layout: raw little-endian `bfloat16` values, 2 bytes per value, no header, no
compression. One file per model, taken as a single contiguous weight vector.

## Provenance

Each file is a contiguous byte range extracted from the BF16 GGUF distribution of the
corresponding Qwen3.5 model. The bytes are copied as-is: no quantisation, reordering or
re-encoding. Checksums of the exact files shipped here are listed both in `NOTICE` and
in `pushk/scripts/orig_data_props.json` (`sha256` and `md5`), so a fragment can be
traced back to the source tensor range.

## Benchmarks

The `.bf16` benchmark table in the top-level `README.md` is produced from these files
with the 0.1.0 demonstration pipeline. The packing scripts live in `pushk/scripts/`
(`pack_pushk_vectors_a.py` … `pack_pushk_vectors_d.py`, run from the `pushk/`
directory); results are written to `results/vectors/` and logs to
`tmp/pushk2/packtests/`.

```sh
cd pushk
python3 scripts/pack_pushk_vectors_a.py     # qwen3.5-0.8b-vec-1024
python3 scripts/pack_pushk_vectors_b.py     # qwen3.5-2b-vec-2048
python3 scripts/pack_pushk_vectors_c.py     # qwen3.5-4b-vec-2560
python3 scripts/pack_pushk_vectors_d.py     # qwen3.5-9b-vec-4096
```

## Licensing

Files in this directory are **not** covered by the MIT license of the PUSHK project.

- Qwen weights — Apache License 2.0, Copyright (C) Alibaba Cloud / Qwen Team.
- License text: [`LICENSE`](LICENSE) in this directory (verbatim Apache 2.0).
- Attribution, scope and the "unmodified fragments" statement: [`NOTICE`](NOTICE).

Apache License 2.0 applies to this directory only; all source code and all other data
in the PUSHK repository remain under MIT (see the root `LICENSE`).
Redistribution must keep `LICENSE` and `NOTICE` together with these files.

The same fragments are duplicated in the `pushk2pre4bf16` tool repository under
`data/` (identical bytes and checksums), which carries its own copy of this notice.
