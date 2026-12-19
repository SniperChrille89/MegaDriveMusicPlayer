# Sonic Soundtracker Desktop v0.43 — Sonic 3 scan-only import fix

In v0.42, opening Sonic 3 standalone was deliberately rejected unless the Sonic 3 & Knuckles bootstrap extractor also succeeded. That extractor was written for S3K and is not sufficient to support standalone Sonic 3. Consequently, a genuine Sonic 3 ROM could be rejected.

v0.43 allows Sonic 3 standalone ROMs to be opened **for analysis**, retaining their header metadata and discovered stage music command IDs. If the `$4680` table does not validate, the ROM still opens with an empty list and an explanatory diagnostic. The GUI explicitly labels this **scan-only mode**. Play, WAV export and song selections do not send commands to the S3K audio engine in scan-only mode.

This change does **not** implement standalone Sonic 3 music playback. For that, a distinct Z80 bootstrap, music command transport and tests with an appropriately obtained real Sonic 3 ROM are still needed. The fixed `$4680` table parser itself is experimental and may not recognize revisions or hacks; discovered slot names are provisional.

S3K's existing audio code and VGM/VGZ operation are otherwise unchanged. A Windows GUI build has not been run in this environment. No ROMs are included.
