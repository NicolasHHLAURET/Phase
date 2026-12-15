# Pitfalls encountered (do not rediscover)

## Transfer mode (updated after item 62): `cat` tool output is now the DEFAULT
- Patch content sent via `cat` tool output (NOT transcribed into chat code
  blocks) is received intact. Verified on the item-62 delivery: 8 chunks /
  728 lines; every per-chunk sha256, the full-patch sha256
  (f54d8a5c...f052a) and the post-am tree hash (18fe090d...9fa48) matched on
  the receiver side after `git am --ignore-whitespace`.
- The lossy modes (a)-(h) below apply ONLY to transcribing patch content into
  chat code blocks / message text. They do not apply to `cat` output.
- The (a)-(h) content is KEPT as fallback documentation: a future webUI update
  may break tool-output recovery again (as happened before item 62). If `cat`
  output arrives empty or mangled, fall back to the code-block chunk protocol
  described below.
- In every mode, sha256 is the only gate: successful decode/apply alone proves
  nothing.

- Chat transfer of patches is lossy in TWO ways (see the Patch transfer
  protocol in the AICommunications repo,
  [docs/transfer-protocol.md](https://github.com/NicolasHHLAURET/AICommunications/blob/main/docs/transfer-protocol.md))
  -- BUT only when the patch content is transcribed into chat code blocks;
  see the "Transfer mode" section above: `cat` tool output is the default
  transfer mode and is currently error-free:
  (a) receiver-side whitespace mangling: tabs in pasted plain patches become
      spaces or a literal "\t" (observed on the test patch committed in
      b708ea6: git am "Corrupt patch at line 59", git apply "corrupt patch at
      line 76"; the "\t" slip was fixed in 11a774d). Retry with
      `git am --ignore-whitespace`; `index` lines and blob shas in headers are
      not verified and may be hand-fixed. Variant observed on the per-model
      LAD patch (evidence: AICommunications repo, transfer/failed/, commit
      b1bfbe6): besides tab->space(s), some leading tabs are DELETED outright
      (38 of 353 damaged lines) -- still benign: no line-count change, so no
      "corrupt patch" error, and the tree differs only by whitespace (`git
      diff -w` vs the sender's commit is the gate).
  (b) sender-side character slips in long pastes, on ANY character, not just
      tabs -- plain patches included. Verified on eqLambertian.b64 (added in
      f65f439, removed in 39e3635): a 489-line base64 arrived with 3 harmful
      edits (lines 23 and 231: one substituted char each; line 379: one
      inserted char making 77 chars, so the stream length mod 4 = 1 and
      `base64 -d` fails with "invalid input") plus one harmless line split
      (lines 249-252). Two of the three harmful edits were SILENT: base64
      decoded fine, to wrong bytes. In a plain patch a slipped char usually
      fails loudly at apply time; in base64 it can pass silently. Rule:
      successful decode/apply proves nothing -- only a sha256 match does.
      Second incident (same day: the CONTEXT.md patch sent as 3 base64 chunks,
      receiver evidence in commit 416dcfb): one SUBSTITUTED char in chunk_aa
      line 48 corrupted a single 4-char quantum; the bad bytes landed in an
      ADDED diff line, so `git am` applied it silently (typo "`index`" ->
      "`index  " in the new text) and only the per-chunk sha256 flagged
      chunk_aa (ab/ac matched). Substitutions keep the stream aligned;
      insertions/deletions shift it (the dciIg 77-char line above).
  (c) editor/clipboard-side trailing-whitespace stripping on the RECEIVER
      side: whitespace-only lines lose their trailing space (" " context
      lines become truly empty, the "-- " git signature becomes "--").
      Verified with the protocol patch itself (receiver evidence in commit
      35d2120, transfer/failed/): the raw sha256 differed, yet the stripped
      patch applied and produced the IDENTICAL tree
      (220f8101d73bc884b2ee79a6b5763eea3ff7aa8f both ways), because git
      treats an empty line in a hunk as an empty context line. Benign for
      blank lines and the signature; dangerous if trailing spaces of
      NON-blank context lines get stripped (then use --ignore-whitespace).
  (d) the current chat transport DELETES lines whose post-marker content is
      empty/whitespace-only: an empty added line "+" and a single-space
      context line " " vanish entirely (a trailing blank line after the
      "-- " signature too). Unlike (c) this is STRUCTURAL: the hunk then has
      fewer lines than its @@ header claims and git fails with
      "corrupt patch at line N". Verified on the foliar-prospect patch
      (receiver evidence: transfer/failed/chunk_* in commits 09ca36a/ee376b6,
      applied in 965fa10): exactly 2 code lines dropped (my lines 406 "+"
      and 801 " "), while ALL added "+" lines with real content arrived
      byte-intact, and the tab mangling hit only context/removed lines
      (leading tabs -> 4-stop spaces; long tab runs after "-" shortened).
      Repair (validated): reinsert the dropped lines at their received-file
      positions with a 3-line python script, then
      `git apply --check --ignore-whitespace` + `git am --ignore-whitespace`;
      the post-am tree hash matched the sender's exactly
      (0a98de5222a12372f4f27e22b73f753bdc5f9a9b). One extra benign slip was
      observed: a char inserted in a diffstat header line (ignored by
      git apply). Note: plain `git apply --check` FAILS on the tab/space
      mangling of context lines even when the structure is fine -- always
      gate with --ignore-whitespace plus the tree hash.
  (e) second large patch (vegetation writer, 1334 lines; receiver evidence
      in transfer/failed/ at e4fd093/64fe6b0): additional STRUCTURAL modes
      on top of (a)-(d): a long context line full of tab runs SPLIT into two
      lines; one "-" removed line DROPPED; a junk char prefixed to an "@@"
      hunk header; a context-line marker flipped " " -> "-" (the line is then
      counted as removed); backslashes INSERTED before quotes inside removed
      lines; the trailing newline of the last chunk lost. Plus 32 added "+"
      lines with whitespace-only damage (owner accepted: the tree is not
      byte-exact; `git diff -w` against the sender's commit is the gate).
      Repair = a minimal line-ops python script (18 ops, descending line
      numbers, strings ASCII repr-escaped), validated in a scratch clone
      (`git am` OK, post-am tree 5f7c0e047d2b798e75c0b8ae9954f5314463cbf7,
      `git diff -w` vs b35bea3 empty), then applied by the owner as 015c6e8.
  (f) sender-side CASE FLIPS hit the transmitted REPAIR SCRIPT itself: the
      python patcher arrived with 8 case flips (useBioClimaticProfileEta
      instead of the code's useBioCLimaticProfileEta). `git apply --check
      --ignore-whitespace` PASSED but `git am` failed at Phase.cpp:1514 --
      repair scripts are as slip-prone as patches. Rule: never transmit a
      repair script (or any case-sensitive payload) as plain text; use the
      base64 path (protocol points 4/6) and gate on the sha256 of the
      DECODED file. Base64 is not immune either: a padding "=" was flipped
      to "-" in transit (hand-fixed by the receiver; the decoded sha256
      still mismatched due to further benign edits) -- again, only the
      decoded-output hash is the gate, decode/apply success proves nothing.
  (g) new variant observed on the FoliarModel-cleanup patch (receiver
      evidence: AICommunications commit e8cc536): DUPLICATED bare "-" lines
      (removed blank-line markers, post-marker content empty) INSERTED in a
      received chunk -- structural: the hunk then has more lines than its @@
      header claims -> "corrupt patch at line N" (observed at patch line 397 =
      chunk_03 line 97). Repair: delete the duplicated lines at their
      received-file positions (chunk_03 lines 56/76/80/84), validated by
      applying with --ignore-whitespace and an empty `git diff -w` against
      the sender's commit. Related: whitespace-only context lines dropped at
      chunk seams (chunk_08 line 100) are also structural.
  (h) "memory panic" / long-payload corruption (item-33 base64 transfer,
      2026-11-27, receiver evidence in transfer/failed/ of the
      AICommunications repo): long payloads can be corrupted on the SENDER
      side during generation, not only in transport -- silent,
      deterministic-looking character flips (e.g. "Ki8K"->"Ky8K", "RVTP" vs
      "RVRP"), 4-char groups added/dropped in b64 lines (uneven line lengths
      -> "base64: incorrect entry"), whole chunks mangled at once. Worse: a
      message can be BELIEVED sent while nothing was actually emitted --
      tool output (the `cat` of a chunk) is never delivered; only bytes in
      the assistant MESSAGE TEXT count, and from memory the assistant cannot
      tell what was really sent. Detection is only receiver-side ("nothing
      received", sha256 mismatch, line-count anomalies). Mitigations, all
      validated on item 33: ONE chunk per message (owner-driven "send
      chunk_X"); chunks <= 50 b64 lines; split a bad chunk into smaller
      sub-chunks (2x50); announce the expected sha256 with every chunk and
      never reassemble/decode until ALL per-chunk hashes match; re-send only
      bad chunks from a FRESH `cat`, never from memory; the receiver never
      hand-edits received files; if a resend is byte-identical to the
      previous mangled one, STOP and ask instead of looping; accept that
      mangling happens -- report it at the end of the message ("recommend
      re-sending") and let the owner decide. Iterative repair works
      (9 bad lines -> 2 -> 0).
- Sessions cannot push to GitHub (connector disabled). Delivery = patches per
  the transfer protocol (AICommunications repo, docs/transfer-protocol.md);
  the owner pushes, sessions fetch anonymously.
- fresh CMake configure fails if find_package(Boost) has no COMPONENTS:
  Boost::filesystem etc. only exist when requested. Boost::lexical_cast does
  NOT exist as a target (header-only): use Boost::boost.
- SOCI 4.2 use() does not accept temporaries (dangling-ref protection).
- The sandbox has no root; no apt mirrors; build deps from github clones.
- Long/background builds die between tool calls; keep builds in one command.

