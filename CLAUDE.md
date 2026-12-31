# KDK-Medical

Read the [KDK-Modpack root CLAUDE.md](../CLAUDE.md) first. It is authoritative. For a standalone checkout, use the [repository copy](https://github.com/Klang-des-Krieges/KDK-Modpack/blob/main/CLAUDE.md).

- Read `docs/KDK_Medical.md` before changing medical tuning, Second Chance rules, Give-Up routing or Medic features.
- Keep `KDK-Core` free of ACE dependencies; hook `KDK_Respawn_Logic.c` from `KDK-Medical`.
- Exception to the no-comments rule: keep the ACE license notice in the first two lines of scripts based on ACE. Update its date and the list in `license.txt` when changing such a file (see `docs/Lizenz.md`).
