# Migration record

The RY3NO documents were written in the framework's repository and moved here on 2026-12-22. The original
branch and its history were left untouched.

| | |
|---|---|
| Original repository | [glawks/custom-weapon-framework](https://github.com/glawks/custom-weapon-framework), branch `rac3-backport` |
| Original commit | `63fef400bcb6c32482a62b8a34bf1f055d83698d`, 2026-12-22 02:59:37 UTC, "docs: RY3NO backport investigation and staged plan" |
| Its parent | `71d939c126fbfd9467f6188f97e8d5ae287d2f3a` (framework v0.58.0) |
| Destination | this repository, branch `rac3-backport`, created from `dfe482f3ab96fb7831170af7f3671c2ae5f56d22` |
| Imported commit | `fad02ce83c44781201b89882f8ad2c389ab3d500` |

The import keeps the original author, author date and message. Its hash differs because its parent and committer
date differ.

## Documents

| Document | Outcome | Git blob of the original |
|---|---|---|
| `RY3NO_BACKPORT_ANALYSIS.md` | moved to `docs/ry3no/` | `49592600e6169eb6ff9c879a00efa2d892c75e5e` |
| `RY3NO_COMPATIBILITY_ASSESSMENT.md` | moved to `docs/ry3no/` | `9b9613103be5cbb29baf6dd42da3303c729d09b5` |
| `RY3NO_IMPLEMENTATION_PLAN.md` | moved to `docs/ry3no/` | `16fccf44b54a19a1a7119c0b2e36a2b270a1c0c1` |
| `WEAPON_FRAMEWORK_ARCHITECTURE.md` | **remains in the framework repository**: [read it at `63fef400`](https://github.com/glawks/custom-weapon-framework/blob/63fef400bcb6c32482a62b8a34bf1f055d83698d/WEAPON_FRAMEWORK_ARCHITECTURE.md) | `3001a0d173d9bf8f361bf81173c54fa0527377e3` |

The architecture document is present in the imported commit, because that import is exact. The next commit
removes it.

## Changes made during the migration

| Commit | Changes |
|---|---|
| `fad02ce8` (import) | None. All four files are identical to the originals |
| `b8ad45e5` (move) | The three RY3NO documents moved with unchanged text. The architecture document replaced by the link above. This record added |
| "docs: update the RY3NO plan and assessment for the decisions" | Plan: this repository's structure, weapon independence, two balance modes with RAC2 as default, framework dependency, revised stages and framework changes, recorded decisions. Assessment: assets read by the backport instead of the framework, simulated missiles decided, asset findings added as section 4. Both: links to the architecture document corrected. The analysis is unchanged |

The last commit is named by its message, because a commit cannot contain its own hash.
