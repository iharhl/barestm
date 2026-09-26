# Editing the hardware reference

The reference is maintained as Markdown. Keep complete register layouts and useful
operating notes on the corresponding subsystem page. Source extraction may assist
authoring, but review the result against the PDF before publishing it. Do not commit
rendered pages, raw extracts or temporary authoring data.

## Register tables

Use a separate `Bits | Name | Type | Function` table for each register. Keep alternate
layouts separate when the manual does: input/output capture modes, FIFO modes and
counter remapping are examples. Shared instance names may follow the manual, but
state the implemented C011 instances. Do not combine different registers into one table.

Include every field and reserved range in descending bit order. Show noncontiguous
positions together only when they belong to one field. Document the encodings and
their meanings, special read/write behavior, prerequisites and relevant side effects.
Use clean summaries and formatted values rather than copied page-sized paragraphs.

Put `<!-- field-table: width=32 -->` (or `width=16`) immediately before each table.
The checker verifies complete bit coverage and detects overlaps. MPU_RBAR uses
`width=32; N=8:32` because its address/reserved boundary depends on region size.
This metadata validates structure; it does not establish hardware correctness.

Verify access types against both the bit diagram and the field description. A PDF
text extractor can drop split fields, merge register boundaries, or misalign type
labels. Inspect the PDF image when layout matters; keep any rendered image local.
Record unresolved source conflicts in REVIEW.md and link them beside the field.

Apply C011 restrictions explicitly. Retain reserved positions for absent family
fields, and distinguish unavailable peripheral instances from unbonded package pins.
A complete field layout does not imply every possible configuration is usable.

## Navigation and sources

Keep a short chapter/page link beside each register and use `ch`, not the section
symbol. Register-focused topics should open with a linked register index and a short
purpose description for each entry, so readers can choose a register before reading
its fields. Keep alternate-layout descriptions distinct and mark C011-reserved
registers clearly. Conceptual guides do not need a register index. Keep general
usage explanations outside the bit tables and avoid repeating them across instances.
Add new topics to the appropriate subsystem group in README.md.

`sources.json` records the three local manual revisions and hashes. If a PDF changes,
review affected tables and notes before updating its hash. The original PDFs remain
ignored by Git. Firmware is not generated from this reference.

Run from the repository root, using Python's standard library only:

```sh
python3 tools/reference/check.py
python3 -m unittest discover -s tests/reference -v
```

The checker verifies links, topic coverage, complete marked bit layouts, text-only
content and hashes of available PDFs. It also works without the local PDFs. Review
hardware facts separately against the sources.
