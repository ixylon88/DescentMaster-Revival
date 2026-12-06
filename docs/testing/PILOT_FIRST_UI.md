# Pilot-first navigation manual smoke tests

This checklist covers the UI-only change in PR #23. Existing editable fields,
write/verification logic and OS-specific APIs are unchanged.

## Initial view
- [ ] Start with Pilots / savegames selected.
- [ ] Other tabs read Game / ship and Weapons / items.
- [ ] Pilot/slot lists, Open selected save and Save are disabled.
- [ ] No game folder or individual save path is shown.

## Folder selection
- [ ] Open game directory... appears at the upper left of the pilot page.
- [ ] A selected valid folder appears below its button and in the footer.
- [ ] Pilot/slot lists become enabled only after folder selection.
- [ ] A directory-only selection clears the previously opened save path.
- [ ] Canceling a folder dialog preserves the existing selection.
- [ ] Declining the unsaved-edits warning preserves the loaded save.

## Individual file
- [ ] Open individual save... appears top right on the same button row.
- [ ] Loading a save without a folder displays the full file path and does not enable pilot/slot lists.
- [ ] Opening an individual save after a directory does not change the folder path.
- [ ] Canceling individual file selection leaves the previous state unchanged.

## Layout, actions and compatibility
- [ ] At 100%, 125%, 150% and 200% DPI, labels and controls do not collide.
- [ ] Multiline path fields wrap or scroll and allow copying the full value.
- [ ] Footer path fields scroll horizontally rather than overlap the status.
- [ ] Editing a supported field enables Save beside Open selected save.
- [ ] Save retains its verified UTC backup and resets dirty state.
- [ ] Restore backup remains on Game / ship.
- [ ] Laser is mandatory; the **currently selected primary** is disabled
  for deselection regardless of whether it is Vulcan, Fusion, or another
  primary. The selected row shows `(primary weapon)` where it fits or
  `(selected)` where space is limited.
- [ ] Switch between saves whose selected primary weapon is Vulcan,
  Fusion, Plasma or another slot. The annotation follows the selected
  weapon, while every other optional checkbox remains editable.
- [ ] Long selected weapon names use the compact label when needed;
  no label text overlaps a checkbox or ammunition value.
- [ ] Vulcan ammunition remains read-only.
- [ ] Window title shows the **compiled target profile** `[9x/NT4]`,
  `[W2K]`, or `[XP]` without removing the PR/commit label. On modern
  builds it shows `[Win10/11]`; the marker must not change depending
  on the host OS used to run the same binary.

Actual Windows 95/98/ME and NT4 compatibility requires runtime testing.
