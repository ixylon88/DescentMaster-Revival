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
- [ ] Laser/current primary are still locked; Vulcan ammunition is still read-only.

Actual Windows 95/98/ME and NT4 compatibility requires runtime testing.
